package com.bore2.game;

import android.content.Context;
import android.graphics.Canvas;
import android.os.SystemClock;
import android.util.Log;
import android.view.MotionEvent;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public final class IndoorContinuityViewTest implements InteriorView.Listener {
    private static final int SEED=1234,HOME=27263466,MEMBER=27329001,JUNO=27197933,PLAYER=170;
    private static final String START="transit start id=27329001 from=191 to=175 hops=3 path=191,173,174,175";
    private static final String ARRIVED="transit arrived id=27329001 to=175";
    private static BuildingPlan building;
    private final InteriorView view;
    private final List<String> events=new ArrayList<>();

    public void arrived(int action,int cell){events.add("arrived "+action+" "+cell);}
    public void message(String message){events.add(message);}
    public void moveFurniture(int slot,int cell){throw new AssertionError("unexpected furniture move");}
    public void talkResident(int id){events.add("talk "+id);}

    private static void check(boolean ok,String message){
        if(!ok)throw new AssertionError(message+"; movement="+Log.movement);
    }
    private static long count(String prefix){return Log.movement.stream().filter(s->s.startsWith(prefix)).count();}
    private IndoorContinuityViewTest(boolean debug){
        this(debug,building.floor(0),PLAYER,building.landing);
        people(InteriorPlan.SOFA,HomeRoutine.CLEAN);
        view.setMotionEnabled(true);
        people(InteriorPlan.HOBBY,HomeRoutine.HOBBY);
        check(view.callbackCount()==0,"motion scheduled before onResume");
        view.setActive(true);
    }
    private IndoorContinuityViewTest(boolean debug,InteriorPlan room,int player,int stairs){
        SystemClock.now=1000;Log.movement.clear();
        Context context=new Context();
        if(!debug)context.getApplicationInfo().flags=0;
        view=new InteriorView(context,this);
        view.open(room,player,stairs);
    }
    private void people(int service,int task){
        view.setPeople(SEED,new int[]{MEMBER},new int[]{service},new int[]{task});
    }
    private static IndoorContinuityViewTest doorway(){
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(true);
        for(int i=0;i<200&&count(START)==0;i++)t.view.nextCallback();
        check(count(START)==1,"generated transit missing");
        t.view.advance(320);
        t.atCell(173);
        return t;
    }
    private Canvas draw(){
        Canvas c=new Canvas();view.onDraw(c);
        check(c.actors>=1&&c.actors<=5,"expected a player and bounded crowd");
        return RecordedActors.rosterOrder(view,c);
    }
    // Each draw supplies both actor centers and the actual canvas scale.
    // The player is at rest at PLAYER whenever this helper reads the board.
    private float x(Canvas c,int cell){return c.actorX[c.actors-1]+(cell%18-PLAYER%18)*c.tile;}
    private float y(Canvas c,int cell){return c.actorY[c.actors-1]+(cell/18-PLAYER/18)*c.tile;}
    private void atCell(int cell){
        Canvas c=draw();
        check(Math.abs(c.actorX[0]-x(c,cell))<.01f&&Math.abs(c.actorY[0]-y(c,cell))<.01f,
              "resident not rendered at "+cell);
    }
    private void tapFloor(int cell){
        Canvas c=draw();view.onTouchEvent(new MotionEvent(x(c,cell),y(c,cell)));
    }
    private void tapResident(){
        Canvas c=draw();view.onTouchEvent(new MotionEvent(c.actorX[0],c.actorY[0]));
    }
    private void frozen(long interval){
        Canvas before=draw();int calls=view.calls;
        check(view.callbackCount()==0,"hidden callback still pending");
        view.advance(interval);
        Canvas after=draw();
        check(view.calls==calls&&view.callbackCount()==0,"hidden callback executed");
        check(before.actorX[0]==after.actorX[0]&&before.actorY[0]==after.actorY[0],"resident progressed while hidden");
    }
    private static void pausedRosterAddition(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        v.advance(37);t.tapResident();v.focus(false);
        Canvas before=t.draw();
        v.setPeople(SEED,new int[]{MEMBER,JUNO},new int[]{InteriorPlan.HOBBY,InteriorPlan.SOFA},
                    new int[]{HomeRoutine.HOBBY,HomeRoutine.CLEAN});
        Canvas after=t.draw();
        check(after.actors==3&&before.actorX[0]==after.actorX[0]&&before.actorY[0]==after.actorY[0],
              "adding Juno moved Ben away from his paused painted center");
        check(v.busy(),"adding Juno cancelled Ben's pending TALK");
        t.frozen(5300);v.setMotionEnabled(false);v.focus(true);
        check(count("transit resumed id=27329001 elapsed=357 cell=173")==1,"roster refresh changed elapsed time");
        v.advance(602);check(count(ARRIVED)==0&&t.events.isEmpty(),"arrived before the remaining 603 ms");
        v.advance(1);check(count(ARRIVED)==1&&count("transit dispatch")==1,"arrival or TALK missing at 960 ms");
        v.advance(3000);check(t.events.equals(List.of("arrived -1 174","talk "+MEMBER)),"wrong TALK "+t.events);
    }
    private void roster(int[] ids,int... roles){
        int[] tasks=new int[ids.length];Arrays.fill(tasks,HomeRoutine.CLEAN);
        view.setPeople(SEED,ids,roles,tasks);
    }
    private static final String SECOND_START="transit start id=27329001 from=191 to=192 hops=3 path=191,173,174,192";
    private static IndoorContinuityViewTest secondResidentWalking(){
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(true,building.floor(0),PLAYER,building.landing);
        t.roster(new int[]{100,MEMBER},InteriorPlan.SOFA,InteriorPlan.SOFA);
        t.roster(new int[]{100,MEMBER},InteriorPlan.BED,InteriorPlan.KITCHEN);
        t.view.setMotionEnabled(true);t.view.setActive(true);
        for(int i=0;i<250&&count(SECOND_START)==0&&t.view.callbackCount()>0;i++)t.view.nextCallback();
        check(count(SECOND_START)==1,"second resident missing from doorway");
        t.view.advance(357);return t;
    }
    private static void compactWhilePaused(){
        IndoorContinuityViewTest t=secondResidentWalking();InteriorView v=t.view;
        Canvas frame=t.draw();
        MotionEvent survivor=new MotionEvent(frame.actorX[1],frame.actorY[1]);
        v.focus(false);
        t.roster(new int[]{JUNO,MEMBER},InteriorPlan.SOFA,InteriorPlan.KITCHEN);
        v.onTouchEvent(survivor); // Never redraw between compaction and the tap.
        check(count("transit queued id=27329001 elapsed=357 cell=173 action=-5 target=27329001")==1,
              "survivor's old painted tile selected the new occupant of index 1");
        Canvas after=t.draw();
        check(after.actors==3&&after.actorX[0]==frame.actorX[1]&&after.actorY[0]==frame.actorY[1],
              "compacted mover lost its paused position");
        t.frozen(2700);v.setMotionEnabled(false);v.focus(true);v.advance(602);
        check(count("transit arrived id="+MEMBER+" to=192")==0,"compacted mover landed early");
        v.advance(1);
        check(count("transit arrived id="+MEMBER+" to=192")==1&&
              count("transit dispatch id=27329001 elapsed=960 cell=192 action=-5 target=27329001")==1,
              "compacted mover did not deliver exactly one TALK at landing");
        v.advance(5000);
        check(t.events.size()==2&&t.events.get(1).equals("talk "+MEMBER),"compaction redirected TALK "+t.events);
    }
    private static void departingTarget(){
        IndoorContinuityViewTest t=secondResidentWalking();InteriorView v=t.view;
        Canvas frame=t.draw();MotionEvent tap=new MotionEvent(frame.actorX[0],frame.actorY[0]);
        v.onTouchEvent(tap);
        check(v.busy()&&count("transit queued id=27329001 elapsed=357 cell=173 action=-5 target=100")==1,
              "TALK did not target stationary resident");
        if(v.canRefreshPeople())t.roster(new int[]{MEMBER},InteriorPlan.KITCHEN);
        check(!v.busy(),"refresh guard kept a pending TALK for a departed target");
        // Even if the same resident returns before repaint, the old frame is no longer valid.
        t.roster(new int[]{100,MEMBER},InteriorPlan.SOFA,InteriorPlan.KITCHEN);
        v.onTouchEvent(tap);v.setMotionEnabled(false);v.advance(5000);
        check(count("transit arrived id=27329001 to=192")==1&&count("transit dispatch")==1&&
              t.events.stream().noneMatch(e->e.startsWith("talk ")),"departed pixels resurrected a TALK "+t.events);
    }
    private static void refreshDuringPlayerRoute(){
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(true,building.floor(0),PLAYER,building.landing);
        InteriorView v=t.view;v.setActive(true);
        t.roster(new int[]{100},InteriorPlan.SOFA);
        t.tapFloor(172);
        check(v.busy()&&!v.canRefreshPeople(),"moving player allowed a crowd change on the active route");
        t.roster(new int[]{JUNO},InteriorPlan.SOFA);
        check(count("resident roster people=")==1,"setter changed occupancy during a player route");
        v.advance(1000);
        check(t.events.equals(List.of("arrived -1 172"))&&v.canRefreshPeople(),"completed route left refresh blocked");
        if(v.canRefreshPeople())t.roster(new int[]{JUNO},InteriorPlan.SOFA);
        check(count("resident roster people="+JUNO+":")==1,"missing fresh roster after player arrived");
    }
    private static void landingAdmission(){
        // In this furnished footprint 95 is the only free safe seat after a 95→94→93 crossing.
        int[] raw=new int[327];raw[0]=1;raw[1]=raw[2]=3;
        for(int y=3;y<7;y++)for(int x=3;x<6;x++)raw[3+18*y+x]=1;
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(true,InteriorPlan.create(raw,1),57,-1);
        InteriorView v=t.view;
        t.roster(new int[]{1},InteriorPlan.SOFA);t.roster(new int[]{1},InteriorPlan.HOBBY);
        v.setMotionEnabled(true);v.setActive(true);v.advance(550+125);
        check(count("transit start id=1 from=95 to=93 hops=2")==1,"two-edge crossing missing");
        t.roster(new int[]{1,2},InteriorPlan.HOBBY,InteriorPlan.SOFA);
        t.roster(new int[]{3,1},InteriorPlan.SOFA,InteriorPlan.HOBBY);
        check(t.draw().actors==2,"admitted onto live crossing");
        v.setMotionEnabled(false);v.advance(514);
        check(t.draw().actors==2,"admitted before landing");
        v.advance(1);
        check(t.draw().actors==3&&count("resident roster people=1:93,3:95")==1,"latest newcomer missing at landing");
        v.advance(10000);check(v.callbackCount()==0&&count("transit arrived id=1 to=93")==1,"idle retry or extra arrival");
    }
    private static void rolesAfterPermutation(){
        IndoorContinuityViewTest t=secondResidentWalking();
        t.roster(new int[]{MEMBER,100},InteriorPlan.KITCHEN,InteriorPlan.BED);
        t.view.advance(90000);
        for(int[] expected:new int[][]{{MEMBER,InteriorPlan.KITCHEN},{100,InteriorPlan.BED}}){
            check(Log.movement.stream().anyMatch(s->s.startsWith("resident goal id="+expected[0]+" ")&&
                  s.endsWith("service="+expected[1])),"wrong goal after role permutation for "+expected[0]);
        }
    }
    private static void priorityEvictsTalkTarget(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        int[] candidates={MEMBER,2,3,4,5};int sofa=InteriorPlan.SOFA;
        int[] roles={InteriorPlan.HOBBY,sofa,sofa,sofa,sofa};
        t.roster(candidates,roles);Canvas frame=t.draw();
        check(frame.actors==5,"priority fixture needs a full room");
        v.onTouchEvent(new MotionEvent(frame.actorX[3],frame.actorY[3]));
        check(count("transit queued id=27329001 elapsed=320 cell=173 action=-5 target=4")==1,"wrong stationary target");
        v.setPeople(SEED,candidates,roles,null,5);
        check(!v.busy(),"new priority kept TALK to evicted resident");
        v.setMotionEnabled(false);v.advance(3000);
        check(count(ARRIVED)==1&&count("transit dispatch")==0&&t.events.isEmpty(),"eviction cancelled mover or dispatched TALK");
    }
    private static void replacementCannotInheritPixels(){
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(true,building.floor(0),PLAYER,building.landing);
        t.view.setActive(true);
        t.roster(new int[]{100},InteriorPlan.SOFA);Canvas frame=t.draw();
        t.roster(new int[]{116},InteriorPlan.SOFA);
        check(Log.movement.contains("resident roster people=100:228")&&Log.movement.contains("resident roster people=116:228"),
              "new actor must occupy the departed actor's old tile");
        t.view.onTouchEvent(new MotionEvent(frame.actorX[0],frame.actorY[0]));t.view.advance(3000);
        check(t.events.equals(List.of("No clear path")),"unpainted replacement inherited old pixel "+t.events);
    }
    private static void stablePaintedRoster(){
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(true,building.floor(0),PLAYER,building.landing);
        int sofa=InteriorPlan.SOFA;
        t.roster(new int[0]);check(Log.movement.equals(List.of("resident roster people=")),"initial empty room snapshot missing");
        t.roster(new int[]{JUNO,MEMBER,42,43,44},sofa,sofa,sofa,sofa,sofa);
        Canvas initial=t.draw();
        check(count("resident roster people=27197933:228,27329001:245,42:226,43:229")==1,"initial roster protocol");
        t.roster(new int[]{44,43,MEMBER,42,JUNO},InteriorPlan.BED,sofa,sofa,sofa,sofa);
        Canvas after=t.draw();
        for(int i=0;i<4;i++)check(initial.actorX[i]==after.actorX[i]&&initial.actorY[i]==after.actorY[i],
                                   "overflow or reorder moved a continuing resident");
        t.roster(new int[]{44,MEMBER,42},sofa,sofa,sofa);
        after=t.draw();
        for(int i=0;i<2;i++)check(initial.actorX[i+1]==after.actorX[i]&&initial.actorY[i+1]==after.actorY[i],
                                   "delta changed surviving resident's seat");
        t.roster(new int[0]);check(t.draw().actors==1&&Log.movement.contains("resident roster people="),"empty roster protocol");
    }
    private static void lifecycle(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        v.advance(37);Canvas before=t.draw();
        v.focus(false);v.focus(false);v.show(false);t.frozen(3000);
        v.focus(true);t.frozen(1200);
        v.show(true);v.show(true);v.focus(true);
        Canvas resumed=t.draw();
        check(before.actorX[0]==resumed.actorX[0]&&before.actorY[0]==resumed.actorY[0],"jumped across focus loss");
        v.advance(125);v.showWindow(false);v.showWindow(false);v.focus(false);t.frozen(2100);
        v.showWindow(true);t.frozen(1000);v.focus(true);
        check(count("transit paused")==2&&count("transit resumed")==2,"duplicate lifecycle event");
        for(String event:new String[]{"paused","resumed"}){
            check(count("transit "+event+" id=27329001 elapsed=357 cell=173")==1,"first suspension position");
            check(count("transit "+event+" id=27329001 elapsed=482 cell=174")==1,"second suspension position");
        }
        v.advance(477);check(count(ARRIVED)==0,"arrived early");
        v.advance(1);t.atCell(175);v.advance(10000);
        check(count(ARRIVED)==1,"arrival duplicated or missing");
    }
    private static void queuedTalk(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        t.tapFloor(172);t.tapResident();t.tapFloor(175); // Occupied logical endpoint cannot replace TALK.
        check(t.events.equals(List.of("No clear path")),"reserved endpoint accepted");
        t.events.clear();
        check(v.busy()&&count("transit queued")==2,"pending input did not make player busy");
        v.focus(false);t.frozen(2400);v.focus(true);
        v.advance(639);
        check(v.cell()==PLAYER&&t.events.isEmpty()&&count("transit dispatch")==0,"talk ran before landing");
        v.advance(1);
        String queued="transit queued id=27329001 elapsed=320 cell=173 action=-5 target=27329001";
        String sent="transit dispatch id=27329001 elapsed=960 cell=175 action=-5 target=27329001";
        check(Log.movement.indexOf(queued)>=0&&Log.movement.indexOf(queued)<Log.movement.indexOf(ARRIVED)
              &&Log.movement.indexOf(ARRIVED)<Log.movement.indexOf(sent),"talk queue/arrival/dispatch order");
        v.advance(1600);
        check(count("transit dispatch")==1&&t.events.equals(List.of("arrived -1 174","talk "+MEMBER)),
              "wrong conversation or duplicate delivery "+t.events);
    }
    private static void interFrameTap(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        v.advance(159);
        Canvas frame=t.draw(); // 479 ms, last painted center still falls in cell 173.
        MotionEvent tap=new MotionEvent(frame.actorX[0],frame.actorY[0]);
        v.advance(2);v.onTouchEvent(tap); // 481 ms before the next draw.
        check(count("transit queued id=27329001 elapsed=481 cell=173 action=-5 target=27329001")==1,
              "painted resident treated as a floor tap");
        v.advance(3000);
        check(t.events.equals(List.of("arrived -1 174","talk "+MEMBER)),"inter-frame TALK was lost");

        t=doorway();v=t.view;
        v.advance(479);
        frame=t.draw(); // 799 ms, the resident is still painted in cell 174.
        tap=new MotionEvent(frame.actorX[0],frame.actorY[0]);
        v.advance(161);
        check(count(ARRIVED)==1,"resident did not land at 960 ms");
        v.onTouchEvent(tap);v.advance(3000);
        check(t.events.equals(List.of("arrived -1 174","talk "+MEMBER)),
              "post-arrival tap lost the painted resident: "+t.events);

        t=doorway();v=t.view;
        frame=t.draw();tap=new MotionEvent(frame.actorX[0],frame.actorY[0]);
        v.setPeople(SEED,new int[]{MEMBER+1},new int[]{InteriorPlan.SOFA},new int[]{HomeRoutine.CLEAN});
        v.setPeople(SEED,new int[]{MEMBER+1},new int[]{InteriorPlan.HOBBY},new int[]{HomeRoutine.HOBBY});
        v.advance(550+200);v.onTouchEvent(tap);v.advance(3000);
        check(t.events.equals(List.of("arrived -1 173")),"old painted location captured replacement resident");

        t=new IndoorContinuityViewTest(true);v=t.view;
        frame=t.draw();tap=new MotionEvent(frame.actorX[0],frame.actorY[0]);
        v.advance(550+200);v.onTouchEvent(tap);v.advance(3000);
        check(t.events.size()==2&&t.events.get(1).equals("talk "+MEMBER),"origin hit lost before first moving frame");
    }
    private static void action(int action,int dest){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        t.tapResident();
        switch(action){
            case InteriorView.WALK:t.tapFloor(dest);break;
            case InteriorView.EXIT:v.exit();break;
            case InteriorView.UP:v.climb(1);break;
            case InteriorView.DOWN:v.climb(-1);break;
            default:v.use(action);
        }
        v.use(-1);v.climb(0);
        check(v.busy()&&count("transit queued")==2,"input not accepted");
        v.advance(639);
        check(v.cell()==PLAYER&&t.events.isEmpty(),"player started before landing");
        v.advance(3000);
        check(count(ARRIVED)==1&&count("transit dispatch")==1&&!v.busy(),"queued action did not finish");
        check(t.events.equals(List.of("arrived "+action+" "+dest)),"newest action was not delivered "+t.events);
    }
    private static void cancellation(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        t.tapResident();v.cancel();
        check(!v.busy(),"cancel kept pending input");
        v.advance(640);t.atCell(175);
        check(count(ARRIVED)==1&&count("transit dispatch")==0&&t.events.isEmpty(),"cancelled input fired");
    }
    private static void backgroundAndPreference(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        t.tapResident();v.setActive(false);v.cancel();v.setActive(false);
        v.focus(false);v.show(false);t.frozen(8000);
        v.setMotionEnabled(false);v.show(true);v.focus(true);v.exit();t.frozen(8000);
        check(!v.busy(),"background kept input");
        v.setActive(true);v.advance(639);check(count(ARRIVED)==0,"background counted as active time");
        v.advance(1);t.atCell(175);
        v.advance(16000);t.atCell(175);
        check(count(ARRIVED)==1&&t.events.isEmpty()&&count("transit dispatch")==0&&v.callbackCount()==0,
              "disabled preference started a step or background input fired");
        v.setMotionEnabled(true);v.advance(10000);
        check(count("resident goal id="+MEMBER)>0,"preference did not allow new steps");
    }
    private static void replacement(int kind){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        t.tapResident();v.setMotionEnabled(false);
        switch(kind){
            case 0:v.open(building.floor(1),-1,building.landing);break;
            case 1:v.setDecorating(true);break;
            case 2:v.detach();break;
            case 3:v.setPeople(SEED,new int[]{MEMBER+1},new int[]{InteriorPlan.SOFA});break;
            case 4:v.setPeople(SEED,new int[0],new int[0]);break;
            case 5:v.close();break;
            case 6:v.setPeople(SEED+1,new int[]{MEMBER},new int[]{InteriorPlan.SOFA});break;
            default:throw new AssertionError();
        }
        check(!v.busy()&&v.callbackCount()==0,"replaced room kept input or callback");
        v.advance(10000);
        check(count(ARRIVED)==0&&count("transit dispatch")==0&&t.events.isEmpty(),"obsolete arrival fired");
    }
    private static void changedGoals(){
        IndoorContinuityViewTest t=doorway();InteriorView v=t.view;
        v.focus(false);
        t.people(InteriorPlan.SOFA,HomeRoutine.CLEAN);t.frozen(1000);
        v.focus(true);v.advance(640);t.atCell(175);
        check(count(ARRIVED)==1,"new goal discarded validated movement");
        v.advance(20000);
        check(count("resident goal id="+MEMBER)>0&&Log.movement.get(Log.movement.size()-1).endsWith("service="+InteriorPlan.SOFA),
              "resident failed to reach updated goal");
    }
    private static void ordinaryStep(){
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(false);InteriorView v=t.view;
        v.advance(550+200); // First ordinary edge, within the destination tile.
        Canvas before=t.draw();
        t.tapResident();v.setMotionEnabled(false);v.focus(false);t.frozen(1200);v.focus(true);
        v.advance(119);
        check(t.events.isEmpty()&&v.cell()==PLAYER,"ordinary step action dispatched prematurely");
        Canvas after=t.draw();
        check(before.actorX[0]!=after.actorX[0]||before.actorY[0]!=after.actorY[0],"ordinary step failed to resume");
        v.advance(3000);
        check(t.events.size()==2&&t.events.get(1).equals("talk "+MEMBER)&&Log.movement.isEmpty(),"ordinary step talk or release debug gate failed "+t.events);
    }
    private static void releaseLogs(){
        doorway();
        long atDoor=SystemClock.now;
        IndoorContinuityViewTest t=new IndoorContinuityViewTest(false);
        t.view.advance(atDoor-SystemClock.now);t.atCell(173);t.tapResident();
        t.view.focus(false);t.frozen(1300);t.view.focus(true);t.view.advance(3000);
        check(t.events.equals(List.of("arrived -1 174","talk "+MEMBER))&&Log.movement.isEmpty(),"release emitted movement logs");
    }
    public static void main(String[] args){
        int[] raw=Arrays.stream(args).mapToInt(Integer::parseInt).toArray();
        building=BuildingPlan.create(raw,SEED^HOME,2,false);
        check(building.floor(0).entry==173&&building.landing==171,"generated doorway fixture changed");
        pausedRosterAddition();compactWhilePaused();departingTarget();refreshDuringPlayerRoute();landingAdmission();stablePaintedRoster();rolesAfterPermutation();priorityEvictsTalkTarget();replacementCannotInheritPixels();lifecycle();queuedTalk();interFrameTap();cancellation();backgroundAndPreference();
        action(InteriorView.WALK,172);action(InteriorView.EXIT,173);
        action(InteriorView.UP,171);action(InteriorView.DOWN,171);action(InteriorPlan.BED,PLAYER);
        for(int i=0;i<7;i++)replacement(i);
        changedGoals();ordinaryStep();releaseLogs();
        System.out.println("Indoor continuity PASS: identity-bound hits, stable roster, exact pause/resume, landing admission and deferred actions on generated rooms");
    }
}
