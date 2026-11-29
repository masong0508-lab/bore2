package com.bore2.game;

/** The real recovery budget, independent of Android's audio-service timing. */
public final class AudioFocusRecoveryTest {
    private static int checks;
    private static void check(boolean condition,String why){
        checks++;if(!condition)throw new AssertionError(why);
    }
    private static void deniedResumeCanRecover(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"no retry before a denied resume");
        recovery.result(false,true);
        check(recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"denied resume retries when activity becomes top resumed");
        recovery.result(true,false);
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"grant cancels remaining window retry");
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"grant cancels repeated top callbacks");
    }
    private static void failedRetriesDoNotRearm(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();
        recovery.result(false,true);
        check(recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"first top signal may retry");
        recovery.result(false,false);
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"failed top retry cannot repeat");
        check(recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"later focused window offers one distinct opportunity");
        recovery.result(false,false);
        for(int i=0;i<4;i++){
            check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"exhausted top signal cannot keep requesting focus");
            check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"dialog focus cycles cannot rearm an exhausted request");
        }
    }
    private static void windowAndTopOrderAreIndependent(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,false),"window focus before resume never requests audio");
        recovery.result(false,true);
        check(recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"window signal can be the first retry");
        recovery.result(false,false);
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"window signal is consumed once");
        check(recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"top signal remains available after a failed window retry");
        recovery.result(false,false);
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"reverse ordering has the same finite budget");
    }
    private static void realFocusEventsCancelRecovery(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();
        recovery.result(false,true);
        // The adapter cancels on any audio-focus callback, including a loss
        // to another app. Window events must not then steal that focus back.
        recovery.cancel();
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"audio-focus callback cancels top retry");
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"audio-focus callback cancels window retry");
    }
    private static void lossOfEligibilityCancelsRecovery(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();
        recovery.result(false,true);
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,false),"paused, disabled, muted or closed player cannot retry");
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"regaining eligibility cannot revive an old request");
        recovery.result(false,true);
        check(recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"a new denied resume starts a fresh budget");
    }
    private static void normalGrantAndUserFailureDoNotRetry(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();
        recovery.result(true,true);
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"ordinary successful resume has no retry");
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"opening and closing a dialog after grant has no retry");
        recovery.result(false,false);
        check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"failed user request does not arm lifecycle recovery");
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"only a denied resume arms the window recovery");
        recovery.result(false,true);
        recovery.cancel(); // explicit user action starts its own focus request
        recovery.result(false,false);
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"explicit user action clears pending startup recovery");
    }
    public static void main(String[] args){
        deniedResumeCanRecover();failedRetriesDoNotRearm();windowAndTopOrderAreIndependent();
        realFocusEventsCancelRecovery();lossOfEligibilityCancelsRecovery();normalGrantAndUserFailureDoNotRetry();
        System.out.println("Audio focus recovery: "+checks+" lifecycle and finite-budget checks PASS");
    }
}
