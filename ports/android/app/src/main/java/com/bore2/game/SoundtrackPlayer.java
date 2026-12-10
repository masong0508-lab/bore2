package com.bore2.game;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.media.AudioAttributes;
import android.media.AudioDeviceInfo;
import android.media.AudioFocusRequest;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRouting;
import android.media.AudioTrack;
import android.media.Spatializer;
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
    private static final int RATE=48000,FRAMES=1024;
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
    private final DeviceRoute device;
    private boolean spatialReady,spatialFailed,output51,outputHeadphones;
    private volatile int mixMode;
    private volatile SequencedMusic.Catalog catalog;
    private volatile String error;
    private volatile int selected,volume;
    private volatile boolean enabled,archive,foreground,focused,closed;
    private volatile Runnable changed;
    private volatile int revision,flushEpoch;

    SoundtrackPlayer(Context context){
        this.context=context.getApplicationContext();
        preferences=this.context.getSharedPreferences("soundtrack",Context.MODE_PRIVATE);
        manager=(AudioManager)this.context.getSystemService(Context.AUDIO_SERVICE);
        debug=(this.context.getApplicationInfo().flags&ApplicationInfo.FLAG_DEBUGGABLE)!=0;
        selected=preferences.getInt("track",1);
        volume=Math.max(0,Math.min(100,preferences.getInt("volume",55)));
        enabled=preferences.getBoolean("enabled",true);archive=preferences.getBoolean("archive",false);
        DeviceRoute route=null;
        if(Build.VERSION.SDK_INT>=33&&manager!=null){
            try{route=new DeviceRoute(this);}
            catch(RuntimeException ex){Log.w(TAG,"Spatial audio unavailable",ex);}
        }
        device=route;
        spatialReady=device!=null&&device.supported();
        int preferred=preferences.getInt("mixMode",spatialReady?StudioMixer.DEVICE:StudioMixer.STEREO);
        mixMode=validMode(preferred)?preferred:StudioMixer.STEREO;
        if(Build.VERSION.SDK_INT>=26)focusRequest=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(attributes).setWillPauseWhenDucked(true)
            .setOnAudioFocusChangeListener(focusListener,main).build();
        worker=new Thread(this::run,"BORE2 soundtrack");worker.start();
    }
    SequencedMusic.Catalog catalog(){return catalog;}
    int track(){return selected;}
    int volume(){return volume;}
    int mode(){return mixMode;}
    private static boolean validMode(int value){return value>=StudioMixer.STEREO&&value<=StudioMixer.CLASSIC;}
    void setMode(int value){
        if(!validMode(value)||closed)return;
        synchronized(lock){
            mixMode=value;
            spatialFailed=false;
        }
        // A new output format is applied at the next block boundary. The
        // score, archive, audio focus, volume and pause state stay in place.
        preferences.edit().putInt("mixMode",value).apply();
        notifyChanged();
    }
    String outputLabel(){
        synchronized(lock){
            switch(mixMode){
                case StudioMixer.HEADPHONES:return "Headphone surround · stereo";
                case StudioMixer.CLASSIC:return "Classic stereo";
                case StudioMixer.DEVICE:
                    if(!spatialReady||spatialFailed)return "Android spatial · stereo fallback";
                    return output51?"Android spatial · 5.1":"Android spatial · waiting";
                default:return "Studio stereo";
            }
        }
    }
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
    void resume(){foreground=true;checkRoute(false);requestFocus(true,"resume");}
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
            // A rapid pause and resume can both finish before a blocking
            // write returns zero. That return belongs to the old buffer.
            flushEpoch++;
            try{output.pause();output.flush();}catch(IllegalStateException ex){Log.w(TAG,"Audio device already stopped",ex);}
        }
    }
    private static AudioFormat format(int mask){
        return new AudioFormat.Builder().setSampleRate(RATE).setEncoding(AudioFormat.ENCODING_PCM_16BIT)
            .setChannelMask(mask).build();
    }

    /** Isolate Android 13 types from the Android 7–12 stereo path. */
    @android.annotation.TargetApi(33)
    private static final class DeviceRoute implements AudioRouting.OnRoutingChangedListener {
        final SoundtrackPlayer owner;
        final Spatializer spatializer;
        final AudioFormat surround=format(AudioFormat.CHANNEL_OUT_5POINT1);
        final Spatializer.OnSpatializerStateChangedListener listener;
        private int lastDevice=-1;
        DeviceRoute(SoundtrackPlayer owner){
            this.owner=owner;
            spatializer=owner.manager.getSpatializer();
            listener=new Spatializer.OnSpatializerStateChangedListener(){
                @Override public void onSpatializerAvailableChanged(Spatializer effect,boolean available){
                    owner.checkRoute(false);
                }
                @Override public void onSpatializerEnabledChanged(Spatializer effect,boolean enabled){
                    owner.checkRoute(false);
                }
            };
            spatializer.addOnSpatializerStateChangedListener(owner.main::post,listener);
        }
        boolean supported(){
            try{
                return spatializer.isEnabled()&&spatializer.isAvailable()
                    &&spatializer.canBeSpatialized(owner.attributes,surround);
            }catch(RuntimeException ex){Log.w(TAG,"Cannot query spatial audio",ex);return false;}
        }
        @Override public void onRoutingChanged(AudioRouting source){
            AudioDeviceInfo sink;
            synchronized(owner.lock){
                if(source!=owner.output||!owner.runnable())return;
                try{sink=source.getRoutedDevice();}
                catch(RuntimeException ex){Log.w(TAG,"Cannot query output route",ex);return;}
            }
            // A paused track can briefly report no sink. Neither that nor the
            // initial callback from opening a track is a reason to retry 5.1.
            if(sink==null)return;
            boolean moved=lastDevice!=-1&&lastDevice!=sink.getId();
            lastDevice=sink.getId();
            owner.checkRoute(moved);
        }
        static AudioAttributes headphones(AudioAttributes attrs){
            return new AudioAttributes.Builder(attrs).setIsContentSpatialized(true)
                .setSpatializationBehavior(AudioAttributes.SPATIALIZATION_BEHAVIOR_NEVER).build();
        }
        void close(){
            try{spatializer.removeOnSpatializerStateChangedListener(listener);}
            catch(RuntimeException ex){Log.w(TAG,"Spatial audio listener already released",ex);}
        }
    }
    private void checkRoute(boolean moved){
        if(closed||device==null)return;
        boolean ready=device.supported();
        synchronized(lock){
            if(ready==spatialReady&&!moved)return;
            spatialReady=ready;spatialFailed=false;
        }
        if(mixMode==StudioMixer.DEVICE)notifyChanged();
    }
    private AudioTrack createOutput(boolean surround,boolean headphones){
        AudioFormat pcm=surround?device.surround:format(AudioFormat.CHANNEL_OUT_STEREO);
        int minimum=AudioTrack.getMinBufferSize(RATE,pcm.getChannelMask(),AudioFormat.ENCODING_PCM_16BIT);
        if(minimum<=0)throw new IllegalStateException("Audio format unavailable");
        int channels=surround?6:2;
        AudioTrack track=new AudioTrack.Builder()
            .setAudioAttributes(headphones?DeviceRoute.headphones(attributes):attributes)
            .setAudioFormat(pcm).setTransferMode(AudioTrack.MODE_STREAM)
            .setBufferSizeInBytes(Math.max(minimum,FRAMES*channels*2*4)).build();
        try{
            if(track.getState()!=AudioTrack.STATE_INITIALIZED||track.getChannelCount()!=channels)
                throw new IllegalStateException("Audio output did not initialize with requested channels");
            if(device!=null){
                try{track.addOnRoutingChangedListener(device,main);}
                catch(RuntimeException ex){Log.w(TAG,"Audio route listener unavailable",ex);}
            }
            return track;
        }catch(RuntimeException ex){track.release();throw ex;}
    }
    private void releaseOutputLocked(){
        if(output==null)return;
        silenceLocked();
        if(device!=null){
            try{output.removeOnRoutingChangedListener(device);}
            catch(RuntimeException ex){Log.w(TAG,"Route listener already released",ex);}
        }
        output.release();output=null;output51=false;outputHeadphones=false;
    }
    private void fallbackLocked(Exception reason){
        Log.w(TAG,"5.1 unavailable on this route, using stereo",reason);
        // Retry only for a new route, a capability change or a user request.
        spatialFailed=true;
        releaseOutputLocked();
        notifyChanged();
    }
    private AudioTrack startOutputLocked(int mode){
        boolean surround=mode==StudioMixer.DEVICE&&spatialReady&&!spatialFailed;
        boolean headphones=mode==StudioMixer.HEADPHONES&&Build.VERSION.SDK_INT>=33;
        if(output!=null&&(surround!=output51||headphones!=outputHeadphones))releaseOutputLocked();
        try{
            if(output==null){
                output=createOutput(surround,headphones);
                output51=surround;outputHeadphones=headphones;
            }
            if(output.getPlayState()!=AudioTrack.PLAYSTATE_PLAYING){output.flush();output.play();}
            return output;
        }catch(RuntimeException ex){
            if(!surround)throw ex;
            fallbackLocked(ex);
            return startOutputLocked(mode);
        }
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
            short[] raw=new short[FRAMES*2],stereo=new short[FRAMES*2],surround=new short[FRAMES*6];
            SequencedMusic.Player player=null;
            StudioMixer mixer=null;
            int loaded=-1,loadedRevision=-1,appliedMode=-1;
            boolean applied51=false;
            long report=0;
            playback: while(!closed){
                int id,version;
                synchronized(lock){
                    while(!closed&&!runnable())lock.wait();
                    if(closed)break;id=selected;version=revision;
                }
                if(player==null||loaded!=id||loadedRevision!=version){
                    SequencedMusic.Song song;
                    try(InputStream in=context.getAssets().open("dsmusic.bin")){song=SequencedMusic.readSong(in,catalog,id);}
                    SequencedMusic.Player next=mixMode==StudioMixer.CLASSIC?
                        SequencedMusic.newPlayer(song,RATE):SequencedMusic.newStudioPlayer(song,RATE);
                    synchronized(lock){
                        if(!runnable()||selected!=id||revision!=version)continue;
                        silenceLocked();player=next;loaded=id;loadedRevision=version;report=0;appliedMode=-1;
                    }
                    Log.i(TAG,"loaded track="+id+" name="+catalog.name(id));notifyChanged();
                }
                AudioTrack track;short[] samples;
                int mode=mixMode,gain=volume,firstFrame=0;
                boolean rendered=false;
                while(true){
                    boolean multi;int epoch;
                    synchronized(lock){
                        if(!runnable()||revision!=loadedRevision)continue playback;
                        track=startOutputLocked(mode);multi=output51;epoch=flushEpoch;
                    }
                    if(mode!=appliedMode||multi!=applied51){
                        player.setStudio(mode!=StudioMixer.CLASSIC);
                        int profile=mode==StudioMixer.DEVICE&&!multi?StudioMixer.STEREO:mode;
                        mixer=mode==StudioMixer.CLASSIC?null:new StudioMixer(id,catalog.count(),profile,multi);
                        appliedMode=mode;applied51=multi;
                        if(debug){
                            String label=mode==StudioMixer.CLASSIC?"classic":mode==StudioMixer.HEADPHONES?"headphones":
                                mode==StudioMixer.DEVICE?(multi?"spatial51":"fallback"):"stereo";
                            Log.i(TAG,"mix mode="+mode+" output="+label+" channels="+(multi?6:2)+
                                " rate="+RATE+" rendered="+player.framesRendered());
                        }
                        notifyChanged();
                    }
                    if(!rendered)player.render(raw,FRAMES,mixer==null?gain:100);
                    samples=mixer==null?raw:multi?surround:stereo;
                    if(mixer!=null)mixer.process(raw,samples,FRAMES,gain);
                    int offset=firstFrame*(multi?6:2);
                    try{
                        while(offset<samples.length&&runnable()&&revision==loadedRevision&&flushEpoch==epoch){
                            int n=track.write(samples,offset,samples.length-offset,AudioTrack.WRITE_BLOCKING);
                            if(flushEpoch!=epoch)continue playback;
                            if(n<=0)throw new IOException("AudioTrack write failed: "+n);
                            offset+=n;
                        }
                        break;
                    }catch(IOException|RuntimeException ex){
                        synchronized(lock){
                            if(flushEpoch!=epoch||!runnable()||revision!=loadedRevision)continue playback;
                            if(!multi)throw ex;
                            fallbackLocked(ex);
                        }
                        // Reuse the unprocessed stereo block and skip the frames
                        // accepted by 5.1. Never advance the score twice.
                        rendered=true;firstFrame=offset/6;
                    }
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
            synchronized(lock){releaseOutputLocked();}
            if(error!=null)main.post(this::abandonFocus);
        }
    }
    @Override public void close(){
        synchronized(lock){closed=true;foreground=false;changed=null;silenceLocked();lock.notifyAll();}
        if(device!=null)device.close();
        abandonFocus();worker.interrupt();
    }
}
