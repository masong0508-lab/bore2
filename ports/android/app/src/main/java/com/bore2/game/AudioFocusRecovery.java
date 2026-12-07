package com.bore2.game;

import java.util.function.BooleanSupplier;

/** Main-thread recovery budget for an audio-focus request denied on resume. */
final class AudioFocusRecovery {
    static final int TOP_RESUMED=1,WINDOW_FOCUSED=2;
    private static final long[] DELAYS_MILLIS={500,1000,2000};
    interface Scheduler { void postDelayed(Runnable action,long delayMillis); }
    private final int requiredForeground;
    private int pending,foreground,delayed;
    private long generation;
    private boolean armed,queued;

    AudioFocusRecovery(){this(true);}
    AudioFocusRecovery(boolean needsTopResumed){
        requiredForeground=WINDOW_FOCUSED|(needsTopResumed?TOP_RESUMED:0);
    }

    void result(boolean granted,boolean resumeRequest){
        if(granted)cancel();
        else if(resumeRequest){
            cancel();pending=TOP_RESUMED|WINDOW_FOCUSED;delayed=0;armed=true;
        }
    }
    void cancel(){pending=0;armed=false;queued=false;generation++;}
    void foreground(int signal,boolean active){
        if(active)foreground|=signal;
        else{
            boolean lost=(foreground&signal)!=0;
            foreground&=~signal;
            // An initial "not ready yet" notification is not a transition
            // away from a foreground session and must not discard its budget.
            if(lost)cancel();
        }
    }
    void background(){foreground=0;cancel();}
    private boolean ready(){return (foreground&requiredForeground)==requiredForeground;}
    boolean take(int signal,boolean eligible){
        if(!eligible){cancel();return false;}
        if((pending&signal)==0)return false;
        pending&=~signal;
        return true;
    }
    void schedule(Scheduler scheduler,BooleanSupplier eligible,Runnable request){
        if(!armed||queued||delayed>=DELAYS_MILLIS.length||!ready()||!eligible.getAsBoolean())return;
        long token=generation;
        queued=true;
        scheduler.postDelayed(()->{
            // An old foreground epoch must not consume or cancel a new one.
            if(token!=generation)return;
            queued=false;
            if(!ready()||!eligible.getAsBoolean()){cancel();return;}
            delayed++;
            request.run();
            // Only an actual grant ends waiting successfully. A denial spends
            // this slot without replenishing either finite recovery budget.
            if(token==generation)schedule(scheduler,eligible,request);
        },DELAYS_MILLIS[delayed]);
    }
}
