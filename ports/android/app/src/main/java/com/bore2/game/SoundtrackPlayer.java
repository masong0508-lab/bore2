package com.bore2.game;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.util.Log;
import java.io.IOException;
import java.io.InputStream;

/** One song's instruments and score; the worker never reads recorded full-song audio. */
final class SoundtrackPlayer implements AutoCloseable {
    private static final String TAG="BoreMusic";
    private static final int RATE=44100,FRAMES=1024;
    private final Context context;
    private final SharedPreferences preferences;
    private final AudioManager manager;
    private final AudioAttributes attributes=new AudioAttributes.Builder()
        .setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build();
    private final Handler main=new Handler(Looper.getMainLooper());
    private final Object lock=new Object();
    private final Thread worker;
    private final boolean debug;
    private final AudioManager.OnAudioFocusChangeListener focusListener=this::focusChanged;
    private final AudioFocusRecovery focusRecovery=new AudioFocusRecovery(Build.VERSION.SDK_INT>=29);
    private AudioFocusRequest focusRequest;
    private AudioTrack output;
    private volatile SequencedMusic.Catalog catalog;
    private volatile String error;
    private volatile int selected,volume;
    private volatile boolean enabled,archive,foreground,focused,closed;
    private volatile Runnable changed;
    private volatile int revision;

    SoundtrackPlayer(Context context){
        this.context=context.getApplicationContext();
        preferences=this.context.getSharedPreferences("soundtrack",Context.MODE_PRIVATE);
        manager=(AudioManager)this.context.getSystemService(Context.AUDIO_SERVICE);
        debug=(this.context.getApplicationInfo().flags&ApplicationInfo.FLAG_DEBUGGABLE)!=0;
        selected=preferences.getInt("track",1);
        volume=Math.max(0,Math.min(100,preferences.getInt("volume",55)));
        enabled=preferences.getBoolean("enabled",true);archive=preferences.getBoolean("archive",false);
        if(Build.VERSION.SDK_INT>=26)focusRequest=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(attributes).setWillPauseWhenDucked(true)
            .setOnAudioFocusChangeListener(focusListener,main).build();
        worker=new Thread(this::run,"BORE2 soundtrack");worker.start();
    }
    SequencedMusic.Catalog catalog(){return catalog;}
    int track(){return selected;}
    int volume(){return volume;}
    boolean enabled(){return enabled;}
    boolean archive(){return archive;}
    String status(){
        if(error!=null)return "Music unavailable";
        if(catalog==null)return "Loading soundtrack…";
        if(!enabled||volume==0)return "Paused";
        return foreground&&focused?"Playing":"Paused for another app";
    }
    void onChanged(Runnable listener){changed=listener;}
    private void notifyChanged(){main.post(()->{Runnable listener=changed;if(!closed&&listener!=null)listener.run();});}
    private void save(){save(false);}
    private void save(boolean trackChanged){
        SharedPreferences.Editor editor=preferences.edit().putInt("track",selected).putInt("volume",volume)
            .putBoolean("enabled",enabled).putBoolean("archive",archive);
        if(trackChanged){
            if(MusicLibrary.isWinner(catalog.count(),selected))editor.putBoolean("winnerV9",true);
            else editor.remove("winnerV9");
        }
        editor.apply();
    }
    void select(int id){
        SequencedMusic.Catalog c=catalog;if(c==null||id<0||id>=c.count())return;
        focusRecovery.cancel();
        synchronized(lock){selected=id;archive=MusicLibrary.position(c.count(),true,id)>=0;enabled=true;revision++;silenceLocked();lock.notifyAll();}
        save(true);requestFocus();notifyChanged();
    }
    void skip(int direction){SequencedMusic.Catalog c=catalog;if(c!=null)select(MusicLibrary.skip(c.count(),archive,selected,direction));}
    void setArchive(boolean value){
        SequencedMusic.Catalog c=catalog;if(c==null)return;
        focusRecovery.cancel();
        archive=value;
        if(MusicLibrary.position(c.count(),archive,selected)<0)select(MusicLibrary.index(c.count(),archive,archive?0:Math.min(1,MusicLibrary.size(c.count(),false)-1)));
        else{save();notifyChanged();}
    }
    void setEnabled(boolean value){
        focusRecovery.cancel();
        synchronized(lock){enabled=value;if(!value)silenceLocked();lock.notifyAll();}
        if(value)requestFocus();else abandonFocus();save();notifyChanged();
    }
    void setVolume(int value){
        focusRecovery.cancel();
        int previous=volume;volume=Math.max(0,Math.min(100,value));
        synchronized(lock){if(volume==0)silenceLocked();lock.notifyAll();}
        if(volume==0)abandonFocus();else if(previous==0)requestFocus();save();notifyChanged();
    }
    void resume(){foreground=true;requestFocus(true,"resume");}
    void foregroundReady(int signal,boolean active){
        focusRecovery.foreground(signal,active);
        if(!active)return;
        if(focusRecovery.take(signal,canRequestFocus()))requestFocus(false,
            signal==AudioFocusRecovery.TOP_RESUMED?"top-resumed":"window-focus");
        scheduleFocusRecovery();
    }
    private void scheduleFocusRecovery(){
        focusRecovery.schedule(main::postDelayed,()->canRequestFocus()&&!focused,
            ()->requestFocus(false,"foreground-delay"));
    }
    void pause(){
        synchronized(lock){foreground=false;silenceLocked();lock.notifyAll();}
        focusRecovery.background();
        abandonFocus();notifyChanged();
    }
    private void requestFocus(){
        // Explicit controls start their own request, not a startup retry.
        focusRecovery.cancel();requestFocus(false,"user");
    }
    private boolean canRequestFocus(){
        return !closed&&error==null&&foreground&&enabled&&volume>0&&manager!=null;
    }
    @SuppressWarnings("deprecation")
    private void requestFocus(boolean resumeRequest,String source){
        if(!canRequestFocus()){focusRecovery.cancel();return;}
        if(!focused){
            int result=Build.VERSION.SDK_INT>=26?manager.requestAudioFocus(focusRequest):
                manager.requestAudioFocus(focusListener,AudioManager.STREAM_MUSIC,AudioManager.AUDIOFOCUS_GAIN);
            focused=result==AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
            // Android 15 can reject a request before it reaches the focus
            // stack. A denied resume is not promised a later gain callback.
            // Distinct foreground signals and three delayed foreground-only
            // attempts share this resume's finite, cancellable recovery.
            focusRecovery.result(focused,resumeRequest);
            if(debug)Log.i(TAG,"focus request source="+source+" result="+result);
        }else focusRecovery.cancel();
        scheduleFocusRecovery();
        synchronized(lock){lock.notifyAll();}notifyChanged();
    }
    @SuppressWarnings("deprecation")
    private void abandonFocus(){
        focusRecovery.cancel();
        focused=false;
        if(manager!=null){if(Build.VERSION.SDK_INT>=26)manager.abandonAudioFocusRequest(focusRequest);else manager.abandonAudioFocus(focusListener);}
    }
    private void focusChanged(int change){
        // A real loss belongs to the current audio owner. Window or dialog
        // callbacks must never turn it into another automatic focus request.
        focusRecovery.cancel();
        synchronized(lock){focused=change==AudioManager.AUDIOFOCUS_GAIN;if(!focused)silenceLocked();lock.notifyAll();}
        notifyChanged();
    }
    private boolean runnable(){return !closed&&foreground&&focused&&enabled&&volume>0&&error==null;}
    private void silenceLocked(){
        if(output!=null){
            try{output.pause();output.flush();}catch(IllegalStateException ex){Log.w(TAG,"Audio device already stopped",ex);}
        }
    }
    private AudioTrack createOutput(){
        int minimum=AudioTrack.getMinBufferSize(RATE,AudioFormat.CHANNEL_OUT_STEREO,AudioFormat.ENCODING_PCM_16BIT);
        if(minimum<=0)throw new IllegalStateException("Stereo audio output unavailable");
        AudioTrack track=new AudioTrack.Builder().setAudioAttributes(attributes)
            .setAudioFormat(new AudioFormat.Builder().setSampleRate(RATE).setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build())
            .setTransferMode(AudioTrack.MODE_STREAM).setBufferSizeInBytes(Math.max(minimum,FRAMES*4*4)).build();
        if(track.getState()!=AudioTrack.STATE_INITIALIZED){track.release();throw new IllegalStateException("Audio output did not initialize");}
        return track;
    }
    private void run(){
        try{
            Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
            SequencedMusic.Catalog loadedCatalog;
            try(InputStream in=context.getAssets().open("dsmusic.bin")){loadedCatalog=SequencedMusic.readCatalog(in);}
            synchronized(lock){
                selected=MusicLibrary.restore(loadedCatalog.count(),selected,preferences.getBoolean("winnerV9",false));
                archive=MusicLibrary.position(loadedCatalog.count(),true,selected)>=0;
                catalog=loadedCatalog;
            }
            Log.i(TAG,"catalog count="+catalog.count()+" archive="+MusicLibrary.size(catalog.count(),true));notifyChanged();
            short[] samples=new short[FRAMES*2];SequencedMusic.Player player=null;
            int loaded=-1,loadedRevision=-1;long report=0;
            while(!closed){
                int id,version;
                synchronized(lock){
                    while(!closed&&!runnable())lock.wait();
                    if(closed)break;id=selected;version=revision;
                }
                if(player==null||loaded!=id||loadedRevision!=version){
                    SequencedMusic.Song song;
                    try(InputStream in=context.getAssets().open("dsmusic.bin")){song=SequencedMusic.readSong(in,catalog,id);}
                    SequencedMusic.Player next=SequencedMusic.newPlayer(song,RATE);
                    synchronized(lock){
                        if(!runnable()||selected!=id||revision!=version)continue;
                        silenceLocked();player=next;loaded=id;loadedRevision=version;report=0;
                    }
                    Log.i(TAG,"loaded track="+id+" name="+catalog.name(id));notifyChanged();
                }
                AudioTrack track;
                synchronized(lock){
                    if(!runnable()||revision!=loadedRevision)continue;
                    if(output==null)output=createOutput();track=output;
                    if(track.getPlayState()!=AudioTrack.PLAYSTATE_PLAYING){track.flush();track.play();}
                }
                player.render(samples,FRAMES,volume);
                int offset=0;
                while(offset<samples.length&&runnable()&&revision==loadedRevision){
                    int n=track.write(samples,offset,samples.length-offset,AudioTrack.WRITE_BLOCKING);
                    if(n<0)throw new IOException("AudioTrack write failed: "+n);
                    if(n==0){if(runnable()&&revision==loadedRevision)throw new IOException("Audio output made no progress");break;}offset+=n;
                }
                if(debug&&player.framesRendered()-report>=RATE*2){
                    int peak=0;for(short value:samples)peak=Math.max(peak,Math.abs((int)value));
                    Log.i(TAG,"progress track="+loaded+" rendered="+player.framesRendered()+" played="+
                        (track.getPlaybackHeadPosition() & 0xffffffffL)+" peak="+peak+" loops="+player.loopsCompleted());
                    report=player.framesRendered();
                }
            }
        }catch(InterruptedException ex){Thread.currentThread().interrupt();}
        catch(IOException|RuntimeException|OutOfMemoryError ex){
            error=ex.getMessage()!=null?ex.getMessage():ex.getClass().getSimpleName();
            Log.e(TAG,"Soundtrack stopped safely",ex);notifyChanged();
        }
        finally{
            synchronized(lock){if(output!=null){silenceLocked();output.release();output=null;}}
            if(error!=null)main.post(this::abandonFocus);
        }
    }
    @Override public void close(){
        synchronized(lock){closed=true;foreground=false;changed=null;silenceLocked();lock.notifyAll();}
        abandonFocus();worker.interrupt();
    }
}
