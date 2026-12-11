package com.bore2.game;

import android.content.Context;
import android.graphics.Canvas;
import android.os.SystemClock;
import android.util.Log;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/** Production-view lifecycle regression; no replacement movement implementation. */
public final class PlayerContinuityViewTest implements InteriorView.Listener {
    private static final int SEED=1234,HOME=27263466,MEMBER=27329001,PLAYER=170;
    private static final long STEP_MS=145,FRAME_MS=16;
    private static BuildingPlan building;
    private static int checks;
    private record Arrival(int action,int cell){}
    private final List<Arrival> arrivals=new ArrayList<>();
    private final List<String> messages=new ArrayList<>();
    private final InteriorView view;
    private int visits;
    @Override public void visitDog(){visits++;}

    private PlayerContinuityViewTest(int cell){
        SystemClock.now=1000;Log.movement.clear();
        view=new InteriorView(new Context(),this);
        view.open(building.floor(0),cell,building.landing);
        view.setActive(true);
    }
    public void arrived(int action,int cell){arrivals.add(new Arrival(action,cell));}
    public void message(String message){messages.add(message);}
    public void moveFurniture(int slot,int cell){throw new AssertionError("unexpected furniture move");}
    public void talkResident(int id){throw new AssertionError("unexpected resident conversation");}
    private static void check(boolean ok,String message){checks++;if(!ok)throw new AssertionError(message);}
    private Canvas draw(){Canvas canvas=new Canvas();view.onDraw(canvas);return RecordedActors.rosterOrder(view,canvas);}
    private static float playerX(Canvas frame){return frame.actorX[frame.actors-1];}
    private static float playerY(Canvas frame){return frame.actorY[frame.actors-1];}
    private static void samePosition(Canvas before,Canvas after,String label){
        check(before.actors==after.actors&&playerX(before)==playerX(after)&&playerY(before)==playerY(after),
              label+": player painted center changed");
    }
    private void silent(long interval,String label){
        Canvas before=draw();int cell=view.cell(),calls=view.calls,queued=view.callbackCount();
        List<Arrival> oldArrivals=List.copyOf(arrivals);List<String> oldMessages=List.copyOf(messages);
        view.advance(interval);Canvas after=draw();
        check(cell==view.cell()&&oldArrivals.equals(arrivals)&&oldMessages.equals(messages),
              label+": unavailable player progressed from "+cell+" to "+view.cell()+
              ", callbacks="+(view.calls-calls)+", arrivals="+arrivals+", messages="+messages);
        check(queued==0&&view.callbackCount()==0&&calls==view.calls,label+": unavailable callback was scheduled or executed");
        samePosition(before,after,label);
    }
    private int[] route(){return building.floor(0).routeToObject(view.cell(),InteriorPlan.HOBBY);}
    private int target(){int[] route=route();return route.length==0?view.cell():route[route.length-1];}
    private void finishAfter(long remaining,int target,String label){
        check(remaining>0,label+": missing remaining active time");
        view.advance(remaining-1);
        check(view.busy()&&arrivals.isEmpty(),label+": action arrived before remaining active duration");
        view.advance(FRAME_MS+1);
        check(!view.busy()&&view.cell()==target&&arrivals.equals(List.of(new Arrival(InteriorPlan.HOBBY,target))),
              label+": expected exactly one furnishing arrival, got "+arrivals);
        check(messages.isEmpty(),label+": route unexpectedly blocked "+messages);
        view.advance(10000);
        check(arrivals.size()==1&&view.callbackCount()==0,label+": duplicate arrival or idle callback");
    }
    private void availability(int kind,boolean value){
        switch(kind){case 0:view.focus(value);break;case 1:view.show(value);break;case 2:view.showWindow(value);break;
            default:throw new AssertionError("unknown availability signal");}
    }
    private static void interruptedRoute(int kind){
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(PLAYER);
        int[] route=t.route();int target=t.target();
        check(route.length==6,"generated hobby route changed");
        t.view.use(InteriorPlan.HOBBY);t.view.advance(37);Canvas paused=t.draw();
        check(t.view.cell()==PLAYER&&t.view.busy(),"route must be inside its first segment");
        t.availability(kind,false);t.availability(kind,false);
        t.silent(5300,"signal "+kind);
        t.availability(kind,true);t.availability(kind,true);
        samePosition(paused,t.draw(),"signal "+kind+" resume");
        check(t.view.callbackCount()==1,"signal "+kind+": duplicate resume callback");
        t.finishAfter(route.length*STEP_MS-37,target,"signal "+kind);
    }
    private static void combinedSignals(){
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(PLAYER);
        int[] route=t.route();int target=t.target();
        t.view.use(InteriorPlan.HOBBY);t.view.advance(37);Canvas paused=t.draw();
        t.view.focus(false);t.view.show(false);t.view.showWindow(false);
        t.silent(700,"all unavailable");
        t.view.focus(true);t.view.focus(true);t.silent(600,"hidden view and window");
        t.view.show(true);t.view.show(true);t.silent(800,"hidden window");
        t.view.showWindow(true);t.view.showWindow(true);
        samePosition(paused,t.draw(),"combined resume");
        check(t.view.callbackCount()==1,"combined resume duplicated callback");
        t.view.advance(211);Canvas second=t.draw();
        check(t.view.cell()==route[0],"committed first step missing before second pause");
        t.view.focus(false);t.silent(9000,"second segment pause");
        t.view.focus(true);samePosition(second,t.draw(),"second segment resume");
        t.finishAfter(route.length*STEP_MS-37-211,target,"two suspensions");
    }
    private static void dialogRequest(){
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(PLAYER);
        int[] route=t.route();int target=t.target();Canvas before=t.draw();
        t.view.focus(false);t.view.use(InteriorPlan.HOBBY);
        check(t.view.busy(),"dialog callback lost requested player route");
        t.silent(3000,"requested before dialog dismiss");
        t.view.focus(true);samePosition(before,t.draw(),"dialog callback starts at original position");
        check(t.view.callbackCount()==1,"dialog callback starts exactly one animation");
        t.finishAfter(route.length*STEP_MS,target,"dialog callback route");
    }
    private static void zeroLengthRequest(){
        PlayerContinuityViewTest finder=new PlayerContinuityViewTest(PLAYER);int target=finder.target();
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(target);
        check(t.route().length==0,"zero-length station fixture changed");
        t.view.focus(false);t.view.use(InteriorPlan.HOBBY);
        check(t.view.busy()&&t.arrivals.isEmpty(),"unavailable zero-length action dispatched or was lost");
        t.silent(4000,"zero-length action");
        t.view.focus(true);t.view.focus(true);t.view.advance(FRAME_MS);
        check(!t.view.busy()&&t.arrivals.equals(List.of(new Arrival(InteriorPlan.HOBBY,target))),
              "zero-length request did not deliver once on resume "+t.arrivals);
        t.view.advance(4000);check(t.arrivals.size()==1&&t.view.callbackCount()==0,"duplicate zero-length action");
        t=new PlayerContinuityViewTest(target);t.view.use(InteriorPlan.HOBBY);
        check(!t.view.busy()&&t.arrivals.equals(List.of(new Arrival(InteriorPlan.HOBBY,target))),
              "visible zero-length action lost immediate behavior");
    }
    private static void cancelledRoute(int kind,boolean zeroLength){
        PlayerContinuityViewTest finder=new PlayerContinuityViewTest(PLAYER);
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(zeroLength?finder.target():PLAYER);
        if(zeroLength)t.view.focus(false);
        t.view.use(InteriorPlan.HOBBY);
        if(!zeroLength){t.view.advance(37);t.view.focus(false);}
        switch(kind){
            case 0:t.view.cancel();break;
            case 1:t.view.setActive(false);break;
            case 2:t.view.open(building.floor(1),-1,building.landing);break;
            case 3:t.view.close();break;
            case 4:t.view.detach();break;
            default:throw new AssertionError("unknown cancellation");
        }
        check(!t.view.busy()&&t.view.callbackCount()==0,"cancel "+kind+" retained route or callback");
        t.view.focus(true);t.view.show(true);t.view.showWindow(true);t.view.setActive(true);t.view.advance(10000);
        check(t.arrivals.isEmpty()&&t.messages.isEmpty()&&!t.view.busy()&&t.view.callbackCount()==0,
              "cancel "+kind+" resurrected action "+t.arrivals);
    }
    private static void staleFrame(){
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(PLAYER);
        t.view.use(InteriorPlan.HOBBY);t.view.advance(37);t.view.focus(false);
        // Simulate a frame already dequeued by the UI runtime before it processed focus loss.
        try{
            var step=InteriorView.class.getDeclaredMethod("step");step.setAccessible(true);
            SystemClock.now+=5000;step.invoke(t.view);
        }catch(ReflectiveOperationException error){throw new AssertionError(error);}
        check(t.view.busy()&&t.view.cell()==PLAYER&&t.arrivals.isEmpty()&&t.view.callbackCount()==0,
              "stale animation callback advanced hidden route");
    }
    private static void residentHandoff(){
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(PLAYER);
        t.view.setPeople(SEED,new int[]{MEMBER},new int[]{InteriorPlan.SOFA},new int[]{HomeRoutine.CLEAN});
        t.view.setMotionEnabled(true);
        t.view.setPeople(SEED,new int[]{MEMBER},new int[]{InteriorPlan.HOBBY},new int[]{HomeRoutine.HOBBY});
        String start="transit start id="+MEMBER+" from=191 to=175 hops=3";
        for(int i=0;i<250&&Log.movement.stream().noneMatch(s->s.startsWith(start));i++){
            check(t.view.callbackCount()>0,"resident crossing not scheduled");t.view.nextCallback();
        }
        check(Log.movement.stream().anyMatch(s->s.startsWith(start)),"generated resident crossing changed");
        t.view.advance(320);t.view.use(InteriorPlan.HOBBY);t.view.focus(false);
        check(t.view.busy(),"resident handoff lost queued furnishing action");
        t.silent(2500,"resident awaiting player handoff");
        t.view.setMotionEnabled(false);t.view.focus(true);t.view.advance(640+37);
        check(t.view.busy()&&t.arrivals.isEmpty(),"resident handoff delivered before player walked");
        Canvas frame=t.draw();t.view.focus(false);t.silent(3000,"player after resident handoff");
        t.view.focus(true);samePosition(frame,t.draw(),"player handoff resume");
        t.view.advance(10000);
        check(t.arrivals.size()==1&&t.arrivals.get(0).action()==InteriorPlan.HOBBY&&t.messages.isEmpty(),
              "resident handoff did not complete exactly one player action "+t.arrivals);
        check(!t.view.busy()&&t.view.callbackCount()==0,"resident handoff left idle work");
    }
    private static void dogAtHome(){
        PlayerContinuityViewTest t=new PlayerContinuityViewTest(PLAYER);
        InteriorPlan room=building.floor(0);
        t.view.companion(FamilyDog.adoptable(1));
        Canvas start=t.draw();
        int dest=t.target();int[] trail=t.route();
        t.view.use(InteriorPlan.HOBBY);t.view.advance(350);
        Canvas mid=t.draw();t.view.focus(false);t.silent(1300,"dog at home");
        t.view.focus(true);samePosition(mid,t.draw(),"dog walk resumed");
        t.view.advance(2500);
        Canvas end=t.draw();
        check(t.view.cell()==dest&&t.arrivals.size()==1&&t.visits==0,"dog interfered with desk route");
        int last=trail[trail.length-2];
        check(room.canStep(dest,last),"dog landed across wall");
        float x=playerX(start)+(last%18-PLAYER%18)*end.tile;
        float y=playerY(start)+(last/18-PLAYER/18)*end.tile;
        t.view.onTouchEvent(new android.view.MotionEvent(x,y));
        check(t.visits==1&&!t.view.busy(),"tap on trailing dog did not open care");
        t.view.setDecorating(true);t.draw();
        t.view.onTouchEvent(new android.view.MotionEvent(x,y));
        check(t.visits==1,"dog intercepted decorating");
        t.view.setDecorating(false);
        t.view.companion(null);t.draw();
        t.view.onTouchEvent(new android.view.MotionEvent(x,y));
        check(t.visits==1&&t.view.busy(),"old dog hit area blocked normal walking");
        t.view.advance(1000);
        check(t.view.cell()==last,"walkable tile changed after dog left");
    }
    public static void main(String[] args){
        int[] raw=Arrays.stream(args).mapToInt(Integer::parseInt).toArray();
        building=BuildingPlan.create(raw,SEED^HOME,2,false);
        check(building!=null&&building.floor(0).entry==173&&building.landing==171,"generated home fixture changed");
        for(int kind=0;kind<3;kind++)interruptedRoute(kind);
        combinedSignals();dialogRequest();zeroLengthRequest();
        for(int kind=0;kind<5;kind++){cancelledRoute(kind,false);cancelledRoute(kind,true);}
        staleFrame();residentHandoff();dogAtHome();
        System.out.println("Player continuity PASS: "+checks+" checks; frozen position/cell/callbacks/actions, frame-bounded resume, dialog requests, cancellation and resident handoff");
    }
}
