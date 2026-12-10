package com.bore2.game;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.util.Log;
import android.widget.Toast;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** User-selected portable life files; game state remains owned by MainActivity. */
final class LifeBackupFiles {
    interface Host {
        boolean idle();
        void checkpoint();
        void suppressWorldSaves(boolean value);
        void reloadLife();
    }
    private static final int EXPORT=6201,IMPORT=6202;
    private static final String TAG="BoreLifeBackup";
    private final Activity owner;
    private final SharedPreferences prefs;
    private final Host host;
    private final ExecutorService io=Executors.newSingleThreadExecutor();
    private AlertDialog dialog;
    private boolean busy,closed;
    private int operation;

    LifeBackupFiles(Activity owner,SharedPreferences prefs,Host host) {
        this.owner=owner;this.prefs=prefs;this.host=host;
    }
    void restoreOnly(){if(ready())pick(IMPORT);}
    void show() {
        if(!ready())return;
        dialog=new AlertDialog.Builder(owner).setTitle("Life saves")
            .setMessage("Export your world, character, pets, home and progress to a file you can keep before replacing the app. Restore a saved life here. Music settings are separate.")
            .setPositiveButton("Export life",(d,w)->pick(EXPORT))
            .setNeutralButton("Restore life",(d,w)->pick(IMPORT))
            .setNegativeButton("Close",null).show();
    }
    private boolean alive(){return !closed&&!owner.isFinishing()&&!owner.isDestroyed();}
    private boolean ready() {
        if(!alive())return false;
        if(busy){notice("Finish the current file operation first");return false;}
        if(!host.idle()){notice("Leave the building and finish moving before using life saves");return false;}
        return true;
    }
    private void pick(int request) {
        if(!ready())return;
        host.checkpoint();
        Intent intent=new Intent(request==EXPORT?Intent.ACTION_CREATE_DOCUMENT:Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType(request==EXPORT?"application/octet-stream":"*/*");
        if(request==EXPORT)intent.putExtra(Intent.EXTRA_TITLE,"BORE2-life.bore2save");
        busy=true;
        try {owner.startActivityForResult(intent,request);}
        catch(ActivityNotFoundException unavailable) {
            busy=false;message("File picker unavailable","Enable a document picker to export or restore a life. Your current life has not been replaced.");
        }
    }
    boolean result(int request,int result,Intent data) {
        if(request!=EXPORT&&request!=IMPORT)return false;
        busy=false;
        if(!alive()||result!=Activity.RESULT_OK||data==null||data.getData()==null)return true;
        Uri uri=data.getData();
        if(!"content".equals(uri.getScheme())) {
            message("File unavailable","Choose a file through the document picker.");return true;
        }
        if(!ready())return true;
        if(request==EXPORT)export(uri);else read(uri);
        return true;
    }
    private void export(Uri uri) {
        final byte[] bytes;
        try {host.checkpoint();bytes=LifeBackup.encode(prefs.getAll());}
        catch(IOException|RuntimeException invalid) {
            Log.w(TAG,"Unable to capture current life",invalid);
            message("Could not export life","The current save could not be copied. Keep this installation and try again after returning to your life.");return;
        }
        final int token=begin("Exporting life","Writing your life backup…");
        io.execute(()->{
            Exception failure=null;
            try(OutputStream output=owner.getContentResolver().openOutputStream(uri,"wt")) {
                if(output==null)throw new IOException("Provider returned no output stream");
                output.write(bytes);output.flush();
            }catch(IOException|RuntimeException error){failure=error;}
            final Exception error=failure;
            owner.runOnUiThread(()->{
                if(!finish(token))return;
                if(error==null)message("Life exported","Your life backup was saved. Keep this file before replacing the app.");
                else {Log.w(TAG,"Export failed",error);message("Could not export life","The file could not be written completely. Choose another location and try again; keep the app installed until export succeeds.");}
            });
        });
    }
    private void read(Uri uri) {
        final int token=begin("Reading life backup","Checking the selected file…");
        io.execute(()->{
            Map<String,Object> snapshot=null;Exception failure=null;
            try(InputStream input=owner.getContentResolver().openInputStream(uri)) {
                if(input==null)throw new IOException("Provider returned no input stream");
                snapshot=LifeBackup.decode(LifeBackup.readBounded(input));
            }catch(IOException|RuntimeException error){failure=error;}
            final Map<String,Object> loaded=snapshot;final Exception error=failure;
            owner.runOnUiThread(()->{
                if(!finish(token))return;
                if(error!=null) {
                    Log.w(TAG,"Read rejected",error);
                    message("Could not read life backup","Choose a complete BORE 2 life backup made by a supported version. No life was replaced.");
                }else confirm(loaded);
            });
        });
    }
    private void confirm(Map<String,Object> snapshot) {
        if(!ready())return;
        int minute=(Integer)snapshot.get("minute"),homeX=(Integer)snapshot.get("homeX"),homeY=(Integer)snapshot.get("homeY");
        String home=homeX<0?"No rented home":"Home at "+homeX+", "+homeY;
        FamilyDog dog=FamilyDog.load((String)snapshot.get(FamilyDog.KEY),(Integer)snapshot.get("seed"));
        String text=snapshot.get("avatarName")+"\nDay "+((Integer)snapshot.get("lifeDay")+1)+" · "+
            String.format(Locale.ROOT,"%02d:%02d",minute/60,minute%60)+"\nFunds $"+snapshot.get("funds")+
            "\n"+home+"\n"+(dog==null?"No family dog":"Dog · "+dog.summary())+"\n\nReplace this device's current world and life with this backup?";
        dialog=new AlertDialog.Builder(owner).setTitle("Restore this life?").setMessage(text)
            .setPositiveButton("Replace life",(d,w)->restore(snapshot)).setNegativeButton("Cancel",null).show();
    }
    private void restore(Map<String,Object> snapshot) {
        if(!ready())return;
        host.checkpoint();
        // Retire old Activity writes before either commit or the recreation pause.
        host.suppressWorldSaves(true);
        final int token=begin("Restoring life","Saving the selected life…");
        // Only the small local preferences transaction stays on the main
        // thread: another Activity must not load an intermediate snapshot
        // between commit and rollback. Document-provider IO remains asynchronous.
        LifeRestore.Result result;
        try {result=LifeRestore.apply(new LifeRestore.Store(){
            public Map<String,Object> read(){return currentWorld();}
            public boolean write(Map<String,Object> values){return writeWorld(values);}
        },snapshot);}catch(RuntimeException error){Log.w(TAG,"Restore failed before write",error);result=LifeRestore.Result.STORAGE_FAILED;}
        if(!finish(token))return;
        if(result==LifeRestore.Result.SUCCESS) {
            notice("Life restored");host.reloadLife();
        }else {
            host.suppressWorldSaves(false);
            message("Could not restore life",result==LifeRestore.Result.PREVIOUS_RESTORED?
                "The new save could not be written. Your previous life is still active.":
                "Storage did not confirm the save. Your previous life is still active; keep your backup file and free storage before trying again.");
        }
    }
    private Map<String,Object> currentWorld() {
        Map<String,?> all=prefs.getAll();Map<String,Object> values=new HashMap<>();
        for(String key:LifeBackup.restoreKeys())if(all.containsKey(key))values.put(key,all.get(key));
        return values;
    }
    private boolean writeWorld(Map<String,Object> values) {
        SharedPreferences.Editor edit=prefs.edit();
        for(String key:LifeBackup.restoreKeys()) {
            if(!values.containsKey(key)){edit.remove(key);continue;}
            Object value=values.get(key);
            if(value instanceof Integer)edit.putInt(key,(Integer)value);
            else if(value instanceof Boolean)edit.putBoolean(key,(Boolean)value);
            else if(value instanceof String)edit.putString(key,(String)value);
            else throw new IllegalArgumentException("Unsupported world value");
        }
        return edit.commit();
    }
    private int begin(String title,String text) {
        busy=true;int token=++operation;
        dismiss();dialog=new AlertDialog.Builder(owner).setTitle(title).setMessage(text).setCancelable(false).show();
        return token;
    }
    private boolean finish(int token) {
        if(!alive()||token!=operation)return false;
        busy=false;dismiss();return true;
    }
    private void message(String title,String text) {
        if(!alive())return;dismiss();
        dialog=new AlertDialog.Builder(owner).setTitle(title).setMessage(text).setPositiveButton("OK",null).show();
    }
    private void notice(String text){if(alive())Toast.makeText(owner,text,Toast.LENGTH_LONG).show();}
    private void dismiss(){if(dialog!=null){dialog.dismiss();dialog=null;}}
    // The previous owner retires its callbacks; an already opened provider
    // stream still gets its normal close even if its Activity is destroyed.
    void close(){closed=true;operation++;dismiss();io.shutdown();}
}
