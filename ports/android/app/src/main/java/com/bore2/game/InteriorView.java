package com.bore2.game;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;
import java.util.Arrays;

/** Interactive cutaway home. Only walkable routes can trigger furniture actions. */
final class InteriorView extends View {
    interface Listener {void arrived(int action,int cell);void message(String message);void moveFurniture(int slot,int cell);void talkResident(int key);default void visitDog(){}default void peerMeeting(int first,int second){}}
    static final int WALK=-1,EXIT=-2,UP=-3,DOWN=-4,TALK=-5;
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path surface=new Path();
    private final Listener listener;
    private InteriorPlan plan;
    private IndoorCrowd crowd;
    private AvatarStyle[] peopleStyles=new AvatarStyle[0];
    private int targetPerson=-1;
    private int crowdSeed,priorityResident=-1,preferredSeat;
    private int socialFirst=-1,socialSecond=-1;
    private boolean retryAdmission;
    private int[] crowdKeys,crowdRoles=new int[0],crowdIntentions=new int[0];
    private int[][] crowdStations,crowdGoals;
    private int[] crowdSlots=new int[0],crowdTasks=new int[0];
    private final float[] poseBuffer=new float[IndoorPose.SIZE];
    private static final int DOG_DRAW=InteriorPlan.COUNT+IndoorCrowd.MAX,PLAYER_DRAW=DOG_DRAW+1;
    private final IndoorDepth depth=new IndoorDepth(PLAYER_DRAW+1);
    private final int[] paintedModes=new int[IndoorCrowd.MAX],paintedFaces=new int[IndoorCrowd.MAX];
    private final float[] paintedWaves=new float[IndoorCrowd.MAX];
    private long playerPoseUntil,npcPoseUntil,peerPoseUntil;
    private int playerPose=IndoorPose.IDLE,playerFacing;
    private static final long ACTIVITY_MS=1200;
    private final Runnable poseTick=this::tickPose;
    private boolean poseVisible(){return available()&&!busy()&&!decorating&&plan!=null;}
    private void tickPose(){
        invalidate();long now=SystemClock.uptimeMillis();
        if(poseVisible()&&(playerPoseUntil>now||(motionEnabled&&(npcPoseUntil>now||peerPoseUntil>now))))postDelayed(poseTick,80);
    }
    private void wakePose(){removeCallbacks(poseTick);if(poseVisible())tickPose();}
    private void stopPose(){removeCallbacks(poseTick);playerPoseUntil=npcPoseUntil=peerPoseUntil=0;playerPose=IndoorPose.IDLE;invalidate();}
    private int facingStation(int cell,int slot){
        if(plan==null||slot<0||slot>=plan.actionCount())return 1;
        int target=plan.objects[slot],dx=target%18-cell%18;return dx==0?1:Integer.signum(dx);
    }
    private int stationPose(int slot){
        if(slot<0||plan==null)return IndoorPose.IDLE;
        int action=plan.actionAt(slot);
        if(action==VenueRules.ACTIVITY){if(plan.lot==8)return IndoorPose.EXERCISE;if(plan.lot==27)return IndoorPose.READ;}
        return IndoorPose.forAction(action);
    }
    private int residentPose(int index){
        int task=crowdTasks[index];
        return !plan.commercial&&task>HomeRoutine.IDLE&&task<=HomeRoutine.SLEEP?
            HomeRoutineView.pose(task):stationPose(crowdSlots[index]);
    }
    void playActivity(int mode,int service){
        if(plan==null||busy()||decorating)return;
        int slot=plan.slotFor(service);playerFacing=facingStation(at,slot);
        playerPose=mode;playerPoseUntil=SystemClock.uptimeMillis()+ACTIVITY_MS;wakePose();
    }
    private void notePeerArrival(){
        if(!motionEnabled||!poseVisible()||crowd==null||socialFirst<0||socialSecond<0)return;
        int first=crowd.index(socialFirst);
        if(first<0||peerAtStation(first)<0){peerPoseUntil=0;return;}
        if(plan.actionAt(crowdSlots[first])==VenueRules.MEET){
            peerPoseUntil=IndoorPose.pairUntil(SystemClock.uptimeMillis(),peerPoseUntil);
            wakePose();
        }
        listener.peerMeeting(socialFirst,socialSecond);
    }
    private void animateArrivals(){
        if(!motionEnabled||crowd==null||crowdGoals==null)return;
        notePeerArrival();
        for(int i=0;i<crowd.size();i++)if(IndoorPose.atGoal(crowd.cell(i),crowdGoals[i])){
            npcPoseUntil=SystemClock.uptimeMillis()+ACTIVITY_MS;wakePose();return;
        }
    }
    // The Activity supplies foreground availability after onResume.
    private boolean active=false;
    private boolean motionEnabled;
    private static final class PendingAction {
        final int action,target;
        PendingAction(int action,int target){this.action=action;this.target=target;}
    }
    private PendingAction pending;
    private int motionCounter;
    private IndoorCrowd.Step moving;
    private final int[] paintedResidentIds=new int[IndoorCrowd.MAX],paintedResidentCells=new int[IndoorCrowd.MAX];
    private int paintedResidentCount;
    private long motionStart,pausedElapsed=-1;
    private final boolean debugMovement;
    private static final long NPC_STEP_MS=320;
    private final Runnable motionTick=this::moveResident;
    private boolean available(){return active&&isShown()&&getWindowVisibility()==VISIBLE&&hasWindowFocus();}
    private boolean canAnimate(){
        return (motionEnabled||moving!=null)&&!decorating&&plan!=null&&crowd!=null&&crowd.size()>0&&path==null&&available();
    }
    private void clearMotion(){
        removeCallbacks(motionTick);moving=null;retryAdmission=false;paintedResidentCount=0;pausedElapsed=-1;pending=null;
        npcPoseUntil=peerPoseUntil=0;wakePose();invalidate();
    }
    private long duration(){return NPC_STEP_MS*moving.hops();}
    private long elapsed(){return pausedElapsed>=0?pausedElapsed:Math.min(duration(),SystemClock.uptimeMillis()-motionStart);}
    private float motionProgress(){return elapsed()/(float)duration();}
    private void logTransit(String event,int id,long ms,int cell,PendingAction input){
        String detail=input==null?"":" action="+input.action+" target="+input.target;
        android.util.Log.d("Bore2AI","transit "+event+" id="+id+" elapsed="+ms+" cell="+cell+detail);
    }
    private void updateMotion(){
        if(!canAnimate()){
            removeCallbacks(motionTick);
            if(moving!=null&&pausedElapsed<0){
                pausedElapsed=elapsed();
                if(debugMovement&&moving.hops()>1)logTransit("paused",crowd.id(moving.index),pausedElapsed,moving.visibleCell(motionProgress()),null);
                invalidate();
            }
        }else if(moving==null){
            removeCallbacks(motionTick);postDelayed(motionTick,550);
        }else if(pausedElapsed>=0){
            if(debugMovement&&moving.hops()>1)logTransit("resumed",crowd.id(moving.index),pausedElapsed,moving.visibleCell(motionProgress()),null);
            motionStart=SystemClock.uptimeMillis()-pausedElapsed;pausedElapsed=-1;
            invalidate();postDelayed(motionTick,Math.min(80,duration()-elapsed()));
        }
    }
    void setActive(boolean enabled){
        if(active==enabled)return;
        active=enabled;
        if(!active)clearPlayerAction();else {wakePose();notePeerArrival();}
        updateMotion();
    }
    void setMotionEnabled(boolean enabled){
        if(motionEnabled!=enabled){motionEnabled=enabled;if(!enabled){npcPoseUntil=peerPoseUntil=0;wakePose();}updateMotion();if(enabled)animateArrivals();}
    }
    private void moveResident(){
        if(!canAnimate()){updateMotion();return;}
        if(moving!=null){
            long remaining=duration()-elapsed();
            if(remaining>0){invalidate();postDelayed(motionTick,Math.min(80,remaining));return;}
            int arrived=moving.index,arrivedId=crowd.id(arrived);
            IndoorCrowd.Step landed=moving;
            if(debugMovement&&landed.hops()>1)android.util.Log.d("Bore2AI","transit arrived id="+arrivedId+" to="+landed.to);
            moving=null;invalidate();
            if(IndoorPose.atGoal(crowd.cell(arrived),crowdGoals[arrived])){
                if(debugMovement)android.util.Log.d("Bore2AI","resident goal id="+arrivedId+" cell="+crowd.cell(arrived)+" service="+plan.actionAt(crowdSlots[arrived]));
                animateArrivals();
            }
            if(retryAdmission){
                reconcilePeople();refreshResidents();
            }
            if(pending!=null){
                PendingAction input=pending;pending=null;
                if(debugMovement&&landed.hops()>1)logTransit("dispatch",arrivedId,NPC_STEP_MS*landed.hops(),landed.to,input);
                dispatch(input.action,input.target);
            }
            updateMotion();return;
        }
        moving=crowd.advanceTowardWithTransit(at,plan.entry,landing,crowdStations,crowdGoals,motionCounter++);
        if(moving!=null){
            if(debugMovement&&moving.hops()>1){
                StringBuilder path=new StringBuilder().append(moving.from);
                for(int k=1;k<=moving.hops();k++)path.append(',').append(moving.cellAt(k));
                android.util.Log.d("Bore2AI","transit start id="+crowd.id(moving.index)+" from="+moving.from+" to="+moving.to+" hops="+moving.hops()+" path="+path);
            }
            motionStart=SystemClock.uptimeMillis();invalidate();postDelayed(motionTick,80);}
        // Everyone arrived or is blocked. Wake only for new goals, player
        // movement, window focus or a new population snapshot.
    }
    @Override public void onWindowFocusChanged(boolean focused){
        super.onWindowFocusChanged(focused);availabilityChanged();
    }
    @Override protected void onVisibilityChanged(View changed,int visibility){
        super.onVisibilityChanged(changed,visibility);
        availabilityChanged();
    }
    @Override protected void onWindowVisibilityChanged(int visibility){
        super.onWindowVisibilityChanged(visibility);availabilityChanged();
    }
    private void availabilityChanged(){
        if(motionTick==null||tick==null)return; // View may notify during construction.
        if(available()){wakePose();notePeerArrival();}else stopPose();
        updatePlayerMotion();updateMotion();
    }
    private int[] stationGoals(int slot){
        int[] out=new int[4];for(int d=0;d<4;d++){int cell=InteriorPlan.neighbor(plan.objects[slot],d);out[d]=plan.canUse(cell,slot)?cell:-1;}return out;
    }
    void setPeople(int seed,int[] ids,int[] roles){
        setPeople(seed,ids,roles,null);
    }
    void setPeople(int seed,int[] ids,int[] roles,int[] intentions){
        setPeople(seed,ids,roles,intentions,-1);
    }
    void setPeople(int seed,int[] ids,int[] roles,int[] intentions,int priorityId){
        setPeople(seed,ids,roles,intentions,priorityId,-1,-1);
    }
    void setPeople(int seed,int[] ids,int[] roles,int[] intentions,int priorityId,int first,int second){
        if(!canRefreshPeople())return;
        if(decorating||ids==null||ids.length==0||roles==null||roles.length!=ids.length){
            socialFirst=socialSecond=-1;
            if(crowd!=null||crowdKeys==null||crowdSeed!=seed){
                clearMotion();crowd=null;crowdSeed=seed;crowdKeys=crowdRoles=crowdIntentions=new int[0];
                crowdStations=crowdGoals=null;peopleStyles=new AvatarStyle[0];logRoster();
            }
            return;
        }
        if(intentions==null||intentions.length!=ids.length)intentions=new int[ids.length];
        int serviceA=-1,serviceB=-1;
        if(plan.commercial&&priorityId<0&&first>=0&&second>=0&&first!=second){
            for(int k=0;k<ids.length;k++)if(LocalResidents.peerService(roles[k])){
                if(ids[k]==first)serviceA=roles[k];if(ids[k]==second)serviceB=roles[k];
            }
        }
        if(serviceA<0||serviceA!=serviceB||plan.slotFor(serviceA)<0)first=second=-1;
        boolean pairChanged=first!=socialFirst||second!=socialSecond;
        if(pairChanged)peerPoseUntil=0;
        socialFirst=first;socialSecond=second;
        boolean newRoom=crowd==null||crowdSeed!=seed;
        boolean newRoster=newRoom||priorityId!=priorityResident||!Arrays.equals(ids,crowdKeys);
        if(!newRoster&&!pairChanged&&Arrays.equals(roles,crowdRoles)&&Arrays.equals(intentions,crowdIntentions))return;
        crowdSeed=seed;crowdKeys=ids.clone();crowdRoles=roles.clone();crowdIntentions=intentions.clone();
        priorityResident=priorityId;
        int service=plan.commercial?VenueRules.MEET:InteriorPlan.SOFA;
        if(!plan.commercial&&intentions[0]!=HomeRoutine.IDLE)service=roles[0];
        int slot=plan.slotFor(service);
        preferredSeat=slot>=0?plan.objects[slot]:plan.entry;
        if(newRoom){
            clearMotion();
            boolean[] floor=new boolean[InteriorPlan.N];for(int i=0;i<floor.length;i++)floor[i]=plan.walkable(i);
            crowdStations=new int[plan.actionCount()][];
            for(int k=0;k<crowdStations.length;k++)crowdStations[k]=stationGoals(k);
            crowd=IndoorCrowd.create(floor,plan.walls,crowdStations,plan.entry,landing,at,ids,preferredSeat);
        }else if(newRoster)reconcilePeople();
        if(newRoster)refreshResidents();else refreshGoals();
        updateMotion();animateArrivals();
    }
    private void reconcilePeople(){
        IndoorCrowd.Step previous=moving;
        moving=crowd.reconcile(at,plan.entry,landing,crowdStations,crowdKeys,preferredSeat,priorityResident,moving);
        if(previous!=null&&moving==null){
            removeCallbacks(motionTick);pausedElapsed=-1;pending=null;
        }
        if(pending!=null&&pending.action==TALK&&crowd.index(pending.target)<0)pending=null;
        int kept=0;
        for(int i=0;i<paintedResidentCount;i++)if(crowd.index(paintedResidentIds[i])>=0){
            paintedResidentIds[kept]=paintedResidentIds[i];paintedResidentCells[kept++]=paintedResidentCells[i];
        }
        paintedResidentCount=kept;
        retryAdmission=false;
        if(moving!=null)for(int id:crowdKeys){
            if(id>=0&&crowd.index(id)<0&&(crowd.size()<IndoorCrowd.MAX||id==priorityResident)){
                retryAdmission=true;break;
            }
        }
    }
    private void refreshResidents(){
        peopleStyles=new AvatarStyle[crowd.size()];
        for(int i=0;i<peopleStyles.length;i++)peopleStyles[i]=AvatarStyle.resident(crowdSeed,crowd.id(i));
        refreshGoals();logRoster();invalidate();
    }
    private void logRoster(){
        if(!debugMovement)return;
        StringBuilder row=new StringBuilder("resident roster people=");
        if(crowd!=null)for(int i=0;i<crowd.size();i++){
            if(i>0)row.append(',');
            row.append(crowd.id(i)).append(':').append(crowd.cell(i));
        }
        android.util.Log.d("Bore2AI",row.toString());
    }
    private void refreshGoals(){
        if(crowd==null)return;
        crowdGoals=new int[crowd.size()][];crowdSlots=new int[crowd.size()];crowdTasks=new int[crowd.size()];
        for(int i=0;i<crowd.size();i++){
            int slot=-1;
            for(int k=0;k<crowdKeys.length;k++)if(crowdKeys[k]==crowd.id(i)){slot=plan.slotFor(crowdRoles[k]);crowdTasks[i]=crowdIntentions[k];break;}
            if(slot<0)slot=plan.slotFor(plan.commercial?VenueRules.MEET:InteriorPlan.SOFA);
            if(slot<0)slot=plan.slotFor(plan.commercial?VenueRules.WAIT:InteriorPlan.HOBBY);
            crowdSlots[i]=slot;crowdGoals[i]=slot>=0?crowdStations[slot]:new int[0];
        }
        int first=crowd.index(socialFirst),second=crowd.index(socialSecond);
        if(first>=0&&second>=0&&crowdSlots[first]>=0&&crowdSlots[first]==crowdSlots[second]){
            int service=plan.actionAt(crowdSlots[first]);
            int[] seats=LocalResidents.pairSeats(plan,service,landing);
            if(seats!=null){
                crowdGoals[first]=new int[]{seats[0]};crowdGoals[second]=new int[]{seats[1]};
            }
        }
    }
    // The logical crowd reserves a destination before its visual walking
    // animation completes. Wait for BOTH actors to finish before chatting.
    private int peerAtStation(int index){
        int id=crowd.id(index);
        int partner=id==socialFirst?socialSecond:id==socialSecond?socialFirst:-1;
        if(partner<0||crowdGoals==null)return -1;
        int other=crowd.index(partner);
        if(other<0||moving!=null&&(moving.index==index||moving.index==other))return -1;
        return IndoorPose.peerSettled(crowd.cell(index),crowd.cell(other),crowdSlots[index],
                crowdSlots[other],crowdGoals[index],crowdGoals[other])?other:-1;
    }
    boolean nearResident(int id){return !decorating&&!busy()&&crowd!=null&&crowd.adjacent(at,id);}
    private int[] route(int cell){return crowd==null?plan.route(at,cell):crowd.route(at,cell);}
    private boolean decorating;
    private int selected=-1,theme,upgrades,dirt;
    private FamilyDog dog;
    private DogSprite dogSprite;
    private int dogCell=-1,paintedDog=-1;
    void companion(FamilyDog pet){
        if(dog==pet)return;
        dog=pet;
        if(dog==null)dogCell=paintedDog=-1;
        else if(dogSprite==null)dogSprite=new DogSprite();
        invalidate();
    }
    private boolean safeForDog(int cell,int ahead){
        if(cell<0||cell==ahead||!plan.canStep(at,cell))return false;
        if(crowd!=null&&!crowd.clear(cell))return false;
        if(moving!=null)for(int k=0;k<=moving.hops();k++)if(moving.cellAt(k)==cell)return false;
        return true;
    }
    // Step into the tile the owner just vacated. The dog never reserves a tile,
    // blocks a doorway, or occupies a resident's path. In a tight corner wait
    // out of the way until the next step opens up a space.
    private void queueDog(boolean walking){
        if(dog==null||plan.commercial||decorating)return;
        int ahead=walking?path[index]:-1;
        if(!safeForDog(dogCell,ahead)){
            dogCell=-1;
            for(int d=0;d<4;d++){
                int other=InteriorPlan.neighbor(at,d);
                if(!safeForDog(other,ahead))continue;
                dogCell=other;
                if(other!=landing&&other!=plan.entry)break;
            }
        }
        if(dogCell<0)return;
        float t=walking?Math.min(1f,playerElapsed()/(float)STEP_MS):0;
        float x=dogCell%18+.5f+(at%18-dogCell%18)*t;
        float y=dogCell/18+.55f+(at/18-dogCell/18)*t;
        depth.add(DOG_DRAW,x,y,y+.34f);
    }
    private void drawDog(Canvas c,float tileX,float tileY,float phase,long now){
        float x=X(tileX),y=Y(tileY);
        paint.setColor(0x49262424);paint.setStyle(Paint.Style.FILL);
        c.drawOval(x-.34f*tile,y+.26f*tile,x+.32f*tile,y+.39f*tile,paint);
        dogSprite.draw(c,dog,x,y-Math.abs(phase)*.07f*tile,tile/DogPortrait.WIDTH,now);
        if(!busy())paintedDog=dogCell;
    }
    void setDirt(int value){dirt=Math.max(0,Math.min(100,value));invalidate();}
    void setUpgrades(int mask){upgrades=mask&7;invalidate();}
    void setTheme(int value){theme=value;invalidate();}
    int selectedFurniture(){return selected;}
    void setDecorating(boolean active){
        if(decorating!=active){decorating=active;selected=-1;clearMotion();clearPlayerAction();updateMotion();}
        setContentDescription(active?"Decorate home. Select furniture, then choose a free floor tile.":plan!=null&&plan.commercial?"Venue cutaway. Tap a floor tile or service station.":"Home cutaway. Tap a floor tile to walk or furniture to interact.");invalidate();
    }
    private AvatarStyle style=AvatarStyle.defaults();
    void appearance(AvatarStyle next){style=next;invalidate();}
    private int at,action=WALK,index,lo,hi,top,bottom,landing=-1;
    private int[] path;
    private long started,playerPausedElapsed=-1;
    private float tile,left,upper;
    private static final long STEP_MS=145;
    private final Runnable tick=this::step;
    private long playerElapsed(){return playerPausedElapsed>=0?playerPausedElapsed:Math.max(0,SystemClock.uptimeMillis()-started);}
    private void logPlayer(String event,long elapsed){
        if(debugMovement&&path!=null)android.util.Log.d("Bore2AI","player "+event+" action="+action+" cell="+at+
            " segment="+index+" steps="+path.length+" elapsed="+elapsed);
    }
    private void updatePlayerMotion(){
        removeCallbacks(tick);
        if(path==null||plan==null)return;
        if(!available()){
            if(playerPausedElapsed<0){playerPausedElapsed=playerElapsed();logPlayer("paused",playerPausedElapsed);}
        }else{
            if(playerPausedElapsed>=0){
                logPlayer("resumed",playerPausedElapsed);
                started=SystemClock.uptimeMillis()-playerPausedElapsed;playerPausedElapsed=-1;
            }
            postOnAnimation(tick);
        }
        invalidate();
    }
    InteriorView(Context context,Listener listener){
        super(context);
        debugMovement=(context.getApplicationInfo().flags&android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE)!=0;
        this.listener=listener;setClickable(true);setFocusable(true);
        setContentDescription("Home cutaway. Tap a floor tile to walk or furniture to interact.");
    }
    void open(InteriorPlan p,int saved,int stair){
        socialFirst=socialSecond=-1;
        clearPlayerAction();clearMotion();dogCell=paintedDog=-1;plan=p;crowd=null;crowdKeys=null;crowdRoles=new int[0];crowdStations=crowdGoals=null;motionCounter=0;peopleStyles=new AvatarStyle[0];decorating=false;selected=-1;landing=stair;at=p.walkable(saved)?saved:p.entry;
        setContentDescription(p.commercial?"Venue cutaway. Tap a floor tile or service station.":"Home cutaway. Tap a floor tile to walk or furniture to interact.");
        lo=18;hi=-1;top=18;bottom=-1;
        for(int i=0;i<InteriorPlan.N;i++)if(p.floor(i)){lo=Math.min(lo,i%18);hi=Math.max(hi,i%18);top=Math.min(top,i/18);bottom=Math.max(bottom,i/18);}
        invalidate();
    }
    int cell(){return at;}
    boolean canRefreshPeople(){return plan!=null&&path==null;}
    boolean busy(){return path!=null||pending!=null;}
    private void clearPlayerAction(){
        removeCallbacks(tick);pending=null;path=null;index=0;action=WALK;targetPerson=-1;playerPausedElapsed=-1;stopPose();
    }
    void cancel(){clearPlayerAction();updateMotion();}
    void close(){socialFirst=socialSecond=-1;companion(null);clearPlayerAction();clearMotion();plan=null;crowd=null;crowdKeys=null;crowdRoles=new int[0];crowdStations=crowdGoals=null;peopleStyles=new AvatarStyle[0];decorating=false;selected=-1;}
    void use(int kind){
        if(plan==null||kind<0||kind>=plan.actionCount())return;
        if(decorating){selected=kind;listener.message(plan.labelAt(kind)+" selected");invalidate();return;}
        requestAction(kind,-1);
    }
    void exit(){if(!decorating&&plan!=null)requestAction(EXIT,-1);}
    void climb(int direction){if(!decorating&&plan!=null&&plan.walkable(landing)&&(direction==1||direction==-1))requestAction(direction==1?UP:DOWN,-1);}
    private void requestAction(int what,int target){
        if(!active)return;
        if(moving!=null){
            pending=new PendingAction(what,target);
            if(debugMovement&&moving.hops()>1){
                int id=crowd.id(moving.index),cell=-1;
                for(int i=0;i<paintedResidentCount;i++)if(paintedResidentIds[i]==id){cell=paintedResidentCells[i];break;}
                logTransit("queued",id,elapsed(),cell,pending);
            }
        }else dispatch(what,target);
    }
    private void dispatch(int what,int target){
        int[] next;
        switch(what){
            case WALK:next=route(target);break;
            case EXIT:next=route(plan.entry);break;
            case UP:case DOWN:next=route(landing);break;
            case TALK:next=crowd.routeToPerson(at,target);break;
            default:next=crowd==null?plan.routeToObject(at,what):crowd.routeToAny(at,crowdStations[what]);break;
        }
        if(next==null){listener.message("No clear path");return;}
        clearPlayerAction();action=what;targetPerson=what==TALK?target:-1;
        path=next;started=SystemClock.uptimeMillis();logPlayer("start",0);
        if(next.length==0&&available()){finish();return;}
        updateMotion();updatePlayerMotion();
    }
    private void finish(){
        logPlayer("arrived",0);removeCallbacks(tick);playerPausedElapsed=-1;
        int done=action,person=targetPerson;path=null;action=WALK;index=0;targetPerson=-1;
        if(done==TALK){listener.arrived(WALK,at);if(nearResident(person))listener.talkResident(person);updateMotion();return;}
        if(plan!=null&&(done==WALK||(done==EXIT&&at==plan.entry)||((done==UP||done==DOWN)&&at==landing)||(done>=0&&plan.canUse(at,done))))listener.arrived(done,at);
        updateMotion();
    }
    private void step(){
        if(path==null||plan==null)return;
        if(!available()||playerPausedElapsed>=0){updatePlayerMotion();return;}
        if(index==path.length){finish();return;}
        long now=SystemClock.uptimeMillis();
        while(path!=null&&now-started>=STEP_MS){
            int next=path[index];
            if(!plan.canStep(at,next)||(crowd!=null&&!crowd.canStep(at,next))){cancel();listener.message("Path blocked");return;}
            if(dog!=null)dogCell=at;
            at=next;index++;started+=STEP_MS;
            if(index==path.length){finish();return;}
        }
        invalidate();if(path!=null)postOnAnimation(tick);
    }
    @Override protected void onDetachedFromWindow(){clearPlayerAction();clearMotion();super.onDetachedFromWindow();}
    private float X(float x){return left+(x-lo)*tile;}
    private float Y(float y){return upper+(y-top)*tile;}
    private void rect(Canvas c,float x,float y,float w,float h,int color){
        paint.setColor(color);paint.setStyle(Paint.Style.FILL);c.drawRoundRect(X(x),Y(y),X(x+w),Y(y+h),tile*.07f,tile*.07f,paint);
    }
    private void text(Canvas c,String label,float x,float y,float size,int color){
        paint.setColor(color);paint.setTextSize(size);paint.setTextAlign(Paint.Align.CENTER);c.drawText(label,x,y,paint);
    }
    private static int shade(int color,float light){
        return (color&0xff000000)|((int)(((color>>16)&255)*light)<<16)|((int)(((color>>8)&255)*light)<<8)|(int)((color&255)*light);
    }
    private void face(Canvas c,float ax,float ay,float bx,float by,float cx,float cy,float dx,float dy,int color){
        surface.reset();surface.moveTo(X(ax),Y(ay));surface.lineTo(X(bx),Y(by));
        surface.lineTo(X(cx),Y(cy));surface.lineTo(X(dx),Y(dy));surface.close();
        paint.setStyle(Paint.Style.FILL);paint.setColor(color);c.drawPath(surface,paint);
    }
    // The floor remains the navigation plane. All room models use the same
    // projection and share a ground-level footprint with their hit targets.
    private void solid(Canvas c,float x,float y,float w,float d,float base,float top,int color){
        float ax=x+.22f*base,ay=y-.54f*base,bx=x+.22f*top,by=y-.54f*top;
        face(c,ax,ay,bx,by,bx,by+d,ax,ay+d,shade(color,.68f));
        face(c,ax,ay+d,bx,by+d,bx+w,by+d,ax+w,ay+d,shade(color,.81f));
        face(c,bx,by,bx+w,by,bx+w,by+d,bx,by+d,color);
    }
    private void bed(Canvas c,float x,float y){
        int wood=0xff8e644a,linen=0xfff0e8d7,quilt=HomeDecor.color(theme,3);
        for(int i=0;i<4;i++)solid(c,x+(i%2==0?.14f:.75f),y+(i<2?.14f:.80f),.08f,.08f,0,.15f,wood);
        solid(c,x+.10f,y+.09f,.76f,.82f,.13f,.21f,wood);
        solid(c,x+.11f,y+.08f,.74f,.09f,0,.51f,wood);
        solid(c,x+.15f,y+.16f,.66f,.70f,.21f,.32f,linen);
        solid(c,x+.14f,y+.42f,.68f,.44f,.29f,.36f,quilt);
        solid(c,x+.14f,y+.40f,.68f,.065f,.32f,.38f,shade(quilt,.87f));
        solid(c,x+.21f,y+.20f,.54f,.16f,.32f,.39f,0xfffff7e9);
    }
    private void sofa(Canvas c,float x,float y,int fabric){
        solid(c,x+.10f,y+.16f,.80f,.62f,0,.15f,0xff745846);
        solid(c,x+.12f,y+.12f,.76f,.18f,.12f,.47f,fabric);
        solid(c,x+.20f,y+.27f,.27f,.42f,.15f,.27f,fabric);
        solid(c,x+.49f,y+.27f,.27f,.42f,.15f,.27f,fabric);
        solid(c,x+.09f,y+.22f,.11f,.51f,.12f,.34f,shade(fabric,.88f));
        solid(c,x+.77f,y+.22f,.11f,.51f,.12f,.34f,shade(fabric,.88f));
    }
    private void counter(Canvas c,float x,float y){
        solid(c,x+.08f,y+.19f,.83f,.57f,0,.33f,0xff657e7d);
        solid(c,x+.06f,y+.17f,.87f,.62f,.33f,.40f,0xffd3c4ad);
        solid(c,x+.15f,y+.29f,.29f,.29f,.40f,.423f,0xff6e8e94);
        solid(c,x+.50f,y+.27f,.32f,.33f,.40f,.432f,0xff3b4146);
        for(int i=0;i<4;i++)solid(c,x+.535f+(i%2)*.124f,y+.30f+(i/2)*.127f,.083f,.088f,.432f,.452f,0xff747e83);
    }
    private void table(Canvas c,float x,float y,int finish){
        int rail=shade(finish,.77f);
        for(int i=0;i<4;i++)solid(c,x+(i%2==0?.16f:.72f),y+(i<2?.20f:.59f),.075f,.08f,0,.25f,rail);
        solid(c,x+.13f,y+.17f,.67f,.53f,.21f,.28f,rail);
        solid(c,x+.09f,y+.13f,.75f,.60f,.28f,.34f,finish);
    }
    private void shelf(Canvas c,float x,float y){
        int frame=0xff7b5945;
        solid(c,x+.11f,y+.36f,.64f,.065f,0,.81f,frame);
        for(int row=0;row<2;row++){
            float base=.05f+row*.36f;
            solid(c,x+.10f,y+.36f,.66f,.37f,base-.04f,base,0xffa8805c);
            for(int i=0;i<5;i++){
                int color=BOOK_COLORS[(row*3+i)%BOOK_COLORS.length];
                solid(c,x+.17f+i*.10f,y+.44f,.085f,.24f,base,base+.23f+.055f*((i+row)%2),color);
            }
        }
        solid(c,x+.10f,y+.36f,.055f,.38f,0,.81f,frame);
        solid(c,x+.72f,y+.36f,.055f,.38f,0,.81f,frame);
        solid(c,x+.08f,y+.34f,.72f,.42f,.78f,.84f,0xffb18b66);
    }
    private static final int[] BOOK_COLORS={0xff967050,0xff597b80,0xffad6758,0xffc2a77c,0xff70876d};
    private void treadmill(Canvas c,float x,float y){
        solid(c,x+.18f,y+.22f,.56f,.64f,0,.10f,0xff5e7076);
        solid(c,x+.23f,y+.24f,.46f,.59f,.10f,.13f,0xff39494e);
        for(int i=0;i<2;i++){
            float post=x+.18f+i*.50f;
            solid(c,post,y+.25f,.06f,.08f,.10f,.49f,0xff9aaba8);
            solid(c,post,y+.25f,.06f,.23f,.45f,.50f,0xff65767a);
        }
        solid(c,x+.17f,y+.22f,.58f,.15f,.48f,.55f,0xff465960);
        solid(c,x+.36f,y+.24f,.20f,.085f,.55f,.56f,0xff98c1ae);
    }
    private void arcade(Canvas c,float x,float y){
        solid(c,x+.18f,y+.34f,.50f,.40f,0,.42f,0xff315964);
        solid(c,x+.18f,y+.30f,.50f,.18f,.42f,.85f,0xff36474e);
        solid(c,x+.22f,y+.48f,.42f,.02f,.49f,.76f,0xff80b7bb);
        solid(c,x+.17f,y+.29f,.52f,.23f,.81f,.90f,0xffc88c58);
        solid(c,x+.16f,y+.46f,.54f,.28f,.40f,.46f,0xff9c7456);
        solid(c,x+.27f,y+.52f,.055f,.055f,.46f,.55f,0xffa54b42);
    }
    private void socialTable(Canvas c,float x,float y){
        table(c,x,y,0xffb4916d);
        solid(c,x+.23f,y+.33f,.20f,.20f,.34f,.36f,0xffdbd5c3);
        solid(c,x+.26f,y+.37f,.11f,.11f,.36f,.46f,0xff617f83);
        solid(c,x+.54f,y+.41f,.11f,.11f,.34f,.44f,0xffa76952);
    }
    private void activityFurniture(Canvas c,float x,float y){
        switch(plan.lot){
        case 8: treadmill(c,x,y);break;
        case 27: shelf(c,x,y);break;
        case 13: arcade(c,x,y);break;
        case 23:
            solid(c,x+.20f,y+.43f,.45f,.25f,0,.07f,0xff514944);
            solid(c,x+.36f,y+.51f,.12f,.09f,.07f,.35f,0xff424b50);
            solid(c,x+.07f,y+.44f,.70f,.10f,.35f,.78f,0xff303b42);
            solid(c,x+.11f,y+.54f,.62f,.012f,.39f,.74f,0xff89a9ad);break;
        default:
            table(c,x,y,0xffa67f5d);
            solid(c,x+.23f,y+.29f,.37f,.26f,.34f,.36f,0xffe7d9ba);
            solid(c,x+.56f,y+.46f,.09f,.12f,.34f,.45f,0xff6e8a84);
        }
    }
    private void doorway(Canvas c,float x,float y,boolean alongX){
        float w=alongX?.12f:.105f,d=alongX?.105f:.12f;
        float dx=alongX?.88f:0,dy=alongX?0:.88f;
        int leaf=0xff956c50,handle=0xffdab675;
        if(alongX){
            solid(c,x+.06f,y-.46f,.07f,.52f,0,.34f,leaf);
            solid(c,x+.105f,y-.43f,.065f,.05f,.17f,.21f,handle);
        }else{
            solid(c,x-.46f,y+.06f,.52f,.07f,0,.34f,leaf);
            solid(c,x-.43f,y+.105f,.05f,.065f,.17f,.21f,handle);
        }
        solid(c,x,y,w,d,0,.40f,0xffb6946c);
        solid(c,x+dx,y+dy,w,d,0,.40f,0xffb6946c);
        solid(c,x,y,alongX?1f:w,alongX?d:1f,.36f,.43f,0xffcba87f);
    }
    private void furniture(Canvas c,int kind,int cell){
        float x=cell%18,y=cell/18;
        paint.setColor(0x323c322d);c.drawOval(X(x+.06f),Y(y+.25f),X(x+.88f),Y(y+.93f),paint);
        switch(plan.actionAt(kind)){
            case VenueRules.WORK:
                solid(c,x+.11f,y+.13f,.76f,.59f,0,.29f,0xff9b724e);
                solid(c,x+.23f,y+.24f,.40f,.13f,.29f,.51f,0xff32484b);
                solid(c,x+.27f,y+.34f,.32f,.04f,.33f,.47f,0xff98c6bf);
                solid(c,x+.65f,y+.26f,.17f,.25f,.29f,.33f,0xffe6d7b8);break;
            case VenueRules.MEAL:
                counter(c,x,y);break;
            case VenueRules.ACTIVITY:
                activityFurniture(c,x,y);break;
            case VenueRules.MEET:
                socialTable(c,x,y);break;
            case BuildingPlan.STUDY:
                shelf(c,x,y);break;
            case BuildingPlan.FITNESS:
                treadmill(c,x,y);break;
            case InteriorPlan.BED:
                bed(c,x,y);break;
            case InteriorPlan.KITCHEN:
                counter(c,x,y);break;
            case InteriorPlan.HOBBY:
                table(c,x,y,0xffac8056);
                solid(c,x+.22f,y+.21f,.48f,.30f,.34f,.36f,0xffeee1bb);
                solid(c,x+.31f,y+.69f,.33f,.23f,0,.21f,0xff4b696b);break;
            case InteriorPlan.PHONE:
                solid(c,x+.18f,y+.22f,.60f,.58f,0,.26f,0xffb08b64);
                solid(c,x+.33f,y+.31f,.33f,.34f,.26f,.34f,0xff263b40);
                solid(c,x+.38f,y+.35f,.22f,.13f,.34f,.37f,0xff8bbdc6);break;
            case VenueRules.WAIT:
            case InteriorPlan.SOFA:
                sofa(c,x,y,plan.commercial?0xffd89e71:HomeDecor.color(theme,3));break;
            default:break;
        }
        if(!plan.commercial){
            int action=plan.actionAt(kind);
            if(action==InteriorPlan.BED&&(upgrades&1)!=0)
                solid(c,x+.14f,y+.69f,.68f,.125f,.36f,.39f,0xffc49862);
            if(action==InteriorPlan.KITCHEN&&(upgrades&2)!=0){
                solid(c,x+.24f,y+.23f,.05f,.05f,.40f,.57f,0xffb99360);
                solid(c,x+.24f,y+.23f,.05f,.16f,.54f,.58f,0xffc9aa78);
            }
            if(action==InteriorPlan.SOFA&&(upgrades&4)!=0)
                solid(c,x+.21f,y+.28f,.18f,.14f,.27f,.40f,0xffc79971);
        }
    }
    private void rug(Canvas c,int slot){
        int cell=plan.objects[slot],action=plan.actionAt(slot);
        if(action!=InteriorPlan.BED&&action!=InteriorPlan.SOFA&&action!=VenueRules.WAIT)return;
        for(int step=0;step<4;step++){
            int next=InteriorPlan.neighbor(cell,(step+1)%4);
            if(next==landing||next==plan.entry||!plan.canUse(next,slot))continue;
            float x=Math.min(cell%18,next%18)+.08f,y=Math.min(cell/18,next/18)+.10f;
            float w=cell%18==next%18?.84f:1.84f,d=cell/18==next/18?.80f:1.80f;
            int weave=plan.commercial?0xffa8785d:HomeDecor.color(theme,3);
            rect(c,x,y,w,d,shade(weave,.76f));
            rect(c,x+.04f,y+.04f,w-.08f,d-.08f,weave);
            paint.setColor(0x85efe3c9);
            for(int i=0;i<2;i++){
                float edge=.095f+i*.052f;
                if(w>d){
                    c.drawRect(X(x+edge),Y(y+.07f),X(x+edge+.025f),Y(y+d-.07f),paint);
                    c.drawRect(X(x+w-edge-.025f),Y(y+.07f),X(x+w-edge),Y(y+d-.07f),paint);
                }else{
                    c.drawRect(X(x+.07f),Y(y+edge),X(x+w-.07f),Y(y+edge+.025f),paint);
                    c.drawRect(X(x+.07f),Y(y+d-edge-.025f),X(x+w-.07f),Y(y+d-edge),paint);
                }
            }
            return;
        }
    }
    private void window(Canvas c,float x,float y,int trim){
        // Fit the daylight panes between the jambs of the cutaway back wall.
        solid(c,x,y,1f,.10f,0,.17f,trim);
        solid(c,x,y,.14f,.10f,.17f,.59f,trim);
        solid(c,x+.86f,y,.14f,.10f,.17f,.59f,trim);
        solid(c,x+.14f,y+.015f,.72f,.055f,.17f,.55f,0xffa9c7cd);
        solid(c,x+.49f,y+.065f,.035f,.03f,.17f,.55f,0xffdfcfb6);
        solid(c,x,y,1f,.11f,.55f,.60f,trim);
        solid(c,x+.085f,y,.83f,.15f,.13f,.18f,0xffd4b897);
    }
    private void floorTile(Canvas c,int x,int y){
        int floor=plan.commercial?0xffbdc9c6:HomeDecor.color(theme,0);
        paint.setStyle(Paint.Style.FILL);paint.setColor(floor);
        c.drawRect(X(x),Y(y),X(x+1)+.25f,Y(y+1)+.25f,paint);
        if(plan.commercial||theme==4){
            paint.setColor(0x2548575c);
            c.drawRect(X(x),Y(y),X(x+1),Y(y+.018f),paint);
            c.drawRect(X(x),Y(y),X(x+.018f),Y(y+1),paint);
        }else{
            for(int row=0;row<3;row++){
                float board=y+row/3f;
                paint.setColor(((x+y+row)&1)==0?0x0b62492c:0x0bfff5d7);
                c.drawRect(X(x),Y(board),X(x+1),Y(board+1f/3),paint);
                paint.setColor(0x244f412c);
                c.drawRect(X(x),Y(board),X(x+1),Y(board+.014f),paint);
                if(((x+y+row)&1)==0){
                    float seam=x+.12f+.22f*((y*3+row)%4);
                    c.drawRect(X(seam),Y(board),X(seam+.016f),Y(board+1f/3),paint);
                }
            }
        }
    }
    @Override protected void onDraw(Canvas c){
        paintedResidentCount=0;paintedDog=-1;
        c.drawColor(0xff223335);if(plan==null)return;
        float pad=Math.max(10,getResources().getDisplayMetrics().density*12);
        tile=Math.min((getWidth()-pad*2)/(hi-lo+1f),(getHeight()-pad*2)/(bottom-top+1f));
        if(tile<=0)return;
        left=(getWidth()-tile*(hi-lo+1))/2;upper=(getHeight()-tile*(bottom-top+1))/2;
        for(int i=0;i<InteriorPlan.N;i++)if(plan.floor(i)){
            int x=i%18,y=i/18;floorTile(c,x,y);
            // Sparse, subtle grime marks; never replace a tile or its collision.
            if(!plan.commercial&&dirt>=15&&((i*37+11)%101)<dirt/3){
                paint.setColor(0x284c3824);c.drawOval(X(x+.27f),Y(y+.36f),X(x+.62f),Y(y+.58f),paint);
            }
        }
        for(int k=0;k<plan.actionCount();k++)rug(c,k);
        int wallColor=plan.commercial?0xff785f52:HomeDecor.color(theme,2);
        for(int i=0;i<InteriorPlan.N;i++)if(plan.floor(i)){
            int x=i%18,y=i/18;
            for(int d=0;d<4;d++)if((plan.walls[i]&(1<<d))!=0){
                boolean outside=!plan.floor(InteriorPlan.neighbor(i,d)),alongX=(d&1)!=0;
                if(!outside&&d>=2)continue;
                float ax=x+(d==0?.95f:d==2?-.05f:0),ay=y+(d==1?.95f:d==3?-.05f:0);
                if(outside&&i==plan.entry&&d==plan.entryEdge){
                    rect(c,ax,ay,alongX?1:.08f,alongX?.08f:1,0xff5f9d8e);
                    doorway(c,ax,ay,alongX);
                }else if(outside&&d==3&&((x+y)&1)==0){
                    window(c,ax,ay,wallColor);
                }else solid(c,ax,ay,alongX?1:.10f,alongX?.10f:1,0,d==3?.32f:.16f,wallColor);
            }
        }
        if(plan.roomDoor>=0)doorway(c,plan.roomDoor%18+.95f,plan.roomDoor/18,false);
        if(landing>=0){
            float x=landing%18,y=landing/18;
            for(int k=0;k<5;k++)solid(c,x+.18f,y+.18f+k*.134f,.64f,.135f,0,.31f-k*.059f,0xffadc0bd);
        }
        if(path!=null){
            paint.setColor(0xff688f80);for(int k=index;k<path.length;k++)c.drawCircle(X(path[k]%18+.5f),Y(path[k]/18+.5f),tile*.08f,paint);
        }
        // Sort the furniture and all moving actors together using ground
        // contact points. Walls/floor remain the cutaway background.
        depth.clear();
        for(int k=0;k<plan.actionCount();k++){
            int cell=plan.objects[k];float x=cell%18+.5f,y=cell/18+.5f;
            depth.add(k,x,y,y+.45f);
        }
        float px=at%18+.5f,py=at/18+.5f,phase=0;
        boolean walking=path!=null&&index<path.length;
        if(walking){
            float t=Math.min(1f,playerElapsed()/(float)STEP_MS);
            int next=path[index];px+=(next%18-at%18)*t;py+=(next/18-at/18)*t;
            phase=(float)Math.sin((index+t)*Math.PI);
        }
        long now=SystemClock.uptimeMillis();
        queueDog(walking);
        if(!decorating&&crowd!=null)for(int i=0;i<crowd.size();i++){
            int cell=crowd.cell(i),mode=IndoorPose.IDLE,face=1;
            float x=cell%18+.5f,y=cell/18+.5f,wave=0f;
            if(moving!=null&&moving.index==i){
                float t=motionProgress();
                x=moving.x(t)+.5f;y=moving.y(t)+.5f;
                mode=IndoorPose.WALK;face=moving.facing(t);
                wave=(float)Math.sin(t*moving.hops()*Math.PI)*(((cell+moving.from)&2)==0?1f:-1f);
            }else if(crowdGoals!=null&&IndoorPose.atGoal(cell,crowdGoals[i])){
                mode=residentPose(i);face=facingStation(cell,crowdSlots[i]);
                int id=crowd.id(i);
                if(id==socialFirst||id==socialSecond){
                    int peer=peerAtStation(i);
                    mode=IndoorPose.IDLE;
                    if(peer>=0){
                        if(plan.actionAt(crowdSlots[i])==VenueRules.MEET){
                            face=IndoorPose.peerFacing(cell,crowd.cell(peer));
                            if(motionEnabled&&peerPoseUntil>now){
                                long elapsed=now-(peerPoseUntil-IndoorPose.PAIR_MS);
                                mode=IndoorPose.peerSpeaking(id,socialFirst,socialSecond,elapsed)?
                                        IndoorPose.SPEAK:IndoorPose.LISTEN;
                                wave=IndoorPose.peerGesture(elapsed);
                            }
                        }else{
                            // Both actors are settled at their shared meal
                            // or hobby. Reuse the real activity animation.
                            mode=residentPose(i);
                        }
                    }
                }
                if(motionEnabled&&npcPoseUntil>now&&mode!=IndoorPose.IDLE&&mode!=IndoorPose.SPEAK&&mode!=IndoorPose.LISTEN)
                    wave=(float)Math.sin((now+(id&255))*Math.PI/320);
            }
            paintedModes[i]=mode;paintedFaces[i]=face;paintedWaves[i]=wave;
            depth.add(InteriorPlan.COUNT+i,x,y,y+.35f);
        }
        depth.add(PLAYER_DRAW,px,py,py+.35f);
        int playerMode=walking?IndoorPose.WALK:playerPoseUntil>now?playerPose:IndoorPose.IDLE;
        float playerWave=walking?phase:playerPoseUntil>now?(float)Math.sin(now*Math.PI/300):0;
        for(int n=0;n<depth.size();n++){
            int id=depth.id(n);float x=depth.x(n),y=depth.y(n);
            if(id<InteriorPlan.COUNT){
                furniture(c,id,plan.objects[id]);
                if(tile>=27)text(c,plan.labelAt(id),X(x),Y(y+.48f),Math.min(tile*.22f,14),0xff332f2b);
            }else if(id==DOG_DRAW)drawDog(c,x,y,phase,now);
            else if(id==PLAYER_DRAW)drawPerson(c,x,y,playerMode,playerFacing,playerWave,style,true);
            else{
                int i=id-InteriorPlan.COUNT;
                drawPerson(c,x,y,paintedModes[i],paintedFaces[i],paintedWaves[i],peopleStyles[i],false);
                paintedResidentIds[paintedResidentCount]=crowd.id(i);
                paintedResidentCells[paintedResidentCount++]=screenCell(X(x),Y(y));
            }
        }
        if(decorating&&selected>=0&&selected<plan.actionCount()){
            int q=plan.objects[selected];float x=q%18,y=q/18;
            paint.setColor(0xfff2d77c);paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(Math.max(2,tile*.07f));
            c.drawRect(X(x)+2,Y(y)+2,X(x+1)-2,Y(y+1)-2,paint);paint.setStyle(Paint.Style.FILL);
        }
    }
    private void drawArm(Canvas c,float sx,float sy,float hx,float hy,int shirt,int skin){
        float ex=sx+(hx-sx)*.55f,ey=sy+(hy-sy)*.55f;
        paint.setStrokeWidth(.105f);paint.setColor(shirt);c.drawLine(sx,sy,ex,ey,paint);
        paint.setStrokeWidth(.076f);paint.setColor(skin);c.drawLine(ex,ey,hx,hy,paint);
        c.drawCircle(hx,hy,.047f,paint);
    }
    private void drawPerson(Canvas c,float px,float py,int mode,int facing,float wave,AvatarStyle style,boolean player){
        IndoorPose.sample(mode,facing,wave,poseBuffer);
        float[] p=poseBuffer;float bx=p[IndoorPose.BODY_X],by=p[IndoorPose.BODY_Y],hx=p[IndoorPose.HEAD_X],hy=p[IndoorPose.HEAD_Y];
        int skin=0xff000000|style.color(0),hair=0xff000000|style.color(1),shirt=0xff000000|style.color(2),pants=0xff000000|style.color(3);
        c.save();c.translate(X(px),Y(py));c.scale(tile,tile);
        paint.setStyle(Paint.Style.FILL);paint.setColor(0x55302010);c.drawOval(-.27f,.19f,.27f,.40f,paint);
        if(player){paint.setColor(0x9950b7a0);paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(.032f);c.drawOval(-.30f,.17f,.30f,.43f,paint);paint.setStyle(Paint.Style.FILL);}
        paint.setStrokeCap(Paint.Cap.ROUND);paint.setStrokeWidth(.115f);paint.setColor(pants);
        c.drawLine(bx-.085f,by+.11f,-.105f,p[IndoorPose.LEFT_FOOT],paint);
        c.drawLine(bx+.085f,by+.11f,.105f,p[IndoorPose.RIGHT_FOOT],paint);
        paint.setColor(0xff353438);
        c.drawRoundRect(-.18f,p[IndoorPose.LEFT_FOOT]-.025f,-.04f,p[IndoorPose.LEFT_FOOT]+.045f,.03f,.03f,paint);
        c.drawRoundRect(.04f,p[IndoorPose.RIGHT_FOOT]-.025f,.18f,p[IndoorPose.RIGHT_FOOT]+.045f,.03f,.03f,paint);
        drawArm(c,bx-.145f,by-.12f,p[IndoorPose.LEFT_X],p[IndoorPose.LEFT_Y],shirt,skin);
        paint.setColor(shirt);c.drawRoundRect(bx-.18f,by-.175f,bx+.18f,by+.15f,.08f,.08f,paint);
        paint.setColor(0x2288ffff);c.drawRoundRect(bx-.11f,by-.13f,bx+.08f,by+.04f,.04f,.04f,paint);
        paint.setColor(skin);c.drawRoundRect(hx-.065f,hy+.08f,hx+.065f,hy+.17f,.03f,.03f,paint);
        c.drawOval(hx-.139f,hy-.151f,hx+.139f,hy+.145f,paint);
        paint.setColor(hair);
        float top=style.choice(4)==1?.205f:style.choice(4)==3?.145f:.17f;
        if(style.choice(4)==2)c.drawRoundRect(hx-.155f,hy-.16f,hx+.155f,hy+.12f,.08f,.08f,paint);
        c.drawArc(hx-.15f,hy-top,hx+.15f,hy+.10f,180,180,true,paint);
        if(tile>=19){
            paint.setColor(0xff33333b);float look=facing<0?-.015f:facing>0?.015f:0;
            c.drawCircle(hx-.048f+look,hy+.015f,.012f,paint);c.drawCircle(hx+.048f+look,hy+.015f,.012f,paint);
        }
        drawArm(c,bx+.145f,by-.12f,p[IndoorPose.RIGHT_X],p[IndoorPose.RIGHT_Y],shirt,skin);
        if(mode==IndoorPose.READ){
            paint.setColor(0xffe5d6af);c.drawRoundRect(-.115f,-.055f,.115f,.045f,.018f,.018f,paint);
            paint.setColor(0xff807659);paint.setStrokeWidth(.016f);c.drawLine(0,-.045f,0,.035f,paint);
        }else if(mode==IndoorPose.CLEAN){
            float x=p[IndoorPose.RIGHT_X],y=p[IndoorPose.RIGHT_Y];paint.setColor(0xff94734d);paint.setStrokeWidth(.028f);c.drawLine(x,y,x+.04f,.37f,paint);
            paint.setColor(0xffd8b971);c.drawRoundRect(x-.05f,.36f,x+.13f,.42f,.02f,.02f,paint);
        }else if(mode==IndoorPose.EAT||mode==IndoorPose.COOK){
            boolean left=mode==IndoorPose.EAT&&facing<0;
            float x=p[left?IndoorPose.LEFT_X:IndoorPose.RIGHT_X],y=p[left?IndoorPose.LEFT_Y:IndoorPose.RIGHT_Y];paint.setColor(0xffe3e6dc);paint.setStrokeWidth(.022f);c.drawLine(x,y,x+.045f,y-.055f,paint);c.drawCircle(x+.045f,y-.055f,.022f,paint);
        }
        c.restore();
    }
    private int screenCell(float screenX,float screenY){
        int x=(int)Math.floor((screenX-left)/tile)+lo,y=(int)Math.floor((screenY-upper)/tile)+top;
        return InteriorPlan.inside(x,y)?y*18+x:-1;
    }
    @Override public boolean onTouchEvent(MotionEvent event){
        if(event.getActionMasked()!=MotionEvent.ACTION_UP)return true;
        if(plan==null||tile<=0)return true;
        int cell=screenCell(event.getX(),event.getY());if(!plan.floor(cell))return true;
        performClick();
        if(decorating){
            if(plan.occupied[cell]>=0)use(plan.occupied[cell]);
            else if(selected>=0)listener.moveFurniture(selected,cell);
            else listener.message("Select a piece of furniture first");
            return true;
        }
        for(int i=paintedResidentCount-1;i>=0;i--){
            if(cell==paintedResidentCells[i]&&crowd.index(paintedResidentIds[i])>=0){requestAction(TALK,paintedResidentIds[i]);return true;}
        }
        if(dog!=null&&cell==paintedDog&&!busy()&&!plan.commercial&&
                Math.abs(event.getX()-X(cell%18+.5f))<tile*.4f&&Math.abs(event.getY()-Y(cell/18+.55f))<tile*.4f){
            listener.visitDog();return true;
        }
        if(plan.occupied[cell]>=0)use(plan.occupied[cell]);
        else if(crowd!=null&&!crowd.clear(cell))listener.message("No clear path");
        else requestAction(WALK,cell);
        return true;
    }
    @Override public boolean performClick(){super.performClick();return true;}
}
