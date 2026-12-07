package com.bore2.game;

import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;
import java.util.PriorityQueue;

/** The real recovery budget, independent of Android's audio-service timing. */
public final class AudioFocusRecoveryTest {
    private static int checks;
    private static void check(boolean condition,String why){
        checks++;if(!condition)throw new AssertionError(why);
    }
    private static final class Task {
        final long at;
        final Runnable action;
        Task(long at,Runnable action){this.at=at;this.action=action;}
    }
    private static final class Clock implements AudioFocusRecovery.Scheduler {
        long now;
        final PriorityQueue<Task> tasks=new PriorityQueue<>(Comparator.comparingLong(task->task.at));
        @Override public void postDelayed(Runnable action,long delayMillis){
            tasks.add(new Task(now+delayMillis,action));
        }
        void advance(long target){
            while(!tasks.isEmpty()&&tasks.peek().at<=target){
                Task task=tasks.remove();now=task.at;task.action.run();
            }
            now=target;
        }
    }
    private static void ready(AudioFocusRecovery recovery){
        recovery.foreground(AudioFocusRecovery.TOP_RESUMED,true);
        recovery.foreground(AudioFocusRecovery.WINDOW_FOCUSED,true);
    }
    private static void exhaustedSignalsCanRecoverAfterForegroundSettles(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();
        // The observed API35 sequence: resume, top-resumed and focused-window
        // requests all fail before a future request can possibly be granted.
        recovery.result(false,true);
        recovery.foreground(AudioFocusRecovery.TOP_RESUMED,true);
        check(recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"observed top request");
        recovery.result(false,false);
        recovery.foreground(AudioFocusRecovery.WINDOW_FOCUSED,true);
        check(recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"observed window request");
        recovery.result(false,false);
        List<Long> attempts=new ArrayList<>();
        recovery.schedule(clock,()->true,()->{
            attempts.add(clock.now);recovery.result(true,false);
        });
        clock.advance(499);
        check(attempts.isEmpty(),"foreground recovery leaves time for system state to settle");
        clock.advance(500);
        check(attempts.equals(List.of(500L)),"three denied lifecycle requests retain a later bounded recovery opportunity");
        clock.advance(10000);
        check(attempts.size()==1,"grant cancels further automatic requests");
    }
    private static void delayedDenialsRemainBounded(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
        recovery.result(false,true);List<Long> attempts=new ArrayList<>();
        Runnable request=new Runnable(){
            @Override public void run(){
                attempts.add(clock.now);recovery.result(false,false);
                // SoundtrackPlayer also calls schedule after requestFocus;
                // the helper must coalesce that with its own continuation.
                recovery.schedule(clock,()->true,this);
            }
        };
        for(int i=0;i<20;i++)recovery.schedule(clock,()->true,request);
        check(clock.tasks.size()==1,"repeated readiness does not duplicate a timer");
        clock.advance(499);check(attempts.isEmpty(),"first delayed request cannot fire early");
        clock.advance(500);check(attempts.equals(List.of(500L)),"first retry waits 500 ms");
        clock.advance(1499);check(attempts.size()==1,"second retry waits its full additional second");
        clock.advance(1500);check(attempts.equals(List.of(500L,1500L)),"second retry timing");
        clock.advance(3499);check(attempts.size()==2,"third retry waits its full additional two seconds");
        clock.advance(3500);check(attempts.equals(List.of(500L,1500L,3500L)),"three finite delayed retries");
        for(int i=0;i<20;i++){
            ready(recovery);recovery.result(false,false);recovery.schedule(clock,()->true,request);
        }
        clock.advance(100000);
        check(attempts.size()==3&&clock.tasks.isEmpty(),"persistent denial never loops or rearms its delayed budget");
        recovery.result(false,true);recovery.schedule(clock,()->true,request);clock.advance(100500);
        check(attempts.size()==4,"only a new denied resume starts another delayed budget");
    }
    private static void grantStopsEachPossibleDelayedAttempt(){
        for(int grantAt=1;grantAt<=3;grantAt++){
            AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
            recovery.result(false,true);int[] attempts={0};final int expected=grantAt;
            recovery.schedule(clock,()->true,()->recovery.result(++attempts[0]==expected,false));
            clock.advance(10000);
            check(attempts[0]==expected,"grant at delayed attempt "+grantAt+" cancels later attempts");
            check(!recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"delayed grant cancels remaining top signal");
            check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"delayed grant cancels remaining window signal");
        }
    }
    private static void noDelayedBudgetWithoutDeniedResume(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
        int[] attempts={0};Runnable request=()->attempts[0]++;
        recovery.schedule(clock,()->true,request);
        recovery.result(false,false);recovery.schedule(clock,()->true,request);
        recovery.result(true,true);recovery.schedule(clock,()->true,request);
        clock.advance(10000);
        check(attempts[0]==0&&clock.tasks.isEmpty(),"ordinary grant and failed explicit controls do not arm automatic recovery");
    }
    private static void currentForegroundStateGatesDelayedRequests(){
        for(int first:new int[]{AudioFocusRecovery.TOP_RESUMED,AudioFocusRecovery.WINDOW_FOCUSED}){
            AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();int[] attempts={0};
            recovery.result(false,true);Runnable request=()->{attempts[0]++;recovery.result(true,false);};
            recovery.foreground(first,true);recovery.schedule(clock,()->true,request);
            check(clock.tasks.isEmpty(),"API35 requires both current foreground signals, first="+first);
            recovery.foreground(first==AudioFocusRecovery.TOP_RESUMED?AudioFocusRecovery.WINDOW_FOCUSED:AudioFocusRecovery.TOP_RESUMED,true);
            recovery.schedule(clock,()->true,request);clock.advance(500);
            check(attempts[0]==1,"either signal order can establish current readiness");
        }
        AudioFocusRecovery legacy=new AudioFocusRecovery(false);Clock clock=new Clock();int[] attempts={0};
        legacy.result(false,true);legacy.foreground(AudioFocusRecovery.WINDOW_FOCUSED,true);
        legacy.schedule(clock,()->true,()->{attempts[0]++;legacy.result(true,false);});clock.advance(500);
        check(attempts[0]==1,"API24-28 have no top-resumed callback and use current window focus");
    }
    private static void readinessLossAndBackgroundCancelTimers(){
        for(int lost:new int[]{AudioFocusRecovery.TOP_RESUMED,AudioFocusRecovery.WINDOW_FOCUSED}){
            AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();int[] attempts={0};ready(recovery);
            recovery.result(false,true);Runnable request=()->attempts[0]++;
            recovery.schedule(clock,()->true,request);
            recovery.foreground(lost,false);recovery.foreground(lost,true);
            recovery.schedule(clock,()->true,request);clock.advance(10000);
            check(attempts[0]==0,"a focus/window loss cancels, and regaining readiness cannot rearm, signal="+lost);
            check(!recovery.take(lost,true),"negative readiness also cancels immediate recovery");
        }
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();int[] attempts={0};ready(recovery);
        recovery.result(false,true);Runnable request=()->{attempts[0]++;recovery.result(true,false);};
        recovery.schedule(clock,()->true,request);recovery.background();
        recovery.result(false,true);recovery.schedule(clock,()->true,request);clock.advance(1000);
        check(attempts[0]==0,"a new resume cannot use the previous window/top readiness");
        ready(recovery);recovery.schedule(clock,()->true,request);clock.advance(1500);
        check(attempts[0]==1,"fresh readiness can recover the new resume");
    }
    private static void foregroundSignalsBeforeResumeRemainUsable(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();int[] attempts={0};ready(recovery);
        check(!recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,false),"pre-resume callback cannot request audio");
        recovery.schedule(clock,()->true,()->attempts[0]++);
        check(clock.tasks.isEmpty(),"ready signals alone do not schedule playback");
        recovery.result(false,true);
        recovery.schedule(clock,()->true,()->{attempts[0]++;recovery.result(true,false);});clock.advance(500);
        check(attempts[0]==1,"already-current readiness need not be delivered twice after resume");
    }
    private static void initialFalseSignalsDoNotCancelANewResume(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();int[] attempts={0};
        recovery.result(false,true);
        recovery.foreground(AudioFocusRecovery.TOP_RESUMED,false);
        recovery.foreground(AudioFocusRecovery.WINDOW_FOCUSED,false);
        recovery.schedule(clock,()->true,()->attempts[0]++);
        check(clock.tasks.isEmpty(),"initial not-ready state cannot schedule a request");
        recovery.foreground(AudioFocusRecovery.TOP_RESUMED,true);
        check(recovery.take(AudioFocusRecovery.TOP_RESUMED,true),"initial false callbacks must preserve the first real foreground opportunity");
        recovery.result(false,false);recovery.foreground(AudioFocusRecovery.WINDOW_FOCUSED,true);
        check(recovery.take(AudioFocusRecovery.WINDOW_FOCUSED,true),"first focused window retains its opportunity");
        recovery.result(false,false);
        recovery.schedule(clock,()->true,()->{attempts[0]++;recovery.result(true,false);});clock.advance(500);
        check(attempts[0]==1,"initial false notifications do not consume the later delayed recovery budget");
    }
    private static void cancellationAndEligibilityRejectQueuedWork(){
        // SoundtrackPlayer funnels focus callbacks, explicit controls,
        // pause/disable/mute/close and error cleanup through cancel().
        for(int cancelAfter:new int[]{0,500}){
            AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
            recovery.result(false,true);int[] attempts={0};
            Runnable request=()->{attempts[0]++;recovery.result(false,false);};
            recovery.schedule(clock,()->true,request);clock.advance(cancelAfter);
            int before=attempts[0];recovery.cancel();recovery.schedule(clock,()->true,request);clock.advance(10000);
            check(attempts[0]==before,"explicit cancellation invalidates queued work before/after a denial");
        }
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
        recovery.result(false,true);boolean[] eligible={true};int[] attempts={0};
        Runnable request=()->attempts[0]++;
        recovery.schedule(clock,()->eligible[0],request);eligible[0]=false;clock.advance(500);
        eligible[0]=true;recovery.schedule(clock,()->eligible[0],request);clock.advance(10000);
        check(attempts[0]==0,"execution rechecks mute/background/closed/error eligibility and permanently cancels on loss");
    }
    private static void staleEpochCannotConsumeOrCancelNewResume(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
        recovery.result(false,true);int[] oldAttempts={0},oldEligibilityReads={0},newAttempts={0};
        recovery.schedule(clock,()->{oldEligibilityReads[0]++;return true;},()->oldAttempts[0]++);
        clock.advance(200);recovery.background();ready(recovery);recovery.result(false,true);
        recovery.schedule(clock,()->true,()->{newAttempts[0]++;recovery.result(true,false);});
        clock.advance(500);
        check(oldAttempts[0]==0&&newAttempts[0]==0,"old callback is inert before new timer is due");
        check(oldEligibilityReads[0]==1,"stale callback cannot even query or cancel the new lifecycle");
        clock.advance(700);
        check(newAttempts[0]==1,"new resume retains its full budget after old callback fires");
    }
    private static void focusLossAfterGrantNeverReclaimsThroughTimers(){
        AudioFocusRecovery recovery=new AudioFocusRecovery();Clock clock=new Clock();ready(recovery);
        recovery.result(false,true);int[] attempts={0};Runnable request=()->attempts[0]++;
        recovery.schedule(clock,()->true,request);
        recovery.result(true,false);recovery.cancel(); // granted, then legitimate loss to another app
        recovery.foreground(AudioFocusRecovery.WINDOW_FOCUSED,false);ready(recovery);
        recovery.schedule(clock,()->true,request);clock.advance(10000);
        check(attempts[0]==0,"focus loss after grant cannot be reclaimed by stale timer or dialog events");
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
        exhaustedSignalsCanRecoverAfterForegroundSettles();
        delayedDenialsRemainBounded();grantStopsEachPossibleDelayedAttempt();noDelayedBudgetWithoutDeniedResume();
        currentForegroundStateGatesDelayedRequests();readinessLossAndBackgroundCancelTimers();
        foregroundSignalsBeforeResumeRemainUsable();initialFalseSignalsDoNotCancelANewResume();
        cancellationAndEligibilityRejectQueuedWork();
        staleEpochCannotConsumeOrCancelNewResume();focusLossAfterGrantNeverReclaimsThroughTimers();
        deniedResumeCanRecover();failedRetriesDoNotRearm();windowAndTopOrderAreIndependent();
        realFocusEventsCancelRecovery();lossOfEligibilityCancelsRecovery();normalGrantAndUserFailureDoNotRetry();
        System.out.println("Audio focus recovery: "+checks+" lifecycle and finite-budget checks PASS");
    }
}
