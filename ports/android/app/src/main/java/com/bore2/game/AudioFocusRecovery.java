package com.bore2.game;

/** Main-thread recovery budget for an audio-focus request denied on resume. */
final class AudioFocusRecovery {
    static final int TOP_RESUMED=1,WINDOW_FOCUSED=2;
    private int pending;

    void result(boolean granted,boolean resumeRequest){
        if(granted)cancel();
        else if(resumeRequest)pending=TOP_RESUMED|WINDOW_FOCUSED;
    }
    void cancel(){pending=0;}
    boolean take(int signal,boolean eligible){
        if(!eligible){cancel();return false;}
        if((pending&signal)==0)return false;
        pending&=~signal;
        return true;
    }
}
