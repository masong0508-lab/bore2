package com.bore2.game;

import android.app.Activity;
import android.app.AlertDialog;
import android.widget.Toast;
import android.content.SharedPreferences;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.content.res.Configuration;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.ScrollView;
import android.widget.EditText;
import android.widget.ProgressBar;
import android.widget.Spinner;
import android.widget.ArrayAdapter;
import android.widget.AdapterView;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Mobile neighborhood life: native world generation, local travel, housing and venue gameplay. */
public final class MainActivity extends Activity {
    private static final int MAP_SIZE=1024;
    private static final int BG=LifeDeck.NIGHT, INK=LifeDeck.INK;
    private SharedPreferences prefs;
    private LifeBackupFiles lifeFiles;
    private boolean replacingLife;
    private SoundtrackPlayer soundtrack;
    private AvatarStyle appearance=AvatarStyle.defaults();
    private String playerName="Bore";
    private FamilyDog dog;
    private DogPreview petBadge;
    private Button homePetButton;
    private TextView title,hint,lifeStatus,dayHeading,peopleHeading;
    private String selectedDescription="";
    private Button nextStep;
    private LifeDeck deck;
    private FrameLayout shell;
    private WelcomeScreen welcome;
    private boolean starting=true,choosingHome,ownsHome,largeLabels,showHints=true;
    private SharedPreferences interfacePrefs;
    private int worldSlot;
    private WorldLaunch nextWorld;
    private LinearLayout root,panel;
    private FrameLayout pane;
    private MapView map;
    private WorldView3D world3d;
    private LinearLayout homePane;
    private InteriorView interiorView;
    private InteriorPlan interiorPlan;
    private BuildingPlan buildingPlan;
    private HomeDecor homeDecor;
    private String savedDecor="";
    private boolean decorating;
    private LinearLayout decorRow;
    private Button decorateButton,nextSpotButton,themeButton,resetRoomButton,householdButton,careButton;
    private int roomFloor=-1;
    private LinearLayout stairsRow;
    private Button upstairsButton,downstairsButton;
    private TextView roomCaption;
    private final Button[] roomButtons=new Button[InteriorPlan.COUNT];
    private Button exitRoomButton;
    private int interiorX=-1,interiorY=-1;
    private boolean inInterior;
    private Button dayButton,modeButton,travelButton,walkButton;
    private boolean walkMode;
    private LinearLayout walkControls;
    private int tileX,tileY,walkIndex,walkStepUnits,walkRemainder,walkPace;
    private int[] outdoorRoute;
    private OutdoorPath outdoorMap,cachedOutdoorMap;
    private int cachedOutdoorX=-1,cachedOutdoorY=-1;
    private final Runnable outdoorTick=this::stepOutdoor;
    private static final int WALK_MS=160;
    private static final String WALK_HINT="Tap to walk or turn · Drag to orbit";
    private final Handler travelHandler=new Handler(Looper.getMainLooper());
    private int[] travelRoute;
    private int travelIndex,travelCost,travelElapsed;
    private final Runnable travelTick=this::stepTravel;
    private final ExecutorService meshWorker=Executors.newSingleThreadExecutor();
    private volatile int serial;
    private int meshX=-1,meshY=-1,meshSeed,meshRevision=-1;
    private int requestX=-1,requestY=-1,requestSeed;
    private int generation=9;
    private int seed,capitalX,capitalY,cx,cy,radius=8,selectedX,selectedY,weekday;
    private boolean in3d=true,resumed,crowdMotion=true;
    private Button crowdButton;
    private int[] tiles=new int[0];
    private int lifeX,lifeY,minute=600,funds=250,energy=100,fun=50,social=50,food=100,sessions;
    private int lifeDay;
    private final Career career=new Career();
    private int homeX=-1,homeY=-1,rentDebt,careerShifts,trips,homeNights;
    private final MobileContacts contacts=new MobileContacts();
    private final LocalResidents.PeerHistory peerHistory=new LocalResidents.PeerHistory();
    private final Household household=new Household();
    private MeetupPlan meetup;
    private int meetupsDone;
    private final HomeSupplies supplies=new HomeSupplies();
    private final HomeCare care=new HomeCare();
    private ResidentSchedule.Grid residentGrid,residentGridPrevious;
    private int residentGridSeed,residentGridGeneration, residentRevision=-1,residentDay=-1,residentTime=-1,residentHome=-2,residentRoommate=-2;
    private int rentedKey(){return hasHome()?LifeRules.pack(homeX,homeY):-1;}
    private int rentAccount(){return ownsHome?-1:rentedKey();}
    private boolean hasHome(){return LifeRules.inside(homeX,homeY);}
    private boolean atHome(){return hasHome()&&lifeX==homeX&&lifeY==homeY;}
    private boolean atSelected(){return lifeX==selectedX&&lifeY==selectedY;}
    private int visualX(){return travelRoute!=null&&travelIndex>0?LifeRules.x(travelRoute[travelIndex-1]):lifeX;}
    private int visualY(){return travelRoute!=null&&travelIndex>0?LifeRules.y(travelRoute[travelIndex-1]):lifeY;}
    private int[] lastRoute=new int[0];
    private final int[] skills=new int[7];
    private static final String[] SKILL_NAMES={"Play","Logic","Fitness","Creativity","Cooking","Farming","Charisma"};
    private static int clamp100(int n){return Math.max(0,Math.min(100,n));}
    private static int clampBlock(int n){return Math.max(0,Math.min(MAP_SIZE-1,n));}
    private record WorldLaunch(int slot,int seed,String name,AvatarStyle style,FamilyDog dog){}

    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        interfacePrefs=getSharedPreferences("play_options",MODE_PRIVATE);
        int savedSlot=interfacePrefs.getInt("worldSlot",0);
        worldSlot=WorldSelect.validSlot(state==null?savedSlot:state.getInt("worldSlot",savedSlot));
        prefs=worldStore(worldSlot);
        boolean newWorld=!prefs.contains("seed")&&state!=null&&state.containsKey("newWorldSeed");
        if(!newWorld&&!prefs.contains("seed")){
            for(int i=0;i<WorldSelect.COUNT;i++)if(worldStore(i).contains("seed")){
                worldSlot=i;prefs=worldStore(i);break;
            }
        }
        lifeFiles=new LifeBackupFiles(this,prefs,new LifeBackupFiles.Host(){
            public boolean idle(){return (starting||!inInterior)&&travelRoute==null&&outdoorRoute==null&&!replacingLife;}
            public void checkpoint(){if(!starting){saveLife();saveView();}}
            public void suppressWorldSaves(boolean value){replacingLife=value;}
            public void reloadLife(){recreate();}
        });
        soundtrack=new SoundtrackPlayer(this);
        seed=newWorld?state.getInt("newWorldSeed"):prefs.getInt("seed",WorldSelect.STARTER_SEED);
        dog=FamilyDog.load(newWorld?state.getString(FamilyDog.KEY):prefs.getString(FamilyDog.KEY,null),seed);
        generation=prefs.getInt("worldGeneration",prefs.contains("seed")?8:9)==9?9:8;
        appearance=AvatarStyle.decode(newWorld?state.getInt("newWorldStyle"):prefs.getInt("avatarStyle",-1));
        playerName=AvatarStyle.cleanName(newWorld?state.getString("newWorldName","Bore"):prefs.getString("avatarName","Bore"));
        radius=Math.max(4,Math.min(16,prefs.getInt("radius",8)));
        weekday=Math.max(0,Math.min(6,prefs.getInt("day",prefs.getBoolean("weekend",false)?5:0)));
        in3d=prefs.getBoolean("view3d",true);crowdMotion=prefs.getBoolean("crowdMotion",true);
        resetNative();
        cx=clampCenter(prefs.getInt("x",capitalX));cy=clampCenter(prefs.getInt("y",capitalY));
        selectedX=cx;selectedY=cy;
        lifeX=clampBlock(prefs.getInt("lifeX",capitalX));lifeY=clampBlock(prefs.getInt("lifeY",capitalY));
        tileX=prefs.getInt("tileX",lifeX*18+2);tileY=prefs.getInt("tileY",lifeY*18+2);
        if(!OutdoorPath.valid(tileX,tileY)||tileX/18!=lifeX||tileY/18!=lifeY)resetOutdoorPosition();
        minute=Math.max(0,Math.min(1439,prefs.getInt("minute",600)));
        walkRemainder=Math.max(0,Math.min(LifeRules.WALK_CLOCK_MS-1,prefs.getInt("walkRemainder",0)));
        funds=LifeRules.credit(prefs.getInt("funds",250),0);energy=clamp100(prefs.getInt("energy",100));
        fun=clamp100(prefs.getInt("fun",50));social=clamp100(prefs.getInt("social",50));food=clamp100(prefs.getInt("food",100));
        sessions=Math.max(0,prefs.getInt("sessions",0));
        lifeDay=LifeRules.credit(prefs.getInt("lifeDay",0),0);
        career.load(prefs.getString("career",""),seed,lifeDay,prefs.getInt("lastShiftDay",-1),this::actualJobSite);
        homeX=prefs.getInt("homeX",-1);homeY=prefs.getInt("homeY",-1);
        if(!hasHome()){homeX=homeY=-1;}
        ownsHome=hasHome()&&prefs.getBoolean("ownsHome",false);
        rentDebt=LifeRules.credit(prefs.getInt("rentDebt",0),0);
        careerShifts=LifeRules.credit(prefs.getInt("careerShifts",0),0);
        trips=LifeRules.credit(prefs.getInt("trips",0),0);homeNights=LifeRules.credit(prefs.getInt("homeNights",0),0);
        for(int i=0;i<skills.length;i++)skills[i]=Math.max(0,Math.min(4400,prefs.getInt("skill"+i,0)));
        contacts.load(prefs.getString("contacts",""));savedDecor=prefs.getString("homeDecor","");
        peerHistory.load(prefs.getString(LocalResidents.PeerHistory.KEY,""),seed,lifeDay);
        String savedHousehold=prefs.getString("household","");
        int previousMember=Household.savedMember(savedHousehold,seed,rentedKey());
        if(previousMember>=0)household.load(savedHousehold,seed,rentedKey(),contacts.affinity(previousMember),validRoommateResidence(previousMember));
        supplies.load(prefs.getInt("supplyStock",0),hasHome()&&prefs.getInt("upgradeHome",-1)==rentedKey()?prefs.getInt("furnitureUpgrades",0):0);
        care.load(prefs.getString("homeCare",""),seed,rentedKey(),household.member());
        meetup=MeetupPlan.load(prefs.getString("meetup",""),seed,lifeDay,minute,contacts::affinity,this::lotAtKey);
        if(meetup!=null&&(meetup.contact==rentedKey()||meetup.contact==household.member()))meetup=null;
        meetupsDone=LifeRules.credit(prefs.getInt("meetupsDone",0),0);

        largeLabels=interfacePrefs.getBoolean("large",false);
        showHints=interfacePrefs.getBoolean("hints",true);
        walkPace=LifeRules.walkPace(interfacePrefs.getInt("walkPace",LifeRules.DEFAULT_WALK_PACE));
        shell=new FrameLayout(this);
        shell.setBackgroundColor(BG);
        root=new LinearLayout(this);
        shell.addView(root,new FrameLayout.LayoutParams(-1,-1));
        root.setBackgroundColor(BG);
        shell.setOnApplyWindowInsetsListener((v,insets)->{
            if(Build.VERSION.SDK_INT>=30){
                android.graphics.Insets p=insets.getInsets(WindowInsets.Type.systemBars());
                v.setPadding(p.left,p.top,p.right,p.bottom);
            }else v.setPadding(insets.getSystemWindowInsetLeft(),insets.getSystemWindowInsetTop(),
                               insets.getSystemWindowInsetRight(),insets.getSystemWindowInsetBottom());
            return insets;
        });
        deck=new LifeDeck(this);panel=deck;
        panel.setOrientation(LinearLayout.VERTICAL);panel.setBackgroundColor(BG);
        pane=new FrameLayout(this);
        pane.setBackgroundColor(Color.rgb(174,196,204));
        // Keep the GLSurfaceView attached across rotation. Change only
        // the two pane layout parameters, not the Activity or GL renderer.
        root.addView(pane);root.addView(panel);
        layoutPanes(getResources().getConfiguration());
        hint=new TextView(this);hint.setTextColor(INK);hint.setTextSize(11);hint.setGravity(Gravity.CENTER);
        hint.setBackgroundColor(0xdd102338);hint.setPadding(dp(4),0,dp(4),0);
        hint.setMaxLines(1);hint.setEllipsize(android.text.TextUtils.TruncateAt.END);
        world3d=new WorldView3D(this,(x,y,tx,ty,ox,oy,id)->{
            if(inInterior||travelRoute!=null||!in3d||!currentScene()||id!=meshRevision||ox!=meshX||oy!=meshY)return;
            if(walkMode){walkTo(tx,ty);return;}
            selectedX=x;selectedY=y;updateDetails();
        },this::fallback3D);
        world3d.appearance(appearance);world3d.residentSeed(seed);
        map=new MapView();
        pane.addView(world3d,new FrameLayout.LayoutParams(-1,-1));
        pane.addView(map,new FrameLayout.LayoutParams(-1,-1));
        pane.addView(hint,new FrameLayout.LayoutParams(-1,dp(22),Gravity.BOTTOM));
        buildWalkControls();buildHomePane();buildDeck();
        setContentView(shell);shell.requestApplyInsets();
        if(ownsHome&&atHome())world3d.openStreetView();
        showMode();refresh();
        if(atHome()&&prefs.getBoolean("insideHome",false))enterHome(prefs.getInt("roomCell",-1),prefs.getInt("roomFloor",0));
        else if(prefs.getBoolean("insideVenue",false)&&prefs.getInt("insideX",-1)==lifeX&&prefs.getInt("insideY",-1)==lifeY){
            selectedX=lifeX;selectedY=lifeY;
            enterVenue(prefs.getInt("roomCell",-1),-1,prefs.getInt("insideLot",-1),prefs.getInt("roomFloor",0));
        }
        if(newWorld){choosingHome=true;showWelcome();showStarterHomes();}
        else if(state!=null&&state.getBoolean("live",false)&&prefs.contains("seed"))enterGame();
        else showWelcome();
        if(!choosingHome&&savedSlot!=worldSlot)interfacePrefs.edit().putInt("worldSlot",worldSlot).apply();
    }
    @Override protected void onSaveInstanceState(Bundle state){
        WorldLaunch launch=nextWorld;
        if(launch==null&&choosingHome)launch=new WorldLaunch(worldSlot,seed,playerName,appearance,dog);
        state.putBoolean("live",!starting||launch!=null&&launch.name()==null);
        state.putInt("worldSlot",launch==null?worldSlot:launch.slot());
        if(launch!=null&&launch.name()!=null){
            state.putInt("newWorldSeed",launch.seed());
            state.putString("newWorldName",launch.name());
            state.putInt("newWorldStyle",launch.style().encode());
            if(launch.dog()!=null)state.putString(FamilyDog.KEY,launch.dog().save(launch.seed()));
        }
        super.onSaveInstanceState(state);
    }
    private SharedPreferences worldStore(int slot){
        // The first slot keeps the original save file, including legacy lives.
        return getSharedPreferences(slot==0?"world_preview":"world_"+(slot+1),MODE_PRIVATE);
    }
    private void showWelcome(){
        boolean existing=prefs.contains("seed");
        starting=true;
        if(welcome!=null)shell.removeView(welcome);
        root.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
        welcome=new WelcomeScreen(this,existing,playerName,
                weekdayName()+"  "+clock(minute)+"   ·   $"+funds+"   ·   "+(ownsHome?"Home in Bore City":hasHome()?"Home in San Boreas":"San Boreas"),
                appearance,dog,existing?this::enterGame:this::createFamily,this::showWorlds,this::saveFiles,this::settings);
        welcome.setClickable(true);welcome.setFocusable(true);
        shell.addView(welcome,new FrameLayout.LayoutParams(-1,-1));
        welcome.requestFocus();
        world3d.setCrowdActive(false);interiorView.setActive(false);
    }
    private void showWorlds(){
        if(replacingLife||!starting)return;
        WorldSelect.Slot[] slots=new WorldSelect.Slot[WorldSelect.COUNT];
        for(int i=0;i<slots.length;i++){
            SharedPreferences world=worldStore(i);
            slots[i]=new WorldSelect.Slot(world.contains("seed"),
                AvatarStyle.cleanName(world.getString("avatarName","Bore")),
                world.getInt("lifeDay",0),world.getInt("funds",250));
        }
        new WorldSelect(this,slots,worldSlot,this::playWorld,this::createWorld).show();
    }
    private void playWorld(int slot){
        if(replacingLife||!starting||!worldStore(slot).contains("seed"))return;
        if(slot==worldSlot){enterGame();return;}
        launchWorld(new WorldLaunch(slot,0,null,null,null));
    }
    private void createWorld(int slot,boolean generated){
        if(replacingLife||!starting||worldStore(slot).contains("seed"))return;
        int worldSeed=generated?freshWorldSeed():WorldSelect.STARTER_SEED;
        new FamilyCreator(this,false,(name,style,pet)->{
            if(!worldStore(slot).contains("seed"))launchWorld(new WorldLaunch(slot,worldSeed,name,style,pet));
        }).show();
    }
    private int freshWorldSeed(){
        java.util.Random random=new java.util.Random();
        int candidate;
        boolean used;
        do{
            candidate=random.nextInt();used=candidate==WorldSelect.STARTER_SEED;
            for(int i=0;i<WorldSelect.COUNT;i++){
                if(candidate==worldStore(i).getInt("seed",WorldSelect.STARTER_SEED))used=true;
            }
        }while(used);
        return candidate;
    }
    private void launchWorld(WorldLaunch launch){
        if(!starting||replacingLife||isFinishing()||isDestroyed())return;
        // Finish pausing the old scene without writing into the selected slot.
        nextWorld=launch;replacingLife=true;recreate();
    }
    private void enterGame(){
        if(replacingLife)return;
        starting=false;
        if(welcome!=null){shell.removeView(welcome);welcome=null;}
        root.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_AUTO);
        deck.select(0);showMode();updateDetails();
        if(in3d&&!inInterior)requestScene();
        if(inInterior||!prefs.contains("seed"))saveLife();
    }
    private void saveFiles(){
        if(starting&&!prefs.contains("seed")){lifeFiles.restoreOnly();return;}
        lifeFiles.show();
    }
    private void createFamily(){
        for(int i=0;i<WorldSelect.COUNT;i++)if(!worldStore(i).contains("seed")){createWorld(i,false);return;}
        showWorlds();
    }
    private void layoutPanes(Configuration config){
        boolean wide=config.orientation==Configuration.ORIENTATION_LANDSCAPE;
        root.setOrientation(wide?LinearLayout.HORIZONTAL:LinearLayout.VERTICAL);
        int side=Math.min(408,Math.max(266,Math.round(config.screenWidthDp*.41f)));
        int height=Math.min(318,Math.max(300,Math.round(config.screenHeightDp*.43f)));
        if(config.screenHeightDp<550)height=Math.min(height,Math.round(config.screenHeightDp*.53f));
        if(config.screenWidthDp<540)side=Math.max(230,config.screenWidthDp/2);
        pane.setLayoutParams(wide?new LinearLayout.LayoutParams(0,-1,1):new LinearLayout.LayoutParams(-1,0,1));
        panel.setLayoutParams(wide?new LinearLayout.LayoutParams(dp(side),-1):new LinearLayout.LayoutParams(-1,dp(height)));
    }
    @Override public void onConfigurationChanged(Configuration config){
        super.onConfigurationChanged(config);
        if(root!=null){layoutPanes(config);root.requestApplyInsets();root.requestLayout();}
        if(world3d!=null&&in3d)world3d.requestRender();
    }
    private int dp(int value){return Math.round(value*getResources().getDisplayMetrics().density);}
    private Button addButton(LinearLayout row,String label,Runnable action){
        return addButton(row,label,action,false);
    }
    private Button addButton(LinearLayout row,String label,Runnable action,boolean keepWalkMode){
        Button b=new Button(this);b.setText(label);b.setAllCaps(false);b.setTextSize(12);
        b.setMinWidth(0);b.setMinimumWidth(0);b.setPadding(0,0,0,0);
        LifeDeck.tile(row,b,LifeDeck.CARD);
        b.setOnClickListener(v->{
            if(replacingLife)return;
            if(travelRoute!=null&&b!=travelButton){notice("Finish or cancel your trip first");return;}
            if(inInterior){notice("Use a station or leave the building first");return;}
            boolean wasWalking=walkMode;
            if(walkMode&&b!=walkButton){
                if(outdoorRoute!=null){notice("Finish or stop walking first");return;}
                if(!keepWalkMode)endWalkMode(false);
            }
            action.run();
            // Overview can use a different map-window origin at the world
            // edge. Request it after the action chooses the resulting view.
            if(wasWalking&&!walkMode&&in3d)requestScene();
        });
        return b;
    }
    private String weekdayName(){
        return new String[]{"Mon","Tue","Wed","Thu","Fri","Sat","Sun"}[weekday];
    }
    private void buildDeck(){
        lifeStatus=new TextView(this);
        petBadge=deck.badge;petBadge.setOnClickListener(v->showPetCenter());
        deck.portrait.setOnClickListener(v->journal());deck.menu.setOnClickListener(v->pauseMenu());
        deck.resident.setOnClickListener(v->journal());
        for(int i=0;i<4;i++){final int need=i;deck.onNeed(i,()->careOptions(need));}
        title=new TextView(this);title.setTextColor(INK);title.setTextSize(12);
        title.setMaxLines(2);title.setEllipsize(android.text.TextUtils.TruncateAt.END);
        title.setPadding(dp(10),dp(3),dp(10),dp(3));title.setGravity(Gravity.CENTER_VERTICAL);
        title.setBackground(LifeDeck.round(0xe3102338,dp(12)));title.setOnClickListener(v->locationCard());
        FrameLayout.LayoutParams chip=new FrameLayout.LayoutParams(-1,dp(44),Gravity.TOP|Gravity.LEFT);
        chip.setMargins(dp(5),dp(4),dp(132),0);pane.addView(title,chip);
        nextStep=addButton(deck.row(0),"Find your first home",this::guideAction);
        LifeDeck.skin(nextStep,LifeDeck.GOLD,BG);
        LinearLayout primary=deck.row(0);
        travelButton=addButton(primary,"Travel here",this::visitSelected);
        addButton(primary,"Home",this::homeAction);
        addButton(primary,"Find places",this::showFinder);
        LinearLayout quick=deck.row(0);
        addButton(quick,"Enter",this::enterSelected);
        addButton(quick,"Character",this::showCharacterEditor);
        modeButton=addButton(quick,in3d?"Map":"3D",this::switchMap);
        deck.heading(1,"Explore San Boreas");
        LinearLayout places=deck.row(1);
        addButton(places,"My location",()->{cx=lifeX;cy=lifeY;selectedX=cx;selectedY=cy;refresh();deck.select(0);});
        addButton(places,"Center lot",()->{cx=selectedX;cy=selectedY;refresh();deck.select(0);});
        addButton(places,"Capital",()->{cx=capitalX;cy=capitalY;selectedX=cx;selectedY=cy;refresh();deck.select(0);});
        LinearLayout zoom=deck.row(1);
        addButton(zoom,"Zoom −",()->{if(in3d)world3d.zoomBy(1.22f);else{radius=Math.min(16,radius+2);refresh();}});
        addButton(zoom,"Zoom +",()->{if(in3d)world3d.zoomBy(.82f);else{radius=Math.max(4,radius-2);refresh();}});
        otherMode=addButton(zoom,"Map",this::switchMap);
        LinearLayout visit=deck.row(1);
        addButton(visit,"Find places",()->{deck.select(0);showFinder();});
        addButton(visit,"Lot details",this::locationCard);
        dayHeading=deck.heading(2,"Plan your day");
        LinearLayout time=deck.row(2);
        addButton(time,"Activities",this::showActivities);
        addButton(time,"Rest 1h",this::rest);
        addButton(time,"Wait",this::showWait,true);
        LinearLayout work=deck.row(2);
        addButton(work,"Career",this::showCareer);
        addButton(work,"Work shift",this::workShift);
        addButton(work,"Life goals",this::showGoals);
        LinearLayout meals=deck.row(2);
        addButton(meals,"Eat / cook",this::mealAction);
        dayButton=addButton(meals,"Sleep",this::goSleep);
        addButton(meals,"Calendar",()->showActivityCalendar(false));
        peopleHeading=deck.heading(3,"Your neighborhood");
        LinearLayout socialRow=deck.row(3);
        addButton(socialRow,"Meet locals",this::showLocals);
        addButton(socialRow,"Contacts",this::showContactList);
        LinearLayout family=deck.row(3);
        addButton(family,"Character",this::showCharacterEditor);
        LifeDeck.skin(addButton(family,"Pet Center",this::showPetCenter,true),LifeDeck.TEAL,INK);
        addButton(deck.row(3),"Household journal",this::journal,true);
        deck.heading(4,"Game and preferences");
        LinearLayout files=deck.row(4);
        musicButton(files,"Music",this::showMusic);
        addButton(files,"Life saves",this::saveFiles,true);
        addButton(files,"Save now",this::checkpoint);
        LinearLayout preferences=deck.row(4);
        addButton(preferences,"Settings",this::settings);
        crowdButton=addButton(preferences,crowdMotion?"Crowds: moving":"Crowds: still",this::toggleCrowds);
        addButton(preferences,"How to play",this::help);
        LinearLayout session=deck.row(4);
        addButton(session,"New life",()->{toTitle();if(starting)createFamily();});
        addButton(session,"Save and title",this::toTitle);
        deck.largerLabels(largeLabels);
    }
    private Button otherMode;
    private void switchMap(){
        if(!world3d.available())return;
        in3d=!in3d;showMode();if(in3d)requestScene();else map.invalidate();
    }
    private void mealAction(){if(atHome())enterHome(-1);else eatMeal();}
    private void goSleep(){
        if(atHome())enterHome(-1);
        else if(hasHome()){deck.select(0);homeAction();}
        else notice("Choose Home on Live to find a bed of your own");
    }
    private void updateGuide(){
        dayHeading.setText(career.employed()?career.rank()+"  ·  "+career.shifts()+" shifts":"Plan your day  ·  "+sessions+" activities");
        peopleHeading.setText(dog==null?"Your neighborhood":dog.name+"  ·  "+dog.needs());
        if(travelRoute!=null)return;
        String next=LifePrompt.label(prompt(),dog==null?"":dog.name);
        nextStep.setText(next);
        int tone=atSelected()?LifeDeck.CARD:LifeDeck.TEAL;
        if(!Integer.valueOf(tone).equals(travelButton.getTag())){
            LifeDeck.skin(travelButton,tone,INK);travelButton.setTag(tone);
        }
    }
    private int prompt(){
        int suggestion=LifePrompt.pick(atSelected(),atHome(),hasHome(),LifeRules.isHome(selectedLot()),
                funds>=LifeRules.LEASE&&rentDebt==0,energy,food,fun,social,dog==null?100:dog.food,
                career.employed(),meetup!=null&&meetup.state(lifeDay,minute)!=MeetupPlan.MISSED);
        return suggestion==LifePrompt.HOME&&homeNights>0?LifePrompt.GOALS:suggestion;
    }
    private void guideAction(){
        switch(prompt()){
            case LifePrompt.TRAVEL:tripPreview();break;
            case LifePrompt.FIND_HOME:homeTour();break;
            case LifePrompt.MOVE_IN:case LifePrompt.HOME:homeAction();break;
            case LifePrompt.WORK:findPlaces(LifeRules.WORK);break;
            case LifePrompt.PET:showPetCenter();break;
            case LifePrompt.FRIENDS:showLocals();break;
            case LifePrompt.PLAN:showMeetup();break;
            case LifePrompt.REST:careOptions(0);break;
            case LifePrompt.MEAL:careOptions(1);break;
            case LifePrompt.PLAY:case LifePrompt.CALENDAR:showActivityCalendar(false);break;
            default:showGoals();
        }
    }
    private void locationCard(){
        new AlertDialog.Builder(this).setTitle(atSelected()?"Your location":"Selected destination")
            .setMessage(selectedDescription+"\n\n"+(atSelected()?"You’re here.":LifeRules.distance(lifeX,lifeY,selectedX,selectedY)+" blocks from you."))
            .setPositiveButton("Close",null).show();
    }
    private void careOptions(int index){
        if(travelRoute!=null||outdoorRoute!=null){notice("Finish moving before choosing an activity");return;}
        if(inInterior){
            String[] ways={"Use a bed or sofa at home, or rest at a venue.","Cook at your kitchen or visit a food counter.",
                    "Try a hobby station, a local activity or a game with your dog.","Talk to someone nearby or call a friend from home."};
            new AlertDialog.Builder(this).setTitle(LifeDeck.NEEDS[index]).setMessage(ways[index])
                .setPositiveButton("Got it",null).show();return;
        }
        int[] values={energy,food,fun,social};
        String[][] choices={{"Rest for one hour","Go home","Find a home"},{"Eat or cook","Find food and groceries"},
                {"Local activities","Activity calendar","Pet Center"},{"Meet locals","Contacts","Pet Center"}};
        new AlertDialog.Builder(this).setTitle(LifeDeck.NEEDS[index]+"  ·  "+values[index]+"/100")
            .setItems(choices[index],(d,i)->{
                if(walkMode)endWalkMode(true);
                deck.select(0);
                if(index==0){if(i==0)rest();else if(i==1)homeAction();else findPlaces(LifeRules.HOMES);}
                else if(index==1){if(i==0)mealAction();else findPlaces(LifeRules.FOOD);}
                else if(i==2)showPetCenter();
                else if(index==2){if(i==0)showActivities();else showActivityCalendar(false);}
                else if(i==0)showLocals();else showContactList();
            }).setNegativeButton("Back",null).show();
    }
    private void journal(){
        if(travelRoute!=null)return;
        if(outdoorRoute!=null)updateDetails();
        new AlertDialog.Builder(this).setTitle(playerName+"  ·  Day "+(lifeDay+1)).setMessage(lifeStatus.getText())
            .setPositiveButton("Close",null).setNeutralButton("Life goals",(d,i)->showGoals()).show();
    }
    private void checkpoint(){
        if(travelRoute!=null||outdoorRoute!=null||(inInterior&&interiorView.busy())){notice("Finish moving before saving");return;}
        saveLife();saveView();notice("Life saved");
    }
    private void toTitle(){
        if(travelRoute!=null||outdoorRoute!=null||(inInterior&&(decorating||interiorView.busy()))){
            notice("Finish moving or decorating before leaving");return;
        }
        if(walkMode)endWalkMode(true);
        saveLife();saveView();showWelcome();
    }
    private void pauseMenu(){
        if(travelRoute!=null||outdoorRoute!=null){notice("Finish or stop moving first");return;}
        GamePause.show(this,weekdayName()+"  "+clock(minute),playerName,appearance,dog,funds,
            new Runnable[]{()->{},this::journal,this::checkpoint,this::showMusic,this::settings,this::help,this::toTitle});
    }
    private void settings(){
        new AlertDialog.Builder(this).setTitle("Settings")
            .setMultiChoiceItems(new String[]{"Show camera tips","Larger dashboard labels","Music playback"},
                new boolean[]{showHints,largeLabels,soundtrack.enabled()},(d,i,value)->{
                    if(i==0){showHints=value;hint.setVisibility((showHints||!in3d)&&!inInterior?View.VISIBLE:View.GONE);}
                    if(i==1){largeLabels=value;deck.largerLabels(value);}
                    if(i==2)soundtrack.setEnabled(value);
                    interfacePrefs.edit().putBoolean("hints",showHints).putBoolean("large",largeLabels).apply();
                }).setPositiveButton("Done",null).setNeutralButton("Walking clock",(d,i)->walkingClockSettings()).show();
    }
    private void walkingClockSettings(){
        if(outdoorRoute!=null||travelRoute!=null){notice("Finish moving before changing the walking clock");return;}
        String[] labels={"Classic · 1.2 seconds/minute","Normal · 2.4 seconds/minute","Slow · 4.8 seconds/minute","Very slow · 12 seconds/minute"};
        new AlertDialog.Builder(this).setTitle("Outdoor walking clock")
            .setSingleChoiceItems(labels,walkPace,(d,i)->{
                walkPace=LifeRules.walkPace(i);
                interfacePrefs.edit().putInt("walkPace",walkPace).apply();
                d.dismiss();notice("Walking clock: "+labels[i]);
            }).setNegativeButton("Back",(d,i)->settings()).show();
    }
    private void help(){
        String[] chapters={"Settle in","Move around","Look after yourself","Meet people and pets","Save your life"};
        String[] pages={"Create your Bore and buy a home in Bore City. Use Home on Live to go inside, and My day to find work and activities.",
                "Tap a lot, then Travel here. Pinch to zoom or drag to orbit. Walk mode lets you tap clear ground. Settings > Walking clock slows the time spent walking; jobs, waits and trips keep their normal durations. Places brings you back to your location.",
                "Tap a need to see ways to improve it. At the hobby desk choose creative work, music, games or puzzles, alone or with an available roommate. My day has work, meals and the activity calendar.",
                "Open People to meet locals, call contacts or visit Pet Center. Your dog’s portrait opens care. The journal keeps track of your household and plans.",
                "Use Game to save or export your current life. Save and title takes you to Worlds, where you can play a different save or start a life in an empty slot."};
        new AlertDialog.Builder(this).setTitle("How to play").setItems(chapters,(d,i)->
            new AlertDialog.Builder(this).setTitle(chapters[i]).setMessage(pages[i])
                .setPositiveButton("Got it",null).setNegativeButton("Topics",(a,b)->help()).show())
            .setNegativeButton("Close",null).show();
    }

    private void resetNative(){
        cachedOutdoorMap=null;cachedOutdoorX=cachedOutdoorY=-1;
        residentGrid=residentGridPrevious=null;
        int center=NativeWorld.initGeneration(seed,generation);capitalX=center&65535;capitalY=center>>>16;
    }
    private int clampCenter(int x){return NeighborhoodWindow.mapCenter(x,radius);}
    // The full map stays inside the world; the walking scene instead shares
    // the collision grid's center and pads its outer ocean as needed.
    private int sceneCenterX(){return NeighborhoodWindow.sceneCenter(cx,lifeX,walkMode);}
    private int sceneCenterY(){return NeighborhoodWindow.sceneCenter(cy,lifeY,walkMode);}
    private boolean currentScene(){return meshRevision==serial&&meshSeed==seed&&meshX==sceneCenterX()&&meshY==sceneCenterY();}
    private static String placeName(String description){
        String place=description.split("[|\n]",2)[0].trim();
        return place.isEmpty()?"San Boreas":place;
    }
    private void updateTitle(){
        String place=placeName(selectedDescription);
        int distance=LifeRules.distance(lifeX,lifeY,selectedX,selectedY);
        title.setText((atSelected()?"":distance+(distance==1?" block  ·  ":" blocks  ·  "))+place);
    }
    private void toggleCrowds(){crowdMotion=!crowdMotion;crowdButton.setText(crowdMotion?"Crowds: moving":"Crowds: still");world3d.setCrowdActive(resumed&&!starting&&in3d&&!inInterior&&crowdMotion);interiorView.setMotionEnabled(crowdMotion);saveLife();}
    private void showMode(){
        updateTitle();
        world3d.setCrowdActive(resumed&&!starting&&in3d&&!inInterior&&crowdMotion);
        interiorView.setActive(resumed&&!starting&&inInterior);
        interiorView.setMotionEnabled(crowdMotion);
        deck.room(inInterior);title.setVisibility(inInterior?View.GONE:View.VISIBLE);
        hint.setVisibility((showHints||!in3d)&&!inInterior?View.VISIBLE:View.GONE);
        walkButton.setVisibility(in3d&&!inInterior?View.VISIBLE:View.GONE);
        walkControls.setVisibility(walkMode&&!inInterior?View.VISIBLE:View.GONE);
        if(inInterior){world3d.setVisibility(View.GONE);map.setVisibility(View.GONE);homePane.setVisibility(View.VISIBLE);hint.setText(interiorPlan.commercial?"Venue · walk to a service station":"Home · tap a floor tile or use furniture");return;}
        homePane.setVisibility(View.GONE);
        world3d.setVisibility(in3d?View.VISIBLE:View.GONE);map.setVisibility(in3d?View.GONE:View.VISIBLE);
        modeButton.setText(in3d?"Map":"3D");
        modeButton.setEnabled(world3d.available());otherMode.setEnabled(world3d.available());
        otherMode.setText(in3d?"Map":"3D");
        hint.setText(walkMode?WALK_HINT:!in3d?"Drag to explore · Tap a lot · Center lot to travel":
                currentScene()?
                "Drag to orbit · Pinch to zoom · Tap a lot":"Loading 3D neighborhood…");
        if(!world3d.available())hint.setText("3D scene unavailable — map remains usable");
        world3d.select(selectedX,selectedY);
    }
    private void refresh(){
        cx=clampCenter(cx);cy=clampCenter(cy);
        int[] next=NativeWorld.tiles(cx,cy,radius);
        int side=2*radius+1;
        tiles=next!=null&&next.length==side*side?next:new int[0];
        updateTitle();
        if(selectedX<cx-radius||selectedX>cx+radius||selectedY<cy-radius||selectedY>cy+radius){
            selectedX=cx;selectedY=cy;
        }
        updateDetails();map.invalidate();if(in3d)requestScene();
    }
    private void requestScene(){
        if(inInterior||!world3d.available())return;
        if(currentScene()){
            world3d.select(selectedX,selectedY);
            hint.setText(walkMode?WALK_HINT:"Drag to orbit · Pinch to zoom · Tap a lot");updateStreetResidents();return;
        }
        final int x=sceneCenterX(),y=sceneCenterY();
        if(requestX==x&&requestY==y&&requestSeed==seed)return;
        final int version=++serial,key=seed;
        requestX=x;requestY=y;requestSeed=key;
        hint.setText("Loading 3D neighborhood…");
        meshWorker.execute(()->{
            if(version!=serial)return;
            PreparedScene next;
            try{
                byte[][] materials=new byte[1][];
                float[] data=NativeWorld.mesh(x,y,4,materials);
                // CPU work stays on this serial worker, never the GL thread.
                // Recheck the request between indexes to avoid publishing stale work.
                next=PreparedScene.build(data,materials[0],()->version==serial);
            }catch(OutOfMemoryError ex){next=null;}
            final PreparedScene mesh=next;
            if(version!=serial)return;
            runOnUiThread(()->{
                if(version!=serial||isFinishing()||isDestroyed())return;
                Runnable failure=()->{
                    if(version!=serial||isFinishing()||isDestroyed())return;
                    requestX=requestY=meshX=meshY=meshRevision=-1;
                    if(walkMode)endWalkMode(false);
                    in3d=false;showMode();hint.setText("3D scene unavailable — map remains usable");
                };
                if(mesh==null){failure.run();return;}
                final int peopleDay=weekday,peopleTime=minute/6,peopleHome=rentedKey(),peopleRoommate=household.member();
                final int[] people=streetResidents(x,y);
                world3d.setScene(mesh,x,y,version,people,()->{
                    if(version!=serial||isFinishing()||isDestroyed())return;
                    requestX=requestY=-1;meshX=x;meshY=y;meshSeed=key;meshRevision=version;
                    residentRevision=version;residentDay=peopleDay;residentTime=peopleTime;residentHome=peopleHome;residentRoommate=peopleRoommate;
                    // Publish timer presence on the UI thread; the renderer
                    // already adopted these same people with the new mesh.
                    world3d.residents(people,version);
                    world3d.select(selectedX,selectedY);updateStreetResidents();
                    if(in3d&&!inInterior)hint.setText(walkMode?WALK_HINT:"Drag to orbit · Pinch to zoom · Tap a lot");
                },failure);
                world3d.select(selectedX,selectedY);
            });
        });
    }
    private void fallback3D(){
        if(isFinishing()||isDestroyed())return;
        serial++;requestX=requestY=meshX=meshY=meshRevision=-1;
        if(walkMode)endWalkMode(false);
        in3d=false;showMode();hint.setText("3D scene unavailable — map remains usable");
    }
    private void showMusic(){
        MusicPanel.show(this,soundtrack);
    }
    private Button musicButton(LinearLayout row,String label,Runnable action){
        Button button=addButton(row,label,action);
        if(row.getOrientation()==LinearLayout.VERTICAL)button.setLayoutParams(new LinearLayout.LayoutParams(-1,dp(44)));
        button.setOnClickListener(v->action.run());return button;
    }
    private void advanceTime(int elapsed){
        elapsed=Math.max(0,elapsed);
        if(dog!=null)dog=dog.elapsed(minute,elapsed);
        if(hasHome()){
            int member=household.member();
            boolean roommate=member>=0;
            int trait=roommate?ResidentSchedule.trait(seed,member):0;
            boolean crossesHour=elapsed>=60-minute%60;
            // An hourly debit can create appetite before a later arrival in the same action.
            if(crossesHour||(roommate&&care.wantsMeal(trait)&&HomeCareSchedule.mayArrive(minute,elapsed))){
                HomeCareSchedule schedule=roommate
                    ?new HomeCareSchedule(residentGridAt(homeX,homeY,6),seed,member,rentedKey()):null;
                care.advance(weekday,minute,elapsed,true,roommate,trait,schedule);
            }
        }
        int total=minute+elapsed,days=total/1440;
        // Actions already account for their own energy and food costs.
        // Passive social/fun decay uses elapsed clock buckets so short trips
        // cannot reset the fractional portion of the timer.
        fun=LifeRules.needAfterTime(fun,minute,elapsed,LifeRules.FUN_DECAY_MINUTES);
        social=LifeRules.needAfterTime(social,minute,elapsed,LifeRules.SOCIAL_DECAY_MINUTES);
        lifeDay=LifeRules.credit(lifeDay,days);weekday=(weekday+days)%7;minute=total%1440;
        int[] bill=household.rent(funds,rentDebt,days,rentAccount());funds=bill[0];rentDebt=bill[1];
    }
    private void notice(String message){Toast.makeText(this,message,Toast.LENGTH_SHORT).show();}
    private void tripPreview(){
        if(atSelected()||travelRoute!=null)return;
        final int x=selectedX,y=selectedY;
        if(!NativeWorld.canVisit(lifeX,lifeY)||!NativeWorld.canVisit(x,y)){
            notice("Choose a land lot or walk off the bridge first");return;
        }
        int[] route=NativeWorld.route(lifeX,lifeY,x,y);
        if(!LifeRules.validRoute(lifeX,lifeY,x,y,route)||route.length==0){
            notice("No local route. Try a nearer lot or a bridge.");return;
        }
        int minutes=LifeRules.travelMinutes(route.length),cost=LifeRules.travelEnergy(route.length);
        String arrival=clock((minute+minutes)%1440)+(minute+minutes>=1440?" next day":"");
        String destination=placeName(selectedDescription);
        AlertDialog.Builder plan=new AlertDialog.Builder(this).setTitle(destination)
            .setMessage(route.length+" blocks · "+minutes+" minutes · Arrive "+arrival+
                "\nEnergy cost "+cost+" · You have "+energy+(energy<cost?"\nRest before traveling.":""))
            .setNegativeButton("Stay here",null);
        if(energy>=cost)plan.setPositiveButton("Leave now",(d,i)->{
            if(!inInterior&&travelRoute==null&&selectedX==x&&selectedY==y)visitSelected();
        });
        plan.show();
    }
    private void visitSelected(){
        if(travelRoute!=null){cancelTravel(true);return;}
        if(!NativeWorld.canVisit(lifeX,lifeY)){notice("Walk off the bridge onto land before starting a longer trip");return;}
        if(!NativeWorld.canVisit(selectedX,selectedY)){notice("Choose a land lot to visit");return;}
        int[] route=NativeWorld.route(lifeX,lifeY,selectedX,selectedY);
        if(!LifeRules.validRoute(lifeX,lifeY,selectedX,selectedY,route)){notice("No local land route. Try a nearer lot or a bridge.");return;}
        int blocks=route.length;
        if(blocks==0){notice("Already at this lot");return;}
        int elapsed=LifeRules.travelMinutes(blocks),cost=LifeRules.travelEnergy(blocks);
        if(energy<cost){notice("Rest before traveling");return;}
        // Show the real native route. The trip commits once on arrival, never
        // saves the player halfway across a bridge, and cancels without cost.
        travelRoute=route;travelIndex=0;travelCost=cost;travelElapsed=elapsed;
        lastRoute=new int[blocks+1];lastRoute[0]=LifeRules.pack(lifeX,lifeY);
        System.arraycopy(route,0,lastRoute,1,blocks);
        deck.select(0);travelButton.setText("Cancel trip");stepTravel();
    }
    private void stepTravel(){
        if(travelRoute==null)return;
        int n=travelRoute.length;
        travelIndex=Math.min(n,travelIndex+Math.max(1,(n+23)/24));
        int x=visualX(),y=visualY();
        world3d.player(x,y);map.invalidate();
        nextStep.setText("Traveling  ·  "+travelIndex+" / "+n+" blocks   ·   "+travelElapsed+" min");
        lifeStatus.setText("Traveling · "+travelIndex+"/"+n+" blocks\n"+travelElapsed+" game minutes · "+travelCost+" energy");
        if(travelIndex<n){travelHandler.postDelayed(travelTick,115);return;}
        lifeX=x;lifeY=y;resetOutdoorPosition();energy=clamp100(energy-travelCost);food=clamp100(food-travelElapsed/30);
        advanceTime(travelElapsed);trips=LifeRules.credit(trips,1);
        travelRoute=null;travelIndex=0;travelButton.setText("Travel here");
        cx=lifeX;cy=lifeY;selectedX=lifeX;selectedY=lifeY;refresh();saveLife();notice("Arrived");
    }
    private void cancelTravel(boolean announce){
        travelHandler.removeCallbacks(travelTick);
        if(travelRoute==null)return;
        travelRoute=null;travelIndex=0;lastRoute=new int[0];travelButton.setText("Travel here");
        updateDetails();if(announce)notice("Trip canceled");
    }
    private void buildWalkControls(){
        walkButton=new Button(this);walkButton.setAllCaps(false);walkButton.setText("Walk mode");walkButton.setTextSize(12);
        FrameLayout.LayoutParams toggle=new FrameLayout.LayoutParams(dp(122),dp(44),Gravity.TOP|Gravity.RIGHT);
        LifeDeck.skin(walkButton,0xe3102338,INK);
        toggle.setMargins(0,dp(4),dp(4),0);pane.addView(walkButton,toggle);
        walkButton.setOnClickListener(v->{if(!inInterior&&travelRoute==null)toggleWalk();});
        walkControls=new LinearLayout(this);walkControls.setOrientation(LinearLayout.HORIZONTAL);
        FrameLayout.LayoutParams pad=new FrameLayout.LayoutParams(-1,dp(48),Gravity.BOTTOM);
        pad.bottomMargin=dp(22);pane.addView(walkControls,pad);
        directionButton("North",0,-1);directionButton("West",-1,0);directionButton("East",1,0);directionButton("South",0,1);
        walkControls.setVisibility(View.GONE);
    }
    private void directionButton(String label,int dx,int dy){
        Button b=new Button(this);b.setText(label);b.setTextSize(12);b.setAllCaps(false);
        b.setMinWidth(0);b.setMinimumWidth(0);b.setPadding(0,0,0,0);
        LifeDeck.skin(b,LifeDeck.TEAL,INK);walkControls.addView(b,new LinearLayout.LayoutParams(0,-1,1));
        b.setOnClickListener(v->{
            if(!walkMode)return;
            int start=walkOrigin();
            walkTo(OutdoorPath.x(start)+dx,OutdoorPath.y(start)+dy,true);
        });
    }
    private void resetOutdoorPosition(){tileX=lifeX*18+2;tileY=lifeY*18+2;}
    private OutdoorPath makeOutdoorMap(){
        int bx=NeighborhoodWindow.walkCenter(lifeX),by=NeighborhoodWindow.walkCenter(lifeY);
        if(cachedOutdoorMap!=null&&cachedOutdoorX==bx&&cachedOutdoorY==by)return cachedOutdoorMap;
        cachedOutdoorMap=OutdoorPath.create((bx-1)*18,(by-1)*18,NativeWorld.walkMask(bx,by),NativeWorld.walkHeights(bx,by));
        cachedOutdoorX=bx;cachedOutdoorY=by;return cachedOutdoorMap;
    }
    private void toggleWalk(){
        if(walkMode){endWalkMode(true);return;}
        OutdoorPath p=makeOutdoorMap();
        int spawn=p==null?-1:p.nearestInBlock(OutdoorPath.pack(tileX,tileY),lifeX,lifeY);
        if(spawn<0||OutdoorPath.x(spawn)/18!=lifeX||OutdoorPath.y(spawn)/18!=lifeY){notice("No safe walking position on this lot");return;}
        tileX=OutdoorPath.x(spawn);tileY=OutdoorPath.y(spawn);outdoorMap=p;
        walkMode=true;in3d=true;cx=lifeX;cy=lifeY;selectedX=lifeX;selectedY=lifeY;
        walkButton.setText("Stop walking");world3d.followPlayer(true);showMode();refresh();saveLife();
    }
    private int walkOrigin(){
        return outdoorRoute==null?OutdoorPath.pack(tileX,tileY):outdoorRoute[walkIndex];
    }
    private void walkTo(int tx,int ty){walkTo(tx,ty,false);}
    private void walkTo(int tx,int ty,boolean direct){
        if(!walkMode)return;
        if(!in3d||!currentScene()){notice("Loading the current neighborhood");return;}
        boolean inFlight=outdoorRoute!=null;
        OutdoorPath p=inFlight?outdoorMap:makeOutdoorMap();
        int[] route=p==null||!OutdoorPath.valid(tx,ty)?null:
                p.walkingRoute(walkOrigin(),OutdoorPath.pack(tx,ty),direct,inFlight);
        if(route==null){notice("Choose reachable ground, not a cliff, building or water");return;}
        if(route.length==0)return;
        outdoorMap=p;outdoorRoute=route;walkIndex=0;
        // Leave the active animation, callback and accumulated time intact.
        if(!inFlight)beginOutdoorStep();
    }
    private void beginOutdoorStep(){
        if(outdoorRoute==null)return;
        int next=outdoorRoute[walkIndex],at=OutdoorPath.pack(tileX,tileY);
        int ms=outdoorMap.duration(at,next,WALK_MS);
        if(ms==0){finishOutdoor();return;}
        walkStepUnits=LifeRules.walkClockUnits(ms,walkPace);
        world3d.playerTile(OutdoorPath.x(next),OutdoorPath.y(next),ms);
        travelHandler.postDelayed(outdoorTick,ms);
    }
    private void stepOutdoor(){
        if(outdoorRoute==null)return;
        int next=outdoorRoute[walkIndex++];
        tileX=OutdoorPath.x(next);tileY=OutdoorPath.y(next);
        // A redirect keeps this landing. A cancelled, unfinished step earns no time.
        int[] elapsed=LifeRules.walkClock(walkRemainder,walkStepUnits);
        walkRemainder=elapsed[1];
        if(elapsed[0]>0)advanceTime(elapsed[0]);
        if(walkIndex>=outdoorRoute.length){finishOutdoor();return;}
        beginOutdoorStep();
        if(elapsed[0]>0){showClockAndNeeds();updateStreetResidents();}
    }
    private void commitOutdoor(){
        travelHandler.removeCallbacks(outdoorTick);
        outdoorRoute=null;outdoorMap=null;
        walkIndex=walkStepUnits=0;
        lifeX=tileX/18;lifeY=tileY/18;selectedX=lifeX;selectedY=lifeY;
        world3d.playerTile(tileX,tileY,0);saveLife();
    }
    private void finishOutdoor(){
        commitOutdoor();cx=lifeX;cy=lifeY;refresh();saveLife();
    }
    private void endWalkMode(boolean refreshView){
        if(!walkMode)return;
        commitOutdoor();walkMode=false;walkButton.setText("Walk mode");world3d.followPlayer(false);
        if(refreshView){cx=lifeX;cy=lifeY;showMode();refresh();}
        else {showMode();updateDetails();}
        saveLife();
    }
    private int selectedLot(){
        int x=selectedX-cx+radius,y=selectedY-cy+radius,side=radius*2+1;
        if(x<0||y<0||x>=side||y>=side||tiles.length!=side*side)return -1;
        int code=tiles[y*side+x];return (code&7)==0?-1:(code>>>3)&63;
    }
    private void showFinder(){
        new AlertDialog.Builder(this).setTitle("Find nearby places")
            .setItems(new String[]{"Homes to rent","Workplaces","Food and groceries","Local venues","Tall buildings","Highlands to explore","Activity calendar"},(d,i)->{
                if(i==LifeRules.CALENDAR)showActivityCalendar(false);else findPlaces(i);
            })
            .setNegativeButton("Close",null).show();
    }
    private void findPlaces(int kind){
        int[] found=LifeRules.nearby(tiles,cx,cy,radius,lifeX,lifeY,kind,12);
        if(found.length==0){notice("No matching places in this map area. Explore or zoom out.");return;}
        String[] labels=new String[found.length];
        for(int i=0;i<found.length;i++){
            int x=LifeRules.x(found[i]),y=LifeRules.y(found[i]);
            labels[i]=NativeWorld.describe(x,y,weekday).split("\\n",2)[0]+(kind==LifeRules.TALL?" · "+NativeWorld.storeys(x,y)+" floors":"")+" · "+LifeRules.distance(lifeX,lifeY,x,y)+" blocks away";
        }
        new AlertDialog.Builder(this).setTitle(kind==LifeRules.HOMES?"Homes to rent":kind==LifeRules.WORK?"Workplaces":kind==LifeRules.FOOD?"Food nearby":kind==LifeRules.TALL?"Tall buildings":kind==LifeRules.HIGHLANDS?"Highlands to explore":"Local venues")
            .setItems(labels,(d,i)->{selectedX=LifeRules.x(found[i]);selectedY=LifeRules.y(found[i]);updateDetails();notice("Selected — tap Travel here");})
            .setNegativeButton("Close",null).show();
    }
    private String calendarActivity(int[] v){
        return NativeWorld.activityText(v[ActivityOpening.ID],0)+" · "+
            clock(v[ActivityOpening.OPENS])+"–"+clock(v[ActivityOpening.CLOSES])+
            " · $"+v[2]+" · "+v[10]+" min";
    }
    private void showActivityCalendar(boolean tomorrow){
        if(!resumed||inInterior||travelRoute!=null||outdoorRoute!=null||replacingLife)return;
        int date=(weekday+(tomorrow?1:0))%7;
        int world=seed,revision=generation,day=lifeDay;
        int[] found=LifeRules.nearby(tiles,cx,cy,radius,lifeX,lifeY,LifeRules.CALENDAR,12);
        java.util.ArrayList<Integer> places=new java.util.ArrayList<>();
        java.util.ArrayList<String> labels=new java.util.ArrayList<>();
        for(int key:found){
            int x=LifeRules.x(key),y=LifeRules.y(key);
            int[] a=NativeWorld.activity(x,y,date,0,minute,funds,energy);
            int[] b=NativeWorld.activity(x,y,date,1,minute,funds,energy);
            if(!ActivityOpening.validEntry(a)||!ActivityOpening.validEntry(b))continue;
            places.add(key);
            labels.add(NativeWorld.describe(x,y,date).split("\\n",2)[0]+" · "+
                LifeRules.distance(lifeX,lifeY,x,y)+" blocks away\n"+calendarActivity(a)+"\n"+calendarActivity(b));
        }
        String title="Activity calendar · "+(tomorrow?"Tomorrow":"Today");
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle(title)
            .setNegativeButton("Close",null)
            .setNeutralButton(tomorrow?"Today":"Tomorrow",(d,i)->showActivityCalendar(!tomorrow));
        if(labels.isEmpty())dialog.setMessage("No scheduled venues in this map area. Explore or zoom out to discover more.");
        else dialog.setItems(labels.toArray(new String[0]),(d,i)->{
            if(seed==world&&generation==revision&&lifeDay==day)showCalendarVenue(places.get(i),tomorrow);
        });
        dialog.show();
    }
    private void showCalendarVenue(int key,boolean tomorrow){
        if(!resumed||inInterior||travelRoute!=null||outdoorRoute!=null||replacingLife)return;
        int x=LifeRules.x(key),y=LifeRules.y(key),date=(weekday+(tomorrow?1:0))%7;
        int[] a=NativeWorld.activity(x,y,date,0,minute,funds,energy);
        int[] b=NativeWorld.activity(x,y,date,1,minute,funds,energy);
        if(!ActivityOpening.validEntry(a)||!ActivityOpening.validEntry(b)){notice("This venue no longer has scheduled activities");return;}
        StringBuilder info=new StringBuilder(tomorrow?"Tomorrow":"Today");
        info.append("\n\n").append(calendarActivity(a)).append("\n").append(activityDetails(a))
            .append("\n\n").append(calendarActivity(b)).append("\n").append(activityDetails(b));
        int[] route=NativeWorld.route(lifeX,lifeY,x,y);
        if(!LifeRules.validRoute(lifeX,lifeY,x,y,route)){
            info.append("\n\nNo local land route from here. Select the venue to plan a trip in stages.");
        }else{
            int cost=LifeRules.travelEnergy(route.length),elapsed=LifeRules.travelMinutes(route.length);
            ActivityOpening.Arrival arrival=ActivityOpening.arrival(weekday,minute,route.length,funds,energy,rentDebt,rentAccount(),household);
            info.append("\n\n");
            if(route.length==0)info.append("Already at this venue");
            else info.append("Route now: ").append(route.length).append(" blocks · ").append(elapsed).append(" min · ").append(cost).append(" energy");
            if(arrival==null)info.append("\nRest before traveling.");
            else{
                String[] days={"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
                info.append("\nArrival: ").append(days[arrival.weekday()]).append(" ").append(clock(arrival.minute()))
                    .append(" · $").append(arrival.funds()).append(" · Energy ").append(arrival.energy());
                if(arrival.days()==(tomorrow?1:0)){
                    info.append("\nOn arrival (before walking to the station):");
                    for(int slot=0;slot<2;slot++){
                        int[] v=NativeWorld.activity(x,y,arrival.weekday(),slot,arrival.minute(),arrival.funds(),arrival.energy());
                        if(ActivityOpening.validEntry(v))info.append("\n").append(NativeWorld.activityText(v[ActivityOpening.ID],0))
                            .append(": ").append(NativeWorld.activityText(v[0],2));
                    }
                }else info.append("\nThe selected calendar day is different from this trip's arrival day.");
            }
        }
        info.append("\n\nSelecting a venue does not travel, wait, reserve or pay for an activity.");
        int world=seed,revision=generation;
        new AlertDialog.Builder(this).setTitle(NativeWorld.describe(x,y,date).split("\\n",2)[0])
            .setMessage(info.toString())
            .setPositiveButton("Select venue",(d,i)->{
                if(!resumed||seed!=world||generation!=revision||inInterior||travelRoute!=null||outdoorRoute!=null||replacingLife)return;
                selectedX=x;selectedY=y;
                if(Math.abs(x-cx)>radius||Math.abs(y-cy)>radius){cx=x;cy=y;refresh();}else updateDetails();
                notice("Venue selected — tap Travel here or Activities if already here");
            }).setNeutralButton("Back",(d,i)->showActivityCalendar(tomorrow)).setNegativeButton("Cancel",null).show();
    }
    private void homeTour(){
        int[] places=LifeRules.nearby(tiles,cx,cy,radius,lifeX,lifeY,LifeRules.HOMES,12);
        new HomeTour(this,funds,places,lifeX,lifeY,weekday,false,(x,y)->{
            if(inInterior||travelRoute!=null||outdoorRoute!=null||hasHome())return;
            selectedX=x;selectedY=y;deck.select(0);updateDetails();
            if(atSelected())homeAction();else tripPreview();
        },null).show();
    }
    private void showStarterHomes(){
        final int range=16;
        int x=NeighborhoodWindow.mapCenter(capitalX,range),y=NeighborhoodWindow.mapCenter(capitalY,range);
        int[] lots=LifeRules.starterLots(NativeWorld.tiles(x,y,range),x,y,range,capitalX,capitalY,24);
        new HomeTour(this,funds,lots,capitalX,capitalY,weekday,true,this::reviewStarterHome,()->{
            choosingHome=false;
            recreate();
        }).show();
    }
    private void reviewStarterHome(int x,int y){
        int price=LifeRules.starterPrice(lotAtKey(LifeRules.pack(x,y)));
        if(!choosingHome||price<=0||price>funds){showStarterHomes();return;}
        new AlertDialog.Builder(this).setTitle("Buy this home?")
                .setMessage(placeName(NativeWorld.describe(x,y,weekday))+"\n\n$"+price+" to buy  ·  $"+(funds-price)+" left")
                .setNegativeButton("Back",(d,i)->showStarterHomes()).setOnCancelListener(d->showStarterHomes())
                .setPositiveButton("Buy and move in",(d,i)->{
                    if(!choosingHome||prefs.contains("seed")||funds<price)return;
                    choosingHome=false;ownsHome=true;funds-=price;
                    homeX=lifeX=selectedX=x;homeY=lifeY=selectedY=y;cx=x;cy=y;
                    resetOutdoorPosition();world3d.openStreetView();refresh();enterGame();
                    interfacePrefs.edit().putInt("worldSlot",worldSlot).apply();
                    notice("Welcome home, "+playerName+"!");
                }).show();
    }
    private void homeAction(){
        if(atHome()){enterHome(-1);return;}
        if(atSelected()&&LifeRules.isHome(selectedLot())){
            if(rentDebt>0){notice("Clear your overdue rent before moving");return;}
            if(funds<LifeRules.LEASE){notice("A lease costs $"+LifeRules.LEASE+". Find work to earn it.");return;}
            final int x=lifeX,y=lifeY;
            new AlertDialog.Builder(this).setTitle("Lease this home?")
                .setMessage("$"+LifeRules.LEASE+" to move in, then $"+LifeRules.DAILY_RENT+" per game day. You’ll have $"+(funds-LifeRules.LEASE)+" left."+(dog==null?"":" "+dog.name+" will move in with you."))
                .setPositiveButton("Move in",(d,i)->{
                    if(lifeX!=x||lifeY!=y||funds<LifeRules.LEASE||rentDebt>0)return;
                    funds-=LifeRules.LEASE;homeX=x;homeY=y;ownsHome=false;savedDecor="";homeDecor=null;household.clear();meetup=null;supplies.moveHome();care.clear();updateDetails();saveLife();notice("Welcome home");
                }).setNegativeButton("Cancel",null).show();return;
        }
        if(!hasHome()){homeTour();return;}
        locateHome();
        notice("Home selected — tap Travel here");
    }
    private void locateHome(){
        selectedX=homeX;selectedY=homeY;
        if(Math.abs(selectedX-cx)>radius||Math.abs(selectedY-cy)>radius){cx=homeX;cy=homeY;refresh();}
        else updateDetails();
    }
    private boolean petReady(){
        if(!resumed||replacingLife||isFinishing()||isDestroyed())return false;
        if(travelRoute!=null||outdoorRoute!=null||
           (inInterior&&(!interiorCurrent()||!atHome()||decorating||interiorView.busy()))){
            notice("Finish your current action first");return false;
        }
        return true;
    }
    private void showPetCenter(){
        if(petReady())new PetCenter(this,dog,funds).show();
    }
    void changeDog(FamilyDog expected,FamilyDog.Action action,FamilyDog draft){
        if(!petReady())return;
        FamilyDog next=FamilyDog.apply(dog,expected,action,draft,funds);
        if(next==null){notice("Please check your dog and available funds");return;}
        dog=next;funds-=FamilyDog.cost(action);
        if(action==FamilyDog.Action.PLAY){
            fun=clamp100(fun+dog.funGain());social=clamp100(social+dog.socialGain());
            advanceTime(FamilyDog.PLAY_MINUTES);
        }
        updateDetails();saveLife();
        switch(action){
            case ADOPT: case CREATE: notice("Welcome to the family, "+dog.name+"!");break;
            case EDIT: notice("Saved changes to "+dog.name);break;
            case FEED: notice(dog.name+" is full");break;
            case PLAY: notice("Played with "+dog.name+" · "+dog.needs());break;
        }
    }
    boolean atFetchPark(){
        return !starting&&!inInterior&&atSelected()&&selectedLot()==16&&
            travelRoute==null&&outdoorRoute==null&&resumed&&!replacingLife;
    }
    boolean canFetchDog(FamilyDog expected){
        return atFetchPark()&&dog!=null&&dog==expected&&dog.canFetch(energy,food);
    }
    void startDogFetch(FamilyDog expected){
        if(!petReady()||!canFetchDog(expected)){notice("Visit a park with a rested, fed dog");return;}
        ActivityOpening.At offered=openingAt(VenueRules.ACTIVITY);
        if(offered==null)return;
        long challengeSeed=((long)seed<<32)^((long)lifeDay*1440+minute)^LifeRules.pack(lifeX,lifeY);
        new PetFetchDialog(this,expected,challengeSeed,outcome->finishDogFetch(offered,expected,outcome)).show();
    }
    private void finishDogFetch(ActivityOpening.At offered,FamilyDog expected,FetchRound.Outcome outcome){
        if(outcome==null||!petReady()||!canFetchDog(expected)||!offered.equals(openingAt(VenueRules.ACTIVITY))){
            notice("The park session is no longer available");return;
        }
        FamilyDog next=FamilyDog.fetch(dog,expected,outcome.hits(),energy,food);
        if(next==null)return;
        dog=next;energy-=FamilyDog.FETCH_ENERGY;food-=FamilyDog.FETCH_PLAYER_FOOD;
        fun=clamp100(fun+outcome.funGain()+(dog.trait==0?4:0));
        social=clamp100(social+dog.socialGain());
        skills[0]=Math.min(4400,skills[0]+outcome.playGain());
        skills[2]=Math.min(4400,skills[2]+8);
        advanceTime(FamilyDog.FETCH_MINUTES);sessions=LifeRules.credit(sessions,1);updateDetails();saveLife();
        notice(dog.name+" brought the ball back! "+outcome.hits()+"/3 targets · Play and Fitness improved");
    }
    private void showCharacterEditor(){
        final AvatarStyle[] draft={appearance};
        ScrollView scroll=new ScrollView(this);LinearLayout content=new LinearLayout(this);content.setOrientation(LinearLayout.VERTICAL);content.setPadding(dp(16),dp(8),dp(16),dp(8));scroll.addView(content);
        AvatarPreview preview=new AvatarPreview(this,draft[0]);content.addView(preview,new LinearLayout.LayoutParams(-1,dp(136)));
        EditText name=new EditText(this);name.setSingleLine(true);name.setHint("Character name");name.setContentDescription("Character name");name.setText(playerName);name.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(40)});content.addView(name,new LinearLayout.LayoutParams(-1,-2));
        for(int k=0;k<AvatarStyle.FIELDS.length;k++){
            final int field=k;LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);content.addView(row,new LinearLayout.LayoutParams(-1,-2));
            TextView label=new TextView(this);label.setText(AvatarStyle.FIELDS[k]);label.setTextSize(13);row.addView(label,new LinearLayout.LayoutParams(0,-2,1));
            Spinner choice=new Spinner(this);choice.setContentDescription(AvatarStyle.FIELDS[k]);
            ArrayAdapter<String> adapter=new ArrayAdapter<>(this,android.R.layout.simple_spinner_item,AvatarStyle.options(k));adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);choice.setAdapter(adapter);choice.setSelection(draft[0].choice(k));
            row.addView(choice,new LinearLayout.LayoutParams(0,dp(42),1));
            choice.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
                @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){draft[0]=draft[0].with(field,position);preview.appearance(draft[0]);}
                @Override public void onNothingSelected(AdapterView<?> parent){}
            });
        }
        Button petLink=new Button(this);petLink.setAllCaps(false);
        Runnable labelPet=()->petLink.setText(dog==null?"Pet Center · Adopt or create a dog":"Pet Center · "+dog.name);
        labelPet.run();
        petLink.setOnClickListener(v->{
            if(petReady())new PetCenter(this,dog,funds).show().setOnDismissListener(dialog->labelPet.run());
        });
        content.addView(petLink);
        AlertDialog editor=new AlertDialog.Builder(this).setTitle("Customize character").setView(scroll)
            .setPositiveButton("Save appearance",(dialog,which)->{
                appearance=draft[0];playerName=AvatarStyle.cleanName(name.getText().toString());world3d.appearance(appearance);interiorView.appearance(appearance);updateDetails();saveLife();notice("Appearance saved");
            }).setNegativeButton("Cancel",null).create();
        editor.getWindow().setSoftInputMode(android.view.WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN);editor.show();
    }
    private void buildHomePane(){
        homePane=new LinearLayout(this);homePane.setOrientation(LinearLayout.VERTICAL);homePane.setBackgroundColor(BG);
        roomCaption=new TextView(this);roomCaption.setTextColor(INK);roomCaption.setTextSize(13);
        roomCaption.setGravity(Gravity.CENTER);roomCaption.setPadding(dp(8),dp(5),dp(8),dp(4));LinearLayout roomHeading=new LinearLayout(this);
        roomHeading.setGravity(Gravity.CENTER_VERTICAL);homePane.addView(roomHeading);
        roomHeading.addView(roomCaption,new LinearLayout.LayoutParams(0,-2,1));
        Button topMusic=musicButton(roomHeading,"Music",this::showMusic);
        topMusic.setLayoutParams(new LinearLayout.LayoutParams(dp(77),dp(44)));
        interiorView=new InteriorView(this,new InteriorView.Listener(){
            @Override public void visitDog(){showPetCenter();}
            @Override public void arrived(int action,int cell){interiorArrived(action,cell);}
            @Override public void message(String message){notice(message);}
            @Override public void moveFurniture(int slot,int cell){relocateFurniture(slot,cell);}
            @Override public void talkResident(int key){if(interiorCurrent()&&interiorView.nearResident(key))showConversation(resident(key));}
            @Override public void peerMeeting(int first,int second){
                if(!starting&&!replacingLife&&interiorCurrent()&&!decorating
                    &&peerHistory.met(seed,first,second,lifeDay))saveLife();
            }
        });
        interiorView.appearance(appearance);homePane.addView(interiorView,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout row=new LinearLayout(this);deck.room.addView(row);
        LinearLayout row2=new LinearLayout(this);deck.room.addView(row2);
        for(int k=0;k<InteriorPlan.COUNT;k++){
            final int slot=k;roomButtons[k]=homeButton(k<3?row:row2,"",()->interiorView.use(slot));
        }
        exitRoomButton=homeButton(row2,"Exit home",interiorView::exit);
        stairsRow=new LinearLayout(this);deck.room.addView(stairsRow);
        downstairsButton=homeButton(stairsRow,"Downstairs",()->changeFloor(-1));
        upstairsButton=homeButton(stairsRow,"Upstairs",()->changeFloor(1));
        stairsRow.setVisibility(View.GONE);
        decorRow=new LinearLayout(this);deck.room.addView(decorRow);
        decorateButton=homeButton(decorRow,"Decorate home",()->setDecorating(!decorating));
        householdButton=homeButton(decorRow,"Household",this::showHousehold);
        careButton=homeButton(decorRow,"Home care",this::showHomeCare);
        homePetButton=homeButton(decorRow,"Pet Center",this::showPetCenter);
        nextSpotButton=homeButton(decorRow,"Next spot",this::nextFurnitureSpot);
        themeButton=homeButton(decorRow,"Room style",this::chooseRoomStyle);
        resetRoomButton=homeButton(decorRow,"Reset room",this::confirmRoomReset);
        decorRow.setVisibility(View.GONE);
        LifeDeck.skin(exitRoomButton,LifeDeck.TEAL,INK);
        pane.addView(homePane,new FrameLayout.LayoutParams(-1,-1));homePane.setVisibility(View.GONE);
    }
    private Button homeButton(LinearLayout row,String title,Runnable action){
        Button b=new Button(this);b.setAllCaps(false);b.setText(title);b.setTextSize(12);
        b.setMinWidth(0);b.setMinimumWidth(0);b.setPadding(0,0,0,0);
        LifeDeck.tile(row,b,LifeDeck.CARD);b.setOnClickListener(v->{if(inInterior)action.run();});return b;
    }
    private void enterHome(int saved){enterHome(saved,0);}
    private void enterHome(int saved,int floor){
        if(!atHome()||travelRoute!=null)return;
        BuildingPlan p=BuildingPlan.create(NativeWorld.interior(homeX,homeY),seed^LifeRules.pack(homeX,homeY),NativeWorld.storeys(homeX,homeY),false);
        if(p==null){notice("This home has no accessible interior yet");return;}
        openInterior(p,saved,floor);
    }
    private void enterSelected(){
        if(!atSelected()){notice("Travel to the selected building first");return;}
        if(atHome()){enterHome(-1);return;}
        if(!enterVenue(-1,-1,-1))notice("No public interior at this location");
    }
    private boolean enterVenue(int saved,int service,int expectedLot){return enterVenue(saved,service,expectedLot,0);}
    private boolean enterVenue(int saved,int service,int expectedLot,int floor){
        if(inInterior||travelRoute!=null||!atSelected()||atHome())return false;
        BuildingPlan p=BuildingPlan.create(NativeWorld.placeInterior(lifeX,lifeY),seed^LifeRules.pack(lifeX,lifeY),NativeWorld.storeys(lifeX,lifeY),true);
        if(p==null||(expectedLot>=0&&p.floor(0).lot!=expectedLot))return false;
        int serviceFloor=p.floorFor(service);if(service>=0&&serviceFloor<0)return false;
        openInterior(p,saved,floor);
        if(service>=0){
            int slot=interiorPlan.slotFor(service);
            if(slot>=0)interiorView.use(slot);else notice("Use the stairs to floor "+(serviceFloor+1)+" for "+VenueRules.label(interiorPlan.lot,service));
        }
        return true;
    }
    private boolean requestVenueService(int service){
        if(inInterior||!atSelected()||!VenueRules.has(selectedLot(),service))return false;
        if(!enterVenue(-1,service,-1))notice("This venue has no accessible station yet");
        return true;
    }
    private boolean interiorCurrent(){
        return inInterior&&interiorPlan!=null&&interiorX==lifeX&&interiorY==lifeY&&atSelected()&&(interiorPlan.commercial||atHome());
    }
    private boolean atService(int service){
        if(!interiorCurrent())return false;
        int slot=interiorPlan.slotFor(service);return !interiorView.busy()&&slot>=0&&interiorPlan.canUse(interiorView.cell(),slot);
    }
    private void openInterior(BuildingPlan p,int saved,int floor){
        selectedX=lifeX;selectedY=lifeY;interiorX=lifeX;interiorY=lifeY;buildingPlan=p;inInterior=true;
        homeDecor=p.floor(0).commercial?null:HomeDecor.create(p,seed,rentedKey(),savedDecor);
        if(homeDecor!=null)savedDecor=homeDecor.save();
        showFloor(p.restoreFloor(floor),floor==p.restoreFloor(floor)?saved:-1);
        showMode();updateDetails();saveLife();
    }
    private void showFloor(int floor,int saved){
        roomFloor=floor;InteriorPlan p=buildingPlan.floor(floor);interiorPlan=p;
        String name=p.commercial?NativeWorld.describe(lifeX,lifeY,weekday).split("\\n",2)[0]:"YOUR HOME";
        roomCaption.setText(name+" · Floor "+(floor+1)+"/"+buildingPlan.count());
        for(int k=0;k<roomButtons.length;k++){roomButtons[k].setText(p.labelAt(k));roomButtons[k].setVisibility(k<p.actionCount()?View.VISIBLE:View.GONE);}
        exitRoomButton.setText(p.commercial?"Exit building":"Exit home");exitRoomButton.setVisibility(floor==0?View.VISIBLE:View.GONE);
        stairsRow.setVisibility(buildingPlan.count()>1?View.VISIBLE:View.GONE);
        downstairsButton.setEnabled(floor>0);upstairsButton.setEnabled(floor+1<buildingPlan.count());
        interiorView.open(p,saved,buildingPlan.landing);interiorView.companion(p.commercial?null:dog);interiorView.setUpgrades(p.commercial?0:supplies.upgrades());
        decorating=false;interiorView.setTheme(homeDecor==null?0:homeDecor.theme(floor));refreshDecorControls();
    }
    private void refreshDecorControls(){
        if(interiorPlan==null)return;
        boolean home=homeDecor!=null&&!interiorPlan.commercial;
        decorRow.setVisibility(home?View.VISIBLE:View.GONE);
        decorateButton.setText(decorating?"Done decorating":"Decorate home");
        householdButton.setVisibility(home&&!decorating?View.VISIBLE:View.GONE);
        homePetButton.setVisibility(home&&!decorating?View.VISIBLE:View.GONE);
        careButton.setVisibility(home&&!decorating?View.VISIBLE:View.GONE);
        nextSpotButton.setVisibility(decorating?View.VISIBLE:View.GONE);
        themeButton.setVisibility(decorating?View.VISIBLE:View.GONE);
        resetRoomButton.setVisibility(decorating?View.VISIBLE:View.GONE);
        exitRoomButton.setVisibility(!decorating&&roomFloor==0?View.VISIBLE:View.GONE);
        stairsRow.setVisibility(!decorating&&buildingPlan.count()>1?View.VISIBLE:View.GONE);
        interiorView.setDecorating(decorating);updateIndoorResidents();
        hint.setText(decorating?"Select furniture, then tap an open tile or Next spot":interiorPlan.commercial?"Venue · walk to a service station":"Home · tap a floor tile or use furniture");
    }
    private void setDecorating(boolean enabled){
        if(!interiorCurrent()||homeDecor==null)return;
        if(enabled&&interiorView.busy()){notice("Finish walking before decorating");return;}
        decorating=enabled;refreshDecorControls();saveLife();
    }
    private boolean validRoommateResidence(int key){
        if(!Household.local(key,rentedKey())||NativeWorld.storeys(homeX,homeY)<2)return false;
        ResidentSchedule.Grid grid=residentGridAt(homeX,homeY,6);
        if(grid==null||!LifeRules.isHome(grid.lot(homeX,homeY))||!LifeRules.isHome(grid.lot(LifeRules.x(key),LifeRules.y(key))))return false;
        return LifeRules.validRoute(homeX,homeY,LifeRules.x(key),LifeRules.y(key),NativeWorld.route(homeX,homeY,LifeRules.x(key),LifeRules.y(key)));
    }
    private ResidentSchedule.Entry roommateLocation(){
        int key=household.member();if(key<0||!hasHome())return null;
        ResidentSchedule.Grid grid=residentGridAt(homeX,homeY,6);
        return grid==null?null:grid.locatedAt(seed,key,rentedKey(),weekday,minute);
    }
    private int roommateIntention(ResidentSchedule.Entry resident){
        int member=household.member();
        return HomeRoutineView.intention(care,resident,member,rentedKey(),minute,ResidentSchedule.trait(seed,member));
    }
    private String roommatePlanText(ResidentSchedule.Entry resident){
        int task=roommateIntention(resident);
        if(task==HomeRoutine.IDLE)return "";
        int trait=ResidentSchedule.trait(seed,household.member());
        return "\nNext: "+HomeRoutine.label(task)+"\nWhy: "+HomeRoutine.reason(task,trait,care.food(),care.energy(),care.dirt());
    }
    private void actionPose(int mode,int service){if(inInterior&&interiorView!=null)interiorView.playActivity(mode,service);}
    private void showHomeCare(){
        if(!interiorCurrent()||!atHome()||decorating||interiorView.busy()){notice("Finish your current action first");return;}
        String status="Cleanliness: "+(100-care.dirt())+"/100\n"+(care.restPenalty()>0?"A very untidy home reduces rest recovery by 5.":"Home comfort is normal.");
        if(household.member()>=0)status+="\n\n"+resident(household.member()).name+"\nEnergy "+care.energy()+"/100 · Food "+care.food()+"/100\nChores completed: "+care.chores()+" · Meals: "+care.meals()+"\nLast task: "+care.lastTask()+roommatePlanText(roommateLocation())+"\nRoommates manage their own meals and contribute to cleaning while at home.";
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle("Home care").setMessage(status).setNegativeButton("Close",null);
        if(care.dirt()>0)dialog.setPositiveButton("Clean home",(d,i)->{
            if(!interiorCurrent()||!atHome()||decorating||interiorView.busy())return;
            if(energy<6){notice("Rest before cleaning");return;}
            if(!care.clean()){notice("Home is already clean");return;}
            energy-=6;advanceTime(30);updateDetails();saveLife();actionPose(IndoorPose.CLEAN,-1);notice("Home cleaned");
        });
        dialog.show();
    }
    private void showHousehold(){
        if(!interiorCurrent()||!atHome()||decorating||interiorView.busy()){notice("Finish your current action first");return;}
        String pet=dog==null?"":"Family dog · "+dog.summary()+"\n"+dog.needs()+"\n";
        if(household.member()<0){
            String reason=buildingPlan.count()<2?"A shared home needs a second floor with another bed.":rentDebt>0?"Settle overdue rent before inviting someone.":"Invite a nearby friend with a relationship of at least 30."+(ownsHome?"":" A roommate contributes $4 toward the daily $12 rent.");
            new AlertDialog.Builder(this).setTitle("Household").setMessage((dog==null?"You live alone.\n":pet)+
                (ownsHome?"You own this home.\n\n":"Daily rent: $12\n\n")+reason)
                .setPositiveButton(buildingPlan.count()>=2&&rentDebt==0?"Invite roommate":"Close",(d,i)->{if(buildingPlan.count()>=2&&rentDebt==0)chooseRoommate();})
                .setNegativeButton("Cancel",null).show();return;
        }
        final int key=household.member();
        MobileContacts.Resident r=resident(key);
        ResidentSchedule.Entry e=roommateLocation();
        String[] phases={"At home","Working","Lunch","Leisure","Sleeping","Traveling"};
        String status=e==null?"Away":phases[e.phase];
        if(e!=null&&e.location!=rentedKey())status+=" · Block "+LifeRules.x(e.location)+", "+LifeRules.y(e.location);
        boolean together=e!=null&&e.phase==ResidentSchedule.HOME&&e.location==rentedKey()&&roomFloor==0;
        if(e!=null&&e.phase==ResidentSchedule.HOME&&e.location==rentedKey()&&roomFloor>0)status+=" · Downstairs";
        status+=roommatePlanText(e);
        new AlertDialog.Builder(this).setTitle("Household")
            .setMessage(r.name+" · "+MobileContacts.TRAITS[r.trait]+"\n"+status+"\nRelationship "+contacts.affinity(key)+"/100\n\n"+pet+
                (ownsHome?"You own this home.":"Rent: $8/day after roommate contribution."))
            .setPositiveButton(together?"Chat together":"Close",(d,i)->{if(together&&household.member()==key)showConversation(r);})
            .setNeutralButton("Move out",(d,i)->confirmRoommateDeparture(key)).setNegativeButton("Cancel",null).show();
    }
    private ActivityOpening.At roommateInvitationAt(){
        if(!resumed||replacingLife||travelRoute!=null||outdoorRoute!=null||!interiorCurrent()||!atHome()||
                decorating||interiorView.busy()||buildingPlan.count()<2||rentDebt!=0||household.member()>=0)return null;
        return new ActivityOpening.At(seed,generation,lifeDay,weekday,minute,rentedKey(),roomFloor,interiorView.cell());
    }
    private boolean invitationCurrent(ActivityOpening.At offered,int key){
        return offered!=null&&offered.equals(roommateInvitationAt())&&
            household.canInvite(key,rentedKey(),contacts.affinity(key),rentDebt,true)&&validRoommateResidence(key);
    }
    private int roommateInvitationMinute(int key,ResidentSchedule.Grid grid){
        return grid==null?-1:HomeCare.nextInvitationMinute(weekday,minute,new HomeCareSchedule(grid,seed,key,key));
    }
    private void chooseRoommate(){
        ActivityOpening.At offered=roommateInvitationAt();if(offered==null)return;
        ResidentSchedule.Grid grid=residentGridAt(homeX,homeY,6);
        if(grid==null){notice("Resident schedules are unavailable");return;}
        java.util.ArrayList<Integer> candidates=new java.util.ArrayList<>();
        java.util.ArrayList<String> labels=new java.util.ArrayList<>();
        for(int key:contacts.keys())if(household.canInvite(key,rentedKey(),contacts.affinity(key),rentDebt,true)&&validRoommateResidence(key)){
            int ready=roommateInvitationMinute(key,grid);
            candidates.add(key);labels.add(resident(key).name+" · "+contacts.affinity(key)+"/100\n"+
                (ready==minute?"Available now":ready<0?"Unavailable today":"Available at "+clock(ready)));
        }
        if(candidates.isEmpty()){notice("Build a relationship of 30 with a nearby resident first");return;}
        new AlertDialog.Builder(this).setTitle("Invite roommate").setItems(labels.toArray(new String[0]),(d,i)->
            showRoommateInvitation(offered,candidates.get(i))).setNegativeButton("Cancel",null).show();
    }
    private void showRoommateInvitation(ActivityOpening.At offered,int key){
        if(!invitationCurrent(offered,key)){notice("The invitation is no longer available");return;}
        int ready=roommateInvitationMinute(key,residentGridAt(homeX,homeY,6));
        String name=resident(key).name;
        String rent=ownsHome?"You own the home; no daily rent will be added.":"Daily rent changes from $12 to $8.";
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle("Invite "+name+" to move in")
            .setNegativeButton("Cancel",null);
        if(ready==minute){
            dialog.setMessage(name+" is available now. They will keep their identity and daily routines, but live at your address.\n\n"+rent)
                .setPositiveButton("Confirm move in",(d,i)->{
                    if(!invitationCurrent(offered,key)){notice("The invitation is no longer available");return;}
                    boolean free=roommateInvitationMinute(key,residentGridAt(homeX,homeY,6))==minute;
                    if(!household.invite(key,rentedKey(),contacts.affinity(key),rentDebt,true,free)){
                        notice("They are unavailable now, or the household is full");return;
                    }
                    care.resetMember();
                    if(meetup!=null&&meetup.contact==key)meetup=null;
                    residentRevision=-1;updateDetails();saveLife();notice(name+" accepted and moved in");
                });
        }else{
            int wait=Household.invitationWait(minute,ready);
            String status=ready<0?"They are not available again today. Try another day.":"They should be available at "+clock(ready)+".";
            dialog.setMessage(status+(wait>0?"\n\n"+waitPreview(wait)+"\n\nWaiting does not invite anyone. You can decide when they are free.":"\n\nCome back when they are free.")+"\n\n"+rent);
            if(wait>0)dialog.setPositiveButton("Wait",(d,i)->{
                if(!invitationCurrent(offered,key)||roommateInvitationMinute(key,residentGridAt(homeX,homeY,6))!=ready){
                    notice("The invitation window has changed");return;
                }
                commitWait(wait);
                ActivityOpening.At current=roommateInvitationAt();
                if(current!=null)showRoommateInvitation(current,key);
            });
        }
        dialog.show();
    }
    private void confirmRoommateDeparture(int key){
        new AlertDialog.Builder(this).setTitle("End shared household?").setMessage(resident(key).name+" will return to their original home."+
            (ownsHome?"":" Your daily rent returns to $12."))
            .setPositiveButton("Confirm move out",(d,i)->{
                if(!interiorCurrent()||!atHome()||household.member()!=key)return;
                household.clear();care.resetMember();residentRevision=-1;updateDetails();saveLife();notice("Household updated");
            }).setNegativeButton("Cancel",null).show();
    }
    private void saveDecor(){
        if(homeDecor==null)return;
        savedDecor=homeDecor.save();interiorView.setTheme(homeDecor.theme(roomFloor));interiorView.invalidate();saveLife();
    }
    private void relocateFurniture(int slot,int target){
        if(!decorating||!interiorCurrent()||homeDecor==null||interiorView.busy())return;
        if(homeDecor.move(roomFloor,slot,target,interiorView.cell())){saveDecor();notice("Furniture moved");}
        else notice("Keep the doorway, stairs, player and furniture routes clear");
    }
    private void nextFurnitureSpot(){
        if(!decorating||!interiorCurrent()||homeDecor==null)return;
        int slot=interiorView.selectedFurniture();
        if(slot<0){notice("Select furniture first");return;}
        if(homeDecor.nextSpot(roomFloor,slot,interiorView.cell())>=0){saveDecor();notice("Furniture moved");}
        else notice("No alternative clear position");
    }
    private void chooseRoomStyle(){
        if(!decorating||!interiorCurrent()||homeDecor==null)return;
        final HomeDecor target=homeDecor;final int floor=roomFloor;
        new AlertDialog.Builder(this).setTitle("Room style").setSingleChoiceItems(HomeDecor.THEMES,target.theme(floor),(dialog,which)->{
            if(decorating&&homeDecor==target&&roomFloor==floor&&target.setTheme(floor,which))saveDecor();
            dialog.dismiss();
        }).setNegativeButton("Cancel",null).show();
    }
    private void confirmRoomReset(){
        if(!decorating||!interiorCurrent()||homeDecor==null)return;
        final HomeDecor target=homeDecor;final int floor=roomFloor;
        new AlertDialog.Builder(this).setTitle("Reset this floor?").setMessage("Restore the original furniture positions and room colors on this floor only.")
            .setPositiveButton("Reset",(dialog,which)->{
                if(!decorating||homeDecor!=target||roomFloor!=floor)return;
                if(target.reset(floor,interiorView.cell())){saveDecor();notice("Room restored");}
                else notice("Move your character clear of the original furniture first");
            }).setNegativeButton("Cancel",null).show();
    }
    private void changeFloor(int direction){
        if(decorating||!interiorCurrent()||buildingPlan==null||buildingPlan.floor(roomFloor+direction)==null)return;
        interiorView.climb(direction);
    }
    private void leaveHome(){
        if(!inInterior||roomFloor!=0)return;
        inInterior=false;decorating=false;interiorView.close();interiorPlan=null;buildingPlan=null;homeDecor=null;roomFloor=-1;interiorX=interiorY=-1;
        cx=lifeX;cy=lifeY;selectedX=lifeX;selectedY=lifeY;
        showMode();refresh();saveLife();
    }
    private ActivityOpening.At projectAt(){
        return atHome()&&inInterior?openingAt(InteriorPlan.HOBBY):null;
    }
    private boolean projectCurrent(ActivityOpening.At offered){
        return offered!=null&&offered.equals(projectAt());
    }
    private String projectShareBlock(HomeRoutine.Project project,int key){
        if(key<0||household.member()!=key)return "No roommate in your household.";
        if(roomFloor!=0)return "Use the shared downstairs hobby station to play together.";
        if(!care.canShareProject(project,minute,ResidentSchedule.trait(seed,key)))
            return "Your roommate needs a meal or a rest first.";
        ResidentSchedule.Grid grid=residentGridAt(homeX,homeY,6);
        if(grid==null||!HomeRoutine.projectWindow(weekday,minute,project,new HomeCareSchedule(grid,seed,key,rentedKey())))
            return "Your roommate is not free at home for the whole activity.";
        if(!contacts.conversationBudget(key,lifeDay,minute,false).ready())
            return "Your roommate needs a break from social activities.";
        return null;
    }
    private void showHomeProjects(){
        ActivityOpening.At offered=projectAt();if(offered==null)return;
        HomeRoutine.Project[] projects=HomeRoutine.Project.values();
        String[] labels=new String[projects.length];
        // A short, stable label fits narrow displays. All costs, rewards and
        // duration remain in the individual activity confirmation.
        for(int i=0;i<projects.length;i++)labels[i]=projects[i].label;
        new AlertDialog.Builder(this).setTitle("Hobby desk").setItems(labels,(d,i)->{
            if(projectCurrent(offered))showProjectChoice(offered,projects[i]);
        }).setNegativeButton("Cancel",null).show();
    }
    private void showProjectChoice(ActivityOpening.At offered,HomeRoutine.Project project){
        if(!projectCurrent(offered))return;
        int key=household.member();
        String block=projectShareBlock(project,key);
        String message=project.minutes+" minutes · "+SKILL_NAMES[project.skill]+" +"+project.gain+
            "\nEnergy −"+project.energy+" · Food −"+project.food+" · Fun +"+project.fun+
            "\nNo cash or groceries required. Normal time-based needs still apply.";
        if(project==HomeRoutine.Project.PUZZLES)message+="\nSolve a nine-tile puzzle in seven moves or fewer for extra Logic and Fun.";
        if(project==HomeRoutine.Project.GAMES)message+="\nPlay three-in-a-row against a practice opponent or your roommate. A win adds 10 Play and 6 Fun; a draw adds 6 Play and 3 Fun. The opponent improves as your Play skill grows.";
        if(key>=0){
            if(block==null){
                MobileContacts.Resident partner=resident(key);
                int gain=Math.min(100-contacts.affinity(key),MobileContacts.projectGain(partner,project.topic));
                message+="\n\nTogether with "+partner.name+": extra Fun +"+HomeRoutine.PROJECT_SHARED_FUN+
                    " · Social +"+HomeRoutine.PROJECT_SHARED_SOCIAL+" · Relationship +"+gain+
                    ". Both residents spend energy and food.";
            }else message+="\n\nTogether: "+block;
        }
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle(project.label).setMessage(message)
            .setNegativeButton("Cancel",null);
        if(project.playerReady(energy,food)){
            dialog.setPositiveButton("Do alone",(d,i)->startHomeProject(offered,project,-1));
            if(block==null)dialog.setNeutralButton("Do together",(d,i)->startHomeProject(offered,project,key));
        }else dialog.setMessage(message+"\n\nEat or rest before starting.");
        dialog.show();
    }
    private void startHomeProject(ActivityOpening.At offered,HomeRoutine.Project project,int key){
        if(!projectCurrent(offered)){notice("The hobby station has changed");return;}
        if(!project.playerReady(energy,food)){notice("Eat or rest before starting");return;}
        if(key>=0){
            String block=projectShareBlock(project,key);
            if(block!=null){notice(block);return;}
        }
        if(project==HomeRoutine.Project.PUZZLES)showHomePuzzle(offered,project,key);
        else if(project==HomeRoutine.Project.GAMES)showHomeTabletop(offered,project,key);
        else performHomeProject(offered,project,key,null);
    }
    private void showHomeTabletop(ActivityOpening.At offered,HomeRoutine.Project project,int key){
        long gameSeed=((long)seed<<32)^((long)lifeDay*1440+minute)^((long)rentedKey()<<9)^key;
        HomeTabletop game=new HomeTabletop(gameSeed,skills[0]);
        String partner=key<0?"Practice opponent":resident(key).name;
        LinearLayout panel=new LinearLayout(this);panel.setOrientation(LinearLayout.VERTICAL);
        panel.setPadding(dp(20),dp(8),dp(20),dp(8));
        TextView status=new TextView(this);status.setTextSize(16);panel.addView(status);
        TextView help=new TextView(this);help.setTextSize(13);
        help.setText("You are X. Make a row, column or diagonal before "+partner+" (O). Cancel without changing your life.");
        panel.addView(help);
        Button[] cells=new Button[9];
        for(int y=0;y<3;y++){
            LinearLayout row=new LinearLayout(this);
            for(int x=0;x<3;x++){
                Button cell=new Button(this);cell.setAllCaps(false);cell.setTextSize(25);cell.setMinWidth(0);cell.setMinimumWidth(0);
                LinearLayout.LayoutParams size=new LinearLayout.LayoutParams(0,dp(56),1);size.setMargins(dp(2),dp(2),dp(2),dp(2));
                row.addView(cell,size);cells[y*3+x]=cell;
            }
            panel.addView(row,new LinearLayout.LayoutParams(-1,-2));
        }
        ScrollView scroll=new ScrollView(this);scroll.addView(panel);
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Three in a row").setView(scroll)
            .setNegativeButton("Cancel",null).setPositiveButton("Finish",(d,i)->{
                HomeTabletop.Outcome result=game.claim();
                if(result!=null)completeHomeProject(offered,project,key,result.skillBonus(),result.funBonus(),
                    result.result()==HomeTabletop.WIN?" · You won!":result.result()==HomeTabletop.DRAW?" · Draw":" · Practice complete");
            }).create();
        dialog.show();
        Runnable redraw=()->{
            boolean done=game.finished();
            for(int i=0;i<9;i++){
                int mark=game.cell(i);Button cell=cells[i];
                String label=mark==HomeTabletop.PLAYER?"X":mark==HomeTabletop.OPPONENT?"O":"";
                cell.setText(label);
                cell.setContentDescription("Square "+(i+1)+": "+(label.isEmpty()?"empty":label));
                cell.setEnabled(!done&&mark==HomeTabletop.EMPTY);
                cell.setTextColor(mark==HomeTabletop.PLAYER?0xff153c34:mark==HomeTabletop.OPPONENT?0xff3a2846:0xffedf4fa);
                cell.setBackgroundTintList(ColorStateList.valueOf(mark==HomeTabletop.PLAYER?0xffbce5c9:mark==HomeTabletop.OPPONENT?
                    (game.lastOpponent()==i?0xfff1cc87:0xffcfc4e0):0xff344b5c));
            }
            status.setText(done?(game.result()==HomeTabletop.WIN?"You won! +10 bonus Play":game.result()==HomeTabletop.DRAW?
                "Draw! +6 bonus Play":partner+" won. You still earn practice."): "Your turn · "+partner+" plays O");
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setEnabled(done);
        };
        for(int i=0;i<9;i++){final int square=i;cells[i].setOnClickListener(v->{if(game.play(square))redraw.run();});}
        redraw.run();
    }
    private void showHomePuzzle(ActivityOpening.At offered,HomeRoutine.Project project,int key){
        long puzzleSeed=((long)seed<<32)^((long)lifeDay*1440+minute)^((long)rentedKey()<<9);
        HomePuzzle puzzle=new HomePuzzle(puzzleSeed,skills[1]);
        LinearLayout panel=new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);panel.setPadding(dp(20),dp(8),dp(20),dp(8));
        TextView status=new TextView(this);status.setTextSize(15);
        panel.addView(status,new LinearLayout.LayoutParams(-1,-2));
        Button[] tiles=new Button[HomePuzzle.CELLS];
        for(int y=0;y<HomePuzzle.SIDE;y++){
            LinearLayout row=new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            for(int x=0;x<HomePuzzle.SIDE;x++){
                Button tile=new Button(this);
                tile.setAllCaps(false);tile.setMinWidth(0);tile.setMinimumWidth(0);
                LinearLayout.LayoutParams size=new LinearLayout.LayoutParams(0,dp(56),1);
                size.setMargins(dp(2),dp(2),dp(2),dp(2));
                row.addView(tile,size);tiles[y*HomePuzzle.SIDE+x]=tile;
            }
            panel.addView(row,new LinearLayout.LayoutParams(-1,-2));
        }
        TextView instructions=new TextView(this);
        instructions.setText("Tap a tile to flip it and its four neighbors. Turn every tile off. Finishing a round earns practice; solving earns a bonus. Cancel to leave without costs or rewards.");
        instructions.setTextSize(13);panel.addView(instructions);
        String[] hintNote={""};
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(false);
        scroll.addView(panel,new ScrollView.LayoutParams(-1,-2));
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Lights out puzzle")
            .setView(scroll).setNegativeButton("Cancel",null).setNeutralButton("Hint",null)
            .setPositiveButton("Finish",(d,i)->{
                HomePuzzle.Outcome outcome=puzzle.claim();
                if(outcome!=null)performHomeProject(offered,project,key,outcome);
            }).create();
        dialog.show();
        Runnable refreshPuzzle=()->{
            int board=puzzle.board();
            for(int cell=0;cell<tiles.length;cell++){
                boolean on=(board&(1<<cell))!=0;
                Button tile=tiles[cell];tile.setText(on?"On":"Off");
                tile.setTextColor(on?0xff192531:0xffedf4fa);
                tile.setBackgroundTintList(ColorStateList.valueOf(on?0xffffd166:0xff344b5c));
                tile.setContentDescription("Tile "+(cell+1)+": "+(on?"on":"off"));
                tile.setEnabled(!puzzle.finished());
            }
            String state=puzzle.solved()?"Solved! Finish to collect the Logic bonus.":
                puzzle.finished()?"Round over. Finish to collect practice experience.":"Switch all nine tiles off.";
            status.setText(state+"\nMoves: "+puzzle.moves()+" / "+HomePuzzle.MOVE_LIMIT+
                (hintNote[0].isEmpty()?"":"\n"+hintNote[0]));
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setEnabled(puzzle.finished());
            dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setEnabled(puzzle.canHint());
        };
        for(int cell=0;cell<tiles.length;cell++){
            final int target=cell;
            tiles[cell].setOnClickListener(v->{
                if(puzzle.press(target)){hintNote[0]="";refreshPuzzle.run();}
            });
        }
        dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(v->{
            int cell=puzzle.hint();
            if(cell>=0){hintNote[0]="Try tile "+(cell+1)+" (row "+(cell/3+1)+", column "+(cell%3+1)+").";refreshPuzzle.run();}
        });
        refreshPuzzle.run();
    }
    private void performHomeProject(ActivityOpening.At offered,HomeRoutine.Project project,int key,HomePuzzle.Outcome outcome){
        if(project==HomeRoutine.Project.GAMES||(project==HomeRoutine.Project.PUZZLES)!=(outcome!=null))return;
        completeHomeProject(offered,project,key,outcome==null?0:outcome.skillBonus(),outcome==null?0:outcome.funBonus(),
            outcome!=null&&outcome.solved()?" · Puzzle solved!":"");
    }
    private void completeHomeProject(ActivityOpening.At offered,HomeRoutine.Project project,int key,int skillBonus,int funBonus,String note){
        if(!projectCurrent(offered)){notice("The hobby station has changed");return;}
        if(!project.playerReady(energy,food)){notice("Eat or rest before starting");return;}
        boolean shared=key>=0;
        if(shared){
            String block=projectShareBlock(project,key);
            if(block!=null){notice(block);return;}
            // All guards above are read-only and run on the Activity thread.
            // The budget and care debit cannot race with another action.
            int gain=contacts.sharedProject(resident(key),project.topic,lifeDay,minute);
            if(gain<=0){notice("Your roommate is unavailable");return;}
            care.spendProject(project,minute,ResidentSchedule.trait(seed,key));
            social=clamp100(social+HomeRoutine.PROJECT_SHARED_SOCIAL);
        }
        energy-=project.energy;food=clamp100(food-project.food);
        fun=clamp100(fun+project.fun+(shared?HomeRoutine.PROJECT_SHARED_FUN:0)+funBonus);
        skills[project.skill]=Math.min(4400,skills[project.skill]+project.gain+skillBonus);
        advanceTime(project.minutes);updateDetails();saveLife();
        actionPose(project==HomeRoutine.Project.PUZZLES?IndoorPose.READ:IndoorPose.WORK,InteriorPlan.HOBBY);
        notice(SKILL_NAMES[project.skill]+" improved"+(shared?" with "+resident(key).name:"")+note);
    }
    private void interiorArrived(int action,int cell){
        if(decorating||!interiorCurrent())return;
        if(action==InteriorView.UP||action==InteriorView.DOWN){
            int direction=action==InteriorView.UP?1:-1;
            if(buildingPlan!=null&&buildingPlan.canChange(roomFloor,cell,direction)){
                showFloor(roomFloor+direction,buildingPlan.landing);advanceTime(2);updateDetails();saveLife();
            }
            return;
        }
        if(action==InteriorView.EXIT){if(roomFloor==0&&cell==interiorPlan.entry)leaveHome();return;}
        if(action==InteriorView.WALK){saveLife();return;}
        if(!interiorPlan.canUse(cell,action))return;
        switch(interiorPlan.actionAt(action)){
            case VenueRules.WORK:workShift();break;
            case VenueRules.MEAL:eatMeal();break;
            case VenueRules.ACTIVITY:showActivities();break;
            case VenueRules.MEET:showLocals();break;
            case VenueRules.WAIT:rest();break;
            case InteriorPlan.BED:sleepAtHome();break;
            case InteriorPlan.KITCHEN:eatMeal();break;
            case InteriorPlan.HOBBY:showHomeProjects();break;
            case BuildingPlan.STUDY:
                if(!atHome()||energy<6){notice("Rest before studying");break;}
                energy-=6;food=clamp100(food-3);skills[1]=Math.min(4400,skills[1]+22);advanceTime(45);updateDetails();actionPose(IndoorPose.READ,BuildingPlan.STUDY);notice("Logic improved");break;
            case BuildingPlan.FITNESS:
                if(!atHome()||energy<12||food<8){notice("Eat and rest before exercising");break;}
                energy-=12;food=clamp100(food-8);fun=clamp100(fun+8);skills[2]=Math.min(4400,skills[2]+24);advanceTime(45);updateDetails();actionPose(IndoorPose.EXERCISE,BuildingPlan.FITNESS);notice("Fitness improved");break;
            case InteriorPlan.PHONE:showPhone();break;
            case InteriorPlan.SOFA:rest();break;
            default:break;
        }
        saveLife();
    }
    @Override public void onBackPressed(){
        if(starting){super.onBackPressed();return;}
        if(travelRoute!=null){cancelTravel(true);return;}
        if(deck.goBack())return;
        if(walkMode){endWalkMode(true);return;}
        if(inInterior){if(decorating){setDecorating(false);return;}if(interiorView.busy()){interiorView.cancel();saveLife();}else if(roomFloor>0)changeFloor(-1);else interiorView.exit();return;}
        pauseMenu();
    }
    private MobileContacts.Resident resident(int key){return new MobileContacts.Resident(seed,key);}
    private ResidentSchedule.Grid residentGridAt(int x,int y,int margin){
        if(residentGridSeed!=seed||residentGridGeneration!=generation){
            residentGrid=residentGridPrevious=null;
            residentGridSeed=seed;residentGridGeneration=generation;
        }
        if(residentGrid!=null&&residentGrid.covers(x,y,margin))return residentGrid;
        // Care and street refreshes can alternate between distant neighborhoods.
        // Keep two UI-thread-owned grids and their lazy resident plans.
        if(residentGridPrevious!=null&&residentGridPrevious.covers(x,y,margin)){
            ResidentSchedule.Grid previous=residentGrid;
            residentGrid=residentGridPrevious;residentGridPrevious=previous;
            return residentGrid;
        }
        final int r=10,X=Math.max(r,Math.min(1023-r,x)),Y=Math.max(r,Math.min(1023-r,y));
        ResidentSchedule.Grid next=ResidentSchedule.Grid.create(X,Y,r,NativeWorld.tiles(X,Y,r));
        if(next!=null){residentGridPrevious=residentGrid;residentGrid=next;}
        return next;
    }
    private int[] streetResidents(int x,int y){
        ResidentSchedule.Grid grid=residentGridAt(x,y,8);
        return grid==null?new int[0]:grid.streetActors(seed,x,y,3,weekday,minute,rentedKey(),household.member(),16);
    }
    private void updateStreetResidents(){
        if(!in3d||inInterior||!currentScene())return;
        int bucket=minute/6,home=rentedKey(),roommate=household.member();
        if(residentRevision==meshRevision&&residentDay==weekday&&residentTime==bucket&&residentHome==home&&residentRoommate==roommate)return;
        int[] people=streetResidents(meshX,meshY);
        world3d.residents(people,meshRevision);
        residentRevision=meshRevision;residentDay=weekday;residentTime=bucket;residentHome=home;residentRoommate=roommate;
    }
    private int householdRole(int intention){
        if(intention!=HomeRoutine.IDLE)return HomeRoutineView.service(intention);
        if((minute>=420&&minute<480)||(minute>=1020&&minute<1140))return InteriorPlan.KITCHEN;
        if(minute>=1140||minute<540)return InteriorPlan.SOFA;
        return InteriorPlan.HOBBY;
    }
    private void updateIndoorResidents(){
        if(!inInterior||interiorPlan==null||interiorView==null||!interiorView.canRefreshPeople())return;
        if(decorating){interiorView.setPeople(seed,new int[0],new int[0]);return;}
        LocalResidents locals=localEntries();
        java.util.List<ResidentSchedule.Entry> people=locals.entries();
        int[] keys=new int[people.size()],roles=new int[people.size()],intentions=new int[people.size()];
        boolean activity=interiorPlan.slotFor(VenueRules.ACTIVITY)>=0;
        LocalResidents.SocialPair pair=locals.socialPair(seed,lifeDay,minute,interiorPlan.commercial&&interiorPlan.slotFor(VenueRules.MEET)>=0,peerHistory);
        int sharedService=LocalResidents.sharedService(pair,peerHistory,seed,lifeDay,minute,interiorPlan,buildingPlan==null?-1:buildingPlan.landing);
        for(int i=0;i<keys.length;i++){
            ResidentSchedule.Entry person=people.get(i);keys[i]=person.home;
            intentions[i]=interiorPlan.commercial?HomeRoutine.IDLE:roommateIntention(person);
            roles[i]=interiorPlan.commercial?(pair!=null&&pair.partner(person.home)>=0?sharedService:locals.venueRole(person,activity)):householdRole(intentions[i]);
        }
        interiorView.setPeople(seed,keys,roles,intentions,locals.priority(),
                pair==null?-1:pair.first(),pair==null?-1:pair.second());
    }
    private java.util.ArrayList<ResidentSchedule.Entry> venueEntries(){
        int lot=selectedLot();
        if(!atSelected()||!(MobileContacts.isSocialLot(lot)||LifeRules.isWork(lot)))return new java.util.ArrayList<>();
        ResidentSchedule.Grid grid=residentGridAt(lifeX,lifeY,6);
        return grid==null?new java.util.ArrayList<>():grid.snapshot(seed,lifeX,lifeY,0,weekday,minute,rentedKey(),household.member());
    }
    private LocalResidents localEntries(){
        int place=LifeRules.pack(lifeX,lifeY);
        return LocalResidents.select(venueEntries(),place,meetup,lifeDay,minute,buildingPlan,inInterior?roomFloor:-1);
    }
    private void showLocals(){
        if(!atSelected()){notice("Travel to this lot to meet people");return;}
        if(atHome()){showPhone();return;}
        if(requestVenueService(VenueRules.MEET))return;
        if(inInterior&&!atService(VenueRules.MEET))return;
        LocalResidents locals=localEntries();
        java.util.ArrayList<MobileContacts.Resident> people=new java.util.ArrayList<>();
        for(ResidentSchedule.Entry e:locals.menu())people.add(resident(e.home));
        if(people.isEmpty()){notice("Nobody is here right now. Try a nearby workplace during the day, food venue at lunch or park in the evening.");return;}
        LocalResidents.SocialPair pair=locals.socialPair(seed,lifeDay,minute,!inInterior||interiorPlan.slotFor(VenueRules.MEET)>=0,peerHistory);
        int sharedService=LocalResidents.sharedService(pair,peerHistory,seed,lifeDay,minute,inInterior?interiorPlan:null,buildingPlan==null?-1:buildingPlan.landing);
        String[] labels=new String[people.size()];
        for(int i=0;i<labels.length;i++){
            MobileContacts.Resident r=people.get(i);
            int partner=pair==null?-1:pair.partner(r.key);
            labels[i]=r.name+" · "+MobileContacts.TRAITS[r.trait]+" · relationship "+contacts.affinity(r.key)
                +(partner>=0?" · "+LocalResidents.peerActivity(sharedService)+" with "+resident(partner).name:"");
        }
        new AlertDialog.Builder(this).setTitle("People here").setItems(labels,(d,i)->showConversation(people.get(i)))
            .setNegativeButton("Close",null).show();
    }
    private int contactResidence(MobileContacts.Resident r){return r.key==household.member()?rentedKey():r.key;}
    private ResidentAgenda agendaAtResidence(MobileContacts.Resident r,int home){
        ResidentSchedule.Grid grid=Household.validKey(home)?residentGridAt(LifeRules.x(home),LifeRules.y(home),3):null;
        return new ResidentAgenda(grid,seed,r.key,home,lifeDay,weekday);
    }
    private ResidentAgenda residentAgenda(MobileContacts.Resident r){
        // The lease removes the original resident from the live roster. A roommate keeps their own identity.
        return agendaAtResidence(r,r.key==rentedKey()?-1:contactResidence(r));
    }
    private ResidentSchedule.Entry currentResident(MobileContacts.Resident r){
        return residentAgenda(r).at(lifeDay,minute);
    }
    private String agendaPlace(ResidentSchedule.Entry entry,int day){
        if(entry==null||(entry.phase!=ResidentSchedule.WORK&&entry.phase!=ResidentSchedule.LUNCH&&entry.phase!=ResidentSchedule.LEISURE))return null;
        return NativeWorld.describe(LifeRules.x(entry.location),LifeRules.y(entry.location),(weekday+day-lifeDay)%7).split(" \\| |\\n",2)[0];
    }
    private ContactReadiness.LocalAccess localConversationAccess(int key){
        boolean canUseMenu=!inInterior||!interiorPlan.commercial||atService(VenueRules.MEET);
        return localEntries().access(key,canUseMenu,inInterior&&interiorView.nearResident(key));
    }
    private ContactReadiness conversationReadiness(MobileContacts.Resident r,boolean phone){
        boolean home=atHome();
        // The phone still checks a known contact's schedule even when a lease hides their public itinerary.
        ResidentSchedule.Entry schedule=phone&&home?agendaAtResidence(r,contactResidence(r)).at(lifeDay,minute):null;
        ContactReadiness.LocalAccess local=phone?ContactReadiness.LocalAccess.ABSENT:localConversationAccess(r.key);
        return ContactReadiness.evaluate(phone,home,local,schedule,contacts.conversationBudget(r.key,lifeDay,minute,phone),energy);
    }
    private String conversationStatus(ContactReadiness readiness){
        return switch(readiness.block()){
            case READY -> "Ready to talk.";
            case PHONE_FROM_HOME -> "Return home to call a contact.";
            case ABSENT -> "They aren't here right now.";
            case APPROACH_RESIDENT -> "Approach them or use the Meet locals station.";
            case SLEEPING -> "They're sleeping right now.";
            case COMMUTING -> "They're on their way somewhere.";
            case WORKING -> "They're at work right now.";
            case LOW_ENERGY -> "Rest before talking.";
            case CONTACT_BUDGET -> switch(readiness.budget().status()){
                case COOLDOWN -> readiness.budget().minute()<0?"Conversation cooldown for the rest of today.":
                    "Conversation cooldown until "+clock(readiness.budget().minute())+".";
                case DAILY_LIMIT -> "Daily conversation limit reached.";
                case INVALID_CLOCK -> "The last conversation is dated after today.";
                case UNKNOWN_PHONE_CONTACT -> "Meet them in person before calling.";
                case BOOK_FULL -> "Contact book is full.";
                case READY, INVALID_INPUT -> "Conversation unavailable.";
            };
        };
    }
    private boolean checkConversationReady(MobileContacts.Resident r,boolean phone){
        ContactReadiness readiness=conversationReadiness(r,phone);
        if(readiness.ready())return true;
        notice(conversationStatus(readiness));
        return false;
    }
    private MeetupPlan appointmentHere(MobileContacts.Resident r){
        if(meetup==null||meetup.contact!=r.key)return null;
        return LocalResidents.readyAppointment(meetup,currentResident(r),LifeRules.pack(lifeX,lifeY),lifeDay,minute)?meetup:null;
    }
    private LocalResidents.MeetupAccess meetupAccess(MobileContacts.Resident r,MeetupPlan appointment){
        if(appointment!=meetup||!atSelected()||travelRoute!=null)return LocalResidents.MeetupAccess.UNAVAILABLE;
        return LocalResidents.meetupAccess(appointment,currentResident(r),LifeRules.pack(lifeX,lifeY),lifeDay,minute,selectedLot(),
            inInterior,atService(VenueRules.MEET),inInterior&&interiorView.nearResident(r.key));
    }
    private String meetupAccessStatus(LocalResidents.MeetupAccess access){
        return switch(access){
            case ENTER -> "Use the Meet locals station inside for this meetup.";
            case APPROACH -> "Approach your contact or use the Meet locals station for this meetup.";
            case UNAVAILABLE -> "This meetup contact is unavailable here right now.";
            case READY -> null;
        };
    }
    private boolean checkConversationReady(MobileContacts.Resident r,boolean phone,MeetupPlan appointment){
        if(appointment!=null){
            String status=meetupAccessStatus(meetupAccess(r,appointment));
            if(status!=null){notice(status);return false;}
        }
        return checkConversationReady(r,phone);
    }
    private void showConversation(MobileContacts.Resident r){openConversation(r,false,appointmentHere(r));}
    private ResidentDialogue residentDialogue(MobileContacts.Resident r,boolean phone){
        ResidentAgenda agenda=residentAgenda(r);
        ResidentSchedule.Entry current=agenda.at(lifeDay,minute);
        ResidentAgenda.Point next=agenda.next(lifeDay,minute);
        String plan=ResidentAgendaText.followUp(next,lifeDay,next==null?null:agendaPlace(next.entry(),next.day()));
        return new ResidentDialogue(r.trait,r.favorite,contacts.affinity(r.key),current==null?-1:current.phase,agendaPlace(current,lifeDay),
            contacts.lastTopic(r.key),phone,HomeRoutineView.dialogue(roommateIntention(current)),plan);
    }
    private void openConversation(MobileContacts.Resident r,boolean phone,MeetupPlan appointment){
        if(!checkConversationReady(r,phone,appointment))return;
        ResidentDialogue flow=residentDialogue(r,phone);
        final int startedDay=lifeDay,startedMinute=minute;
        String title=r.name+" · "+MobileContacts.TRAITS[r.trait];
        new AlertDialog.Builder(this).setTitle(title).setItems(ResidentDialogue.TOPICS,(d,topic)->{
            if(lifeDay!=startedDay||minute!=startedMinute){notice("The conversation has ended");return;}
            if(!checkConversationReady(r,phone,appointment))return;
            int mutual=!phone&&topic==0?peerHistory.mutualContact(seed,r.key,contacts):-1;
            String reply=flow.reply(topic,mutual<0?null:resident(mutual).name);
            new AlertDialog.Builder(this).setTitle(r.name+": "+reply).setItems(flow.followUps(topic),(q,reaction)->{
                if(lifeDay!=startedDay||minute!=startedMinute){notice("The conversation has ended");return;}
                finishDialogue(r,topic,reaction,phone,flow,appointment);
            }).setNegativeButton("Change topic",(q,k)->openConversation(r,phone,appointment)).show();
        }).setCustomTitle(conversationHeader(title,flow.greeting())).setNegativeButton("Goodbye",null).show();
    }
    private View conversationHeader(String title,String message){
        LinearLayout header=new LinearLayout(this);header.setOrientation(LinearLayout.VERTICAL);header.setPadding(dp(20),dp(16),dp(20),dp(8));
        TextView name=new TextView(this);name.setText(title);name.setTextSize(18);header.addView(name);
        TextView greeting=new TextView(this);greeting.setText(message);greeting.setTextSize(14);greeting.setPadding(0,dp(8),0,0);header.addView(greeting);
        return header;
    }
    private void showContactList(){
        int[] keys=contacts.keys();if(keys.length==0){notice("Meet someone in the neighborhood to add a contact");return;}
        String[] labels=new String[keys.length];
        for(int i=0;i<keys.length;i++){MobileContacts.Resident r=resident(keys[i]);labels[i]=r.name+" · "+MobileContacts.TRAITS[r.trait]+" · "+contacts.affinity(r.key)+"/100";}
        AlertDialog.Builder list=new AlertDialog.Builder(this).setTitle("Your contacts").setItems(labels,(d,i)->showContactActions(resident(keys[i])))
            .setNegativeButton("Close",null);
        if(meetup!=null)list.setNeutralButton("Meetup plan",(d,i)->showMeetup());
        list.show();
    }
    private int lotAtKey(int key){
        if(!Household.validKey(key))return -1;
        int x=LifeRules.x(key),y=LifeRules.y(key);
        ResidentSchedule.Grid grid=residentGridAt(x,y,0);
        return grid==null?-1:grid.lot(x,y);
    }
    private void showContactActions(MobileContacts.Resident r){
        boolean phone=atHome()&&r.key!=household.member();
        ContactReadiness readiness=conversationReadiness(r,phone);
        MeetupPlan appointment=phone?null:appointmentHere(r);
        LocalResidents.MeetupAccess access=appointment==null?LocalResidents.MeetupAccess.READY:meetupAccess(r,appointment);
        ResidentAgenda agenda=residentAgenda(r);
        ResidentSchedule.Entry current=agenda.at(lifeDay,minute);
        ResidentAgenda.Point next=agenda.next(lifeDay,minute);
        String message=(phone?"Phone call":"Local conversation")+"\n"+conversationStatus(readiness);
        String meetupStatus=meetupAccessStatus(access);
        if(meetupStatus!=null)message+="\n"+meetupStatus;
        message+="\n\n"+ResidentAgendaText.current(current,agendaPlace(current,lifeDay))+"\n"+
            ResidentAgendaText.next(next,lifeDay,next==null?null:agendaPlace(next.entry(),next.day()));
        ResidentAgenda.Point call=null;
        if(r.key!=household.member()){
            call=nextCall(r,agenda);
            message+="\n"+ResidentAgendaText.call(call,lifeDay);
        }
        AlertDialog.Builder actions=new AlertDialog.Builder(this).setTitle(r.name+" · "+contacts.affinity(r.key)+"/100")
            .setMessage(message)
            .setPositiveButton(phone?"Call now":"Talk here",(d,i)->talkFromContacts(r,phone,appointment))
            .setNeutralButton("Arrange a meetup",(d,i)->arrangeMeetup(r))
            .setNegativeButton("Back",(d,i)->showContactList());
        ActivityOpening.At offered=phone&&!readiness.ready()?phoneWaitAt(r):null;
        int elapsed=offered==null?0:ResidentAgenda.phoneWait(call,lifeDay,minute,energy,food,meetup);
        Button wait=null;
        if(elapsed>0){
            wait=new Button(this);
            wait.setText("Wait until "+clock(minute+elapsed));
            actions.setView(wait);
        }
        AlertDialog dialog=actions.show();
        if(wait!=null)wait.setOnClickListener(v->{
            dialog.dismiss();
            showPhoneWait(r,offered,elapsed);
        });
        dialog.getButton(AlertDialog.BUTTON_POSITIVE).setEnabled(readiness.ready()&&
            (access==LocalResidents.MeetupAccess.READY||access==LocalResidents.MeetupAccess.ENTER));
    }
    private ResidentAgenda.Point nextCall(MobileContacts.Resident r,ResidentAgenda agenda){
        return agenda.nextPhone(lifeDay,minute,(day,m)->contacts.conversationBudget(r.key,day,m,true).minute());
    }
    private ActivityOpening.At phoneWaitAt(MobileContacts.Resident r){
        if(!resumed||replacingLife||!atHome()||travelRoute!=null||outdoorRoute!=null||decorating||
                r.key==household.member()||r.key==rentedKey()||
                (inInterior&&(!interiorCurrent()||interiorView.busy())))return null;
        return new ActivityOpening.At(seed,generation,lifeDay,weekday,minute,rentedKey(),
                inInterior?roomFloor:-1,inInterior?interiorView.cell():OutdoorPath.pack(tileX,tileY));
    }
    private boolean phoneWaitCurrent(MobileContacts.Resident r,ActivityOpening.At offered,int elapsed){
        return offered.equals(phoneWaitAt(r))&&elapsed>0&&
            ResidentAgenda.phoneWait(nextCall(r,residentAgenda(r)),lifeDay,minute,energy,food,meetup)==elapsed;
    }
    private void showPhoneWait(MobileContacts.Resident r,ActivityOpening.At offered,int elapsed){
        if(!phoneWaitCurrent(r,offered,elapsed)){notice("The call time has changed");return;}
        new AlertDialog.Builder(this).setTitle("Wait for "+r.name)
            .setMessage(waitPreview(elapsed)+"\n\nYou can decide whether to call when they're free.")
            .setNegativeButton("Cancel",(d,i)->{if(offered.equals(phoneWaitAt(r)))showContactActions(r);})
            .setPositiveButton("Wait",(d,i)->{
                if(!phoneWaitCurrent(r,offered,elapsed)){notice("The call time has changed");return;}
                commitWait(elapsed);
                showContactActions(r);
            }).show();
    }
    private void talkFromContacts(MobileContacts.Resident r,boolean phone,MeetupPlan appointment){
        if(appointment!=null&&meetupAccess(r,appointment)==LocalResidents.MeetupAccess.ENTER){
            if(checkConversationReady(r,phone)&&!requestVenueService(VenueRules.MEET))notice("This venue has no accessible station yet");
            return;
        }
        openConversation(r,phone,appointment);
    }
    private static String clock(int t){return String.format(java.util.Locale.US,"%02d:%02d",t/60,t%60);}
    private int meetupConversationMinute(MeetupPlan plan){
        return plan.firstConversationMinute(lifeDay,minute,(day,m)->contacts.nextConversationMinute(plan.contact,day,m));
    }
    private int meetupWaitMinutes(){
        MeetupPlan plan=meetup;
        return plan==null?0:plan.waitMinutesAt(LifeRules.pack(lifeX,lifeY),lifeDay,minute,
            (day,m)->contacts.nextConversationMinute(plan.contact,day,m));
    }
    private String meetupDescription(MeetupPlan p){
        String place=NativeWorld.describe(LifeRules.x(p.place),LifeRules.y(p.place),weekday).split("\\n",2)[0];
        String date=p.day==lifeDay?"Today":p.day==lifeDay+1?"Tomorrow":"Day "+(p.day+1);
        int ready=meetupConversationMinute(p);
        return resident(p.contact).name+" · "+place+"\n"+date+", "+clock(p.start)+"–"+clock(p.start+MeetupPlan.ARRIVAL)+"\nBlock "+LifeRules.x(p.place)+", "+LifeRules.y(p.place)+
            (ready>p.start?"\nNext chance to chat: "+clock(ready):"");
    }
    private void arrangeMeetup(MobileContacts.Resident r){
        if(r.key==rentedKey()||r.key==household.member()){notice("Talk to your roommate at home");return;}
        if(contacts.affinity(r.key)<MeetupPlan.MIN_AFFINITY){notice("Build the relationship to 10 before arranging a meetup");return;}
        if(meetup!=null&&meetup.state(lifeDay,minute)!=MeetupPlan.MISSED){showMeetup();return;}
        int rx=LifeRules.x(r.key),ry=LifeRules.y(r.key),today=lifeDay,now=minute,world=seed,week=weekday;
        ResidentSchedule.Grid grid=residentGridAt(rx,ry,3);
        if(grid==null||!LifeRules.isHome(grid.lot(rx,ry))){notice("This resident's schedule is unavailable");return;}
        ResidentAgenda agenda=new ResidentAgenda(grid,world,r.key,r.key,today,week);
        MeetupPlan offer=MeetupPlan.find(r.key,contacts.affinity(r.key),today,now,agenda,
            key->grid.lot(LifeRules.x(key),LifeRules.y(key)),key->{
                int x=LifeRules.x(key),y=LifeRules.y(key);
                int[] route=NativeWorld.route(lifeX,lifeY,x,y);
                return LifeRules.validRoute(lifeX,lifeY,x,y,route)?LifeRules.travelMinutes(route.length):-1;
            },(day,m)->contacts.nextConversationMinute(r.key,day,m));
        if(offer==null){notice("No reachable conversation time today or tomorrow. Try another time.");return;}
        new AlertDialog.Builder(this).setTitle("Arrange a meetup").setMessage(meetupDescription(offer)+"\n\nTravel to this public lot and talk to your contact within the arrival window.")
            .setPositiveButton("Confirm meetup",(d,i)->{
                if(seed!=world||lifeDay!=today||minute!=now||contacts.affinity(r.key)<MeetupPlan.MIN_AFFINITY||
                    (meetup!=null&&meetup.state(lifeDay,minute)!=MeetupPlan.MISSED))return;
                if(meetupConversationMinute(offer)<0){notice("That conversation window is no longer available");return;}
                meetup=offer;updateDetails();saveLife();notice("Meetup arranged");
            }).setNegativeButton("Cancel",null).show();
    }
    private void showMeetup(){
        MeetupPlan p=meetup;if(p==null){notice("No meetup planned");return;}
        int state=p.state(lifeDay,minute);
        String status=state==MeetupPlan.MISSED?"Missed — arrange another meetup.":state==MeetupPlan.READY?"Meeting window is open. Talk to your contact at the venue.":"Upcoming — plan your travel.";
        int ready=meetupConversationMinute(p);
        if(state!=MeetupPlan.MISSED&&ready<0)status="They cannot chat during the remaining arrival window. Cancel this plan to arrange another meetup.";
        else if(state==MeetupPlan.READY&&ready>minute)status="They can chat at "+clock(ready)+". Use Wait at the venue to reach that time.";
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle("Meetup plan")
            .setMessage(meetupDescription(p)+"\n\n"+status)
            .setNegativeButton("Close",null).setNeutralButton("Cancel meetup",(d,i)->{
                if(meetup==p){meetup=null;updateDetails();saveLife();}
            });
        if(state!=MeetupPlan.MISSED)dialog.setPositiveButton("Locate venue",(d,i)->{
            if(meetup!=p)return;
            if(inInterior){notice("Leave the building before locating the venue");return;}
            int x=LifeRules.x(p.place),y=LifeRules.y(p.place);
            selectedX=x;selectedY=y;
            if(Math.abs(x-cx)>radius||Math.abs(y-cy)>radius){cx=x;cy=y;refresh();}else updateDetails();
            notice("Meetup venue selected — tap Travel here");
        });
        dialog.show();
    }
    private void showPhone(){
        if(!atHome()){notice("Return home to call a contact");return;}
        showContactList();
    }
    private void finishDialogue(MobileContacts.Resident r,int topic,int reaction,boolean phone,ResidentDialogue flow,MeetupPlan appointment){
        if(!checkConversationReady(r,phone,appointment))return;
        int gain=contacts.converse(r,topic,lifeDay,minute,phone,reaction,seed,peerHistory);
        if(gain<=0){notice("Conversation unavailable.");return;}
        social=clamp100(social+8+gain);fun=clamp100(fun+(gain>=8?5:1));energy-=ContactReadiness.ENERGY_COST;
        boolean completed=appointment!=null;
        if(completed){meetup=null;meetupsDone=LifeRules.credit(meetupsDone,1);}
        skills[6]=Math.min(4400,skills[6]+gain);advanceTime(30);updateDetails();saveLife();
        // The conversation advances the game clock. A day-plan follow-up
        // must observe any meal, recovery or departure that just happened.
        String closing=topic==6&&reaction==1?residentDialogue(r,phone).close(topic,reaction):flow.close(topic,reaction);
        new AlertDialog.Builder(this).setTitle(r.name).setMessage(closing+"\n\nRelationship: "+contacts.affinity(r.key)+"/100"+(completed?"\nMeetup completed!":""))
            .setPositiveButton("Goodbye",null).show();
    }

    private void sleepAtHome(){
        if(!atHome()){notice(hasHome()?"Travel home before sleeping":"Rent a home first");return;}
        advanceTime(supplies.sleepMinutes());energy=100;food=clamp100(food-12);homeNights=LifeRules.credit(homeNights,1);
        updateDetails();saveLife();actionPose(IndoorPose.REST,InteriorPlan.BED);notice("Well rested");
    }
    private void rest(){
        int recovery=atHome()?(atService(InteriorPlan.SOFA)?supplies.restEnergy():20)-care.restPenalty():12;
        advanceTime(60);energy=clamp100(energy+recovery);food=clamp100(food-3);
        updateDetails();saveLife();actionPose(IndoorPose.REST,atHome()?InteriorPlan.SOFA:VenueRules.WAIT);notice("Rested for one hour");
    }
    private String meetupWarning(int elapsed){
        if(meetup==null||!meetup.missedBy(lifeDay,minute,elapsed))return "";
        return "\n\nYou’ll miss your meetup. Meet "+resident(meetup.contact).name+" by "+clock(meetup.start+MeetupPlan.ARRIVAL)+
            (meetup.day>lifeDay?" tomorrow.":" today.");
    }
    private String waitPreview(int elapsed){
        int[] needs=LifeRules.waitNeeds(minute,elapsed,energy,food);
        int[] bill=household.rent(funds,rentDebt,(minute+elapsed)/1440,rentAccount());
        int cashPaid=funds-bill[0],funCost=fun-LifeRules.needAfterTime(fun,minute,elapsed,LifeRules.FUN_DECAY_MINUTES);
        int socialCost=social-LifeRules.needAfterTime(social,minute,elapsed,LifeRules.SOCIAL_DECAY_MINUTES);
        boolean showRentDue=bill[1]>0&&(cashPaid>0||bill[1]!=rentDebt);
        return elapsed+" minutes · "+clock((minute+elapsed)%1440)+
            "\nEnergy −"+(energy-needs[0])+" · Food −"+(food-needs[1])+" · Fun −"+funCost+" · Social −"+socialCost+
            (cashPaid>0?"\nRent paid $"+cashPaid:"")+(showRentDue?(cashPaid>0?" · ":"\n")+"Rent due $"+bill[1]:"")+meetupWarning(elapsed);
    }
    private void commitWait(int elapsed){
        int[] needs=LifeRules.waitNeeds(minute,elapsed,energy,food);if(needs==null)return;
        energy=needs[0];food=needs[1];advanceTime(elapsed);updateDetails();saveLife();
        notice("Waited "+elapsed+" minutes");
    }
    private void showWait(){
        int until=meetupWaitMinutes();
        int[] durations=until>0?new int[]{15,30,60,until}:new int[]{15,30,60};
        String[] labels=new String[durations.length];
        for(int i=0;i<durations.length;i++){
            labels[i]=(i==3?"Until meetup · ":"")+waitPreview(durations[i]);
        }
        final int[] chosen={0};
        new AlertDialog.Builder(this).setTitle("Wait here")
            .setSingleChoiceItems(labels,0,(dialog,which)->chosen[0]=which)
            .setPositiveButton("Wait",(dialog,which)->{
                if(travelRoute!=null||outdoorRoute!=null||inInterior)return;
                int elapsed=durations[chosen[0]];
                if(chosen[0]==3){
                    elapsed=meetupWaitMinutes();
                    if(elapsed==0){notice("The meetup wait is no longer available");return;}
                }
                commitWait(elapsed);
            }).setNegativeButton("Cancel",null).show();
    }
    private void goalHome(){
        if(!hasHome())homeTour();
        else if(atHome())enterHome(-1);
        else{locateHome();tripPreview();}
    }
    private int closestFriend(){
        int best=-1;
        for(int key:contacts.keys())if(best<0||contacts.affinity(key)>contacts.affinity(best))best=key;
        return best;
    }
    private void goalPeople(int contact){
        if(contact>=0)showContactActions(resident(contact));
        else if(atHome()||!atSelected())findPlaces(LifeRules.VENUES);
        else showLocals();
    }
    private void goalMeetup(){
        if(meetup!=null&&meetup.state(lifeDay,minute)!=MeetupPlan.MISSED)showMeetup();
        else goalPeople(closestFriend());
    }
    private void showGoals(){
        int contact=closestFriend(),affinity=contact>=0?contacts.affinity(contact):0;
        String[] goals={"Move into a home","Sleep at home","Earn your first paycheck","Try a local activity","Make a friend",
            "Take three trips","Complete four shifts","Join three local activities","Complete a planned meetup"};
        String[] details={"Your household has a place in town.","Use the bed at your own home.","Find a workplace and finish a shift.",
            "Pick a session from the activity calendar.",contact>=0?resident(contact).name+" · "+affinity+" / "+Household.REQUIRED_AFFINITY:
            "Meet someone near a park, café or other venue.","Travel to places around town.","Build experience for better pay.",
            "Visit venues on different days to see more sessions.","Pick a time when you and your contact can talk."};
        int[] targets={1,1,1,1,Household.REQUIRED_AFFINITY,3,4,3,1};
        int[] progress={hasHome()?1:0,homeNights,careerShifts,sessions,affinity,trips,careerShifts,sessions,meetupsDone};
        Runnable calendar=()->showActivityCalendar(false);
        Runnable[] actions={this::goalHome,this::goalHome,this::showCareer,calendar,()->goalPeople(contact),
            this::showFinder,this::showCareer,calendar,this::goalMeetup};
        int completed=0;for(int i=0;i<goals.length;i++)if(progress[i]>=targets[i])completed++;

        ScrollView scroll=new ScrollView(this);
        LinearLayout content=new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);content.setPadding(dp(16),dp(6),dp(16),dp(12));
        scroll.addView(content,new ScrollView.LayoutParams(-1,-2));
        TextView count=new TextView(this);
        count.setText(completed+" of "+goals.length+" goals complete");
        count.setTextColor(LifeDeck.MINT);count.setTextSize(16);
        content.addView(count);
        ProgressBar completion=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);
        completion.setMax(goals.length);completion.setProgress(completed);
        completion.setProgressTintList(ColorStateList.valueOf(LifeDeck.MINT));
        completion.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        content.addView(completion,new LinearLayout.LayoutParams(-1,dp(16)));
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Your life goals").setView(scroll)
            .setNegativeButton("Keep playing",null).create();
        boolean canOpen=!inInterior&&travelRoute==null&&outdoorRoute==null;
        for(int i=0;i<goals.length;i++){
            if(i==0||i==5){
                TextView section=new TextView(this);section.setText(i==0?"Your first days":"Build a life");
                section.setTextSize(15);section.setTextColor(LifeDeck.MUTED);section.setPadding(0,dp(9),0,dp(3));
                content.addView(section);
            }
            boolean done=progress[i]>=targets[i];
            String status=done?"  ·  Complete":targets[i]>1&&i!=4?"  ·  "+progress[i]+" / "+targets[i]:"";
            TextView row=new TextView(this);
            row.setText(goals[i]+status+"\n"+details[i]);row.setTextSize(15);
            row.setTextColor(done?LifeDeck.MINT:INK);
            row.setBackground(LifeDeck.round(LifeDeck.CARD,dp(12)));
            row.setPadding(dp(10),dp(10),dp(10),dp(10));
            if(canOpen){Runnable open=actions[i];row.setFocusable(true);row.setOnClickListener(v->{dialog.dismiss();open.run();});}
            LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(-1,-2);
            params.topMargin=dp(5);content.addView(row,params);
        }
        TextView rewards=new TextView(this);
        rewards.setText("Experience bonus · $"+LifeRules.payBonus(careerShifts)+" per shift\n"+
            (career.employed()?career.rank()+" · $"+career.bonus()+" extra at work\n":"")+
            "Rent overdue · $"+rentDebt+"\nContacts · "+contacts.keys().length);
        rewards.setTextColor(LifeDeck.MUTED);rewards.setPadding(0,dp(12),0,0);content.addView(rewards);

        dialog.show();
    }
    private boolean actualJobSite(int key,int lot){
        if(!Career.validKey(key)||!Career.workLot(lot))return false;
        int x=LifeRules.x(key),y=LifeRules.y(key),X=Math.max(1,Math.min(1022,x)),Y=Math.max(1,Math.min(1022,y));
        int[] area=NativeWorld.tiles(X,Y,1);
        if(area==null||area.length!=9)return false;
        int code=area[(y-Y+1)*3+x-X+1];
        return (code&7)!=0&&((code>>>3)&63)==lot&&NativeWorld.shift(x,y,0,600,100,100)!=null;
    }
    private void showCareer(){
        if(!career.employed()){
            new AlertDialog.Builder(this).setTitle("Career").setMessage("No regular job yet. Visit a workplace and use its work station. Accept a regular job or work a casual shift.\n\nYour past experience still counts.")
                .setPositiveButton("Find workplaces",(d,i)->findPlaces(LifeRules.WORK)).setNegativeButton("Close",null).show();return;
        }
        int key=career.employer(),x=LifeRules.x(key),y=LifeRules.y(key);
        String name=NativeWorld.describe(x,y,weekday).split("\\n",2)[0];
        String progress=career.nextPromotion()==0?"Highest rank reached":career.nextPromotion()+" shifts to next promotion";
        int[] shift=NativeWorld.shift(x,y,weekday,minute,energy,food);
        String workInfo=Career.validShift(shift)?"\n\n"+shiftDetails(shift,key,career.lot())+
            "\n"+(career.canWork(lifeDay)?"At workplace now: "+shiftStatus(shift):"Today's shift already completed"):"\nWorkplace schedule unavailable";
        new AlertDialog.Builder(this).setTitle("Career · "+career.rank()).setMessage(name+"\nBlock "+x+", "+y+"\n"+career.shifts()+" employer shifts · "+progress+"\nEmployer bonus: $"+career.bonus()+" per shift"+workInfo)
            .setPositiveButton("Locate workplace",(d,i)->{
                if(career.employer()!=key)return;
                selectedX=x;selectedY=y;
                if(Math.abs(x-cx)>radius||Math.abs(y-cy)>radius){cx=x;cy=y;refresh();}else updateDetails();
                notice("Workplace selected — tap Travel here");
            }).setNeutralButton("Quit job",(d,i)->new AlertDialog.Builder(this).setTitle("Leave regular job?")
                .setMessage("Employer rank resets; your skills and overall work experience stay.")
                .setPositiveButton("Confirm quit",(q,k)->{if(career.employer()==key){career.quit();updateDetails();saveLife();notice("Job ended");}})
                .setNegativeButton("Cancel",null).show()).setNegativeButton("Close",null).show();
    }
    private String shiftStatus(int[] v){
        switch(v[0]){
            case Career.SHIFT_OK:return "Ready";
            case Career.SHIFT_TIRED:return "Rest before working";
            case Career.SHIFT_HUNGRY:return "Eat before working";
            default:return v[Career.SHIFT_CLOSES]==0?"No shifts today":"No shift fits the opening hours";
        }
    }
    private String shiftDetails(int[] v,int key,int lot){
        int pay=career.previewPay(key,lot,lifeDay,v[Career.SHIFT_PAY],careerShifts);
        String hours=v[Career.SHIFT_CLOSES]==0?"No shifts today":
            "Workplace hours: "+clock(v[Career.SHIFT_OPENS])+"–"+clock(v[Career.SHIFT_CLOSES])+
            "\nLast shift starts "+clock(v[Career.SHIFT_CLOSES]-v[Career.SHIFT_MINUTES]);
        return hours+"\nShift: "+v[Career.SHIFT_MINUTES]+" min · "+v[Career.SHIFT_ENERGY]+" energy · "+v[Career.SHIFT_FOOD]+" food"+
            (pay<0?"\nToday's shift already completed":"\nGross pay: $"+pay+(ownsHome?"":" (before rent)"))+
            "\n"+SKILL_NAMES[v[Career.SHIFT_SKILL]]+" +"+v[Career.SHIFT_GAIN];
    }
    private void showWorkOpeningWait(ActivityOpening.At offered,int lot,int elapsed){
        if(!offered.equals(openingAt(VenueRules.WORK))||lot!=selectedLot())return;
        new AlertDialog.Builder(this).setTitle("Wait until work opens")
            .setMessage("The workplace opens at "+clock(minute+elapsed)+".\n\n"+waitPreview(elapsed)+
                "\n\nWaiting does not start a shift or pay wages. Use the work station again after opening.")
            .setPositiveButton("Wait",(d,i)->{
                if(!offered.equals(openingAt(VenueRules.WORK))||lot!=selectedLot()||!career.canWork(lifeDay))return;
                int[] shift=NativeWorld.shift(lifeX,lifeY,weekday,minute,energy,food);
                if(Career.waitMinutes(minute,shift,energy,food)!=elapsed){notice("The workplace wait is no longer available");return;}
                commitWait(elapsed);
            }).setNegativeButton("Cancel",null).show();
    }
    private int[] checkedShift(boolean offerWait){
        if(!atSelected()){notice("Travel to this workplace first");return null;}
        if(VenueRules.supported(selectedLot())&&!atService(VenueRules.WORK)){notice("Use the workplace station first");return null;}
        if(!career.canWork(lifeDay)){notice("You have already worked a shift today");return null;}
        int[] v=NativeWorld.shift(lifeX,lifeY,weekday,minute,energy,food);
        if(!Career.validShift(v)){notice("No work shifts at this location");return null;}
        if(v[0]!=Career.SHIFT_OK){
            ActivityOpening.At at=offerWait?openingAt(VenueRules.WORK):null;
            int elapsed=at==null?0:Career.waitMinutes(minute,v,energy,food);
            if(elapsed>0)showWorkOpeningWait(at,selectedLot(),elapsed);
            else if(offerWait)new AlertDialog.Builder(this).setTitle("Work unavailable")
                .setMessage(shiftStatus(v)+"\n\n"+shiftDetails(v,LifeRules.pack(lifeX,lifeY),selectedLot()))
                .setPositiveButton("Close",null).show();
            else notice(shiftStatus(v));
            return null;
        }
        return v;
    }
    private void workShift(){
        if(!atSelected()){notice("Travel to this workplace first");return;}
        if(requestVenueService(VenueRules.WORK))return;
        int[] shift=checkedShift(true);if(shift==null)return;
        int key=LifeRules.pack(lifeX,lifeY),lot=selectedLot();
        String warning=meetupWarning(shift[Career.SHIFT_MINUTES]);
        if(!career.employed()){
            new AlertDialog.Builder(this).setTitle("Work here").setMessage(shiftDetails(shift,key,lot)+"\n\nAccept a regular job to gain employer-specific promotions, or work a casual shift without committing to this location."+warning)
                .setPositiveButton("Accept regular job",(d,i)->performCareerShift(key,lot,true))
                .setNeutralButton("Casual shift",(d,i)->performCareerShift(key,lot,false)).setNegativeButton("Cancel",null).show();
        }else if(!warning.isEmpty()){
            new AlertDialog.Builder(this).setTitle("Work through your meetup?")
                .setMessage(shiftDetails(shift,key,lot)+warning)
                .setPositiveButton("Work shift",(d,i)->performCareerShift(key,lot,false))
                .setNeutralButton("See meetup",(d,i)->showMeetup()).setNegativeButton("Cancel",null).show();
        }else performCareerShift(key,lot,false);
    }
    private void performCareerShift(int key,int lot,boolean hire){
        if(key!=LifeRules.pack(lifeX,lifeY)||lot!=selectedLot())return;
        int[] v=checkedShift(false);if(v==null)return;
        if(hire&&(!actualJobSite(key,lot)||!career.hire(key,lot)))return;
        int previousLevel=career.level(),pay=career.work(key,lot,lifeDay,v[2],careerShifts);
        if(pay<0){notice("Shift unavailable");return;}
        boolean promoted=career.matches(key,lot)&&career.level()>previousLevel;
        funds=LifeRules.credit(funds,pay);careerShifts=LifeRules.credit(careerShifts,1);
        energy=clamp100(energy-v[3]);food=clamp100(food-v[4]);
        if(v[5]>=0&&v[5]<skills.length)skills[v[5]]=Math.min(4400,skills[v[5]]+v[6]);
        advanceTime(v[1]);updateDetails();saveLife();actionPose(IndoorPose.WORK,VenueRules.WORK);
        notice(promoted?"Promoted to "+career.rank()+"! Earned $"+pay:hire?"Job accepted · Earned $"+pay:"Shift complete: earned $"+pay);
    }
    private int roommateMealStart(int maxWait){
        int key=household.member();
        if(key<0||!atHome())return -1;
        ResidentSchedule.Grid grid=residentGridAt(homeX,homeY,6);
        if(grid==null)return -1;
        return HomeSupplies.nextSharedStart(weekday,minute,maxWait,new HomeCareSchedule(grid,seed,key,rentedKey()));
    }
    private boolean roommateMealWindow(){return roommateMealStart(0)==minute;}
    private boolean mealOfferCurrent(ActivityOpening.At offered,int member){
        return offered!=null&&offered.equals(openingAt(InteriorPlan.KITCHEN))&&atHome()&&household.member()==member;
    }
    private void showSharedMealWait(ActivityOpening.At offered,int member,int start){
        if(!mealOfferCurrent(offered,member)||start<=minute||start-minute>60||roommateMealStart(60)!=start)return;
        int elapsed=start-minute;
        new AlertDialog.Builder(this).setTitle("Wait for "+resident(member).name)
            .setMessage("Your roommate should be free for a meal at "+clock(start)+".\n\n"+waitPreview(elapsed)+"\n\nCooking is a separate choice; no groceries are used while waiting.")
            .setPositiveButton("Wait",(d,i)->{
                if(!mealOfferCurrent(offered,member)||roommateMealStart(60)!=start){notice("The meal window has changed");return;}
                commitWait(elapsed);
                if(atHome()&&atService(InteriorPlan.KITCHEN)&&household.member()==member&&roommateMealWindow())eatMeal();
            }).setNegativeButton("Cancel",null).show();
    }
    private void eatMeal(){
        if(atHome()){
            if(!atService(InteriorPlan.KITCHEN))return;
            int member=household.member(),start=roommateMealStart(60);
            if(start>=minute){
                ActivityOpening.At offered=openingAt(InteriorPlan.KITCHEN);
                if(offered==null)return;
                String name=resident(member).name;
                String together=start==minute?"Cook with "+name:"Wait for "+name+" · "+(start-minute)+" min";
                new AlertDialog.Builder(this).setTitle("Cook at home")
                    .setItems(new String[]{"Cook for yourself",together},(d,i)->{
                        if(!mealOfferCurrent(offered,member))return;
                        if(i==0)cookHomeMeal(false);
                        else if(start==minute)cookHomeMeal(true);
                        else showSharedMealWait(offered,member,start);
                    }).setNegativeButton("Cancel",null).show();
            }else cookHomeMeal(false);
            return;
        }
        if(!atSelected()||!LifeRules.isFood(selectedLot())){notice("Eat at home or travel to a food venue");return;}
        if(requestVenueService(VenueRules.MEAL))return;
        if(inInterior&&!atService(VenueRules.MEAL))return;
        if(HomeSupplies.shop(selectedLot())){showShopCounter();return;}
        eatPreparedMeal();
    }
    private void cookHomeMeal(boolean shared){
        if(!atHome()||!atService(InteriorPlan.KITCHEN))return;
        if(shared&&!roommateMealWindow()){notice("Your roommate is not free for the whole meal");return;}
        int left=supplies.cook(funds,shared);
        if(left<0){notice("Not enough groceries or cash for the meal");return;}
        funds=left;food=clamp100(food+supplies.cookFood());skills[4]=Math.min(4400,skills[4]+supplies.cookSkill());
        if(shared){
            care.sharedMeal();
            // Use the same relationship cooldown and daily cap as conversations.
            int gain=contacts.sharedMeal(resident(household.member()),lifeDay,minute);
            if(gain>0){social=clamp100(social+8+gain);skills[6]=Math.min(4400,skills[6]+gain);}
            fun=clamp100(fun+5);
        }
        advanceTime(30);updateDetails();saveLife();actionPose(IndoorPose.COOK,InteriorPlan.KITCHEN);notice(shared?"Shared a home-cooked meal":"Cooked a meal");
    }
    private void eatPreparedMeal(){
        if(atHome()||!atSelected()||!LifeRules.isFood(selectedLot()))return;
        if(VenueRules.supported(selectedLot())&&(!atService(VenueRules.MEAL)||!VenueRules.mealOpen(selectedLot(),minute))){notice("Food service is closed or unavailable");return;}
        if(funds<8){notice("Not enough money for a meal");return;}
        funds-=8;food=clamp100(food+35);advanceTime(30);updateDetails();saveLife();actionPose(IndoorPose.EAT,VenueRules.MEAL);notice("Ate a meal");
    }
    private void showShopCounter(){
        if(!atService(VenueRules.MEAL)||!HomeSupplies.shop(selectedLot()))return;
        final int lot=selectedLot();
        if(!HomeSupplies.open(lot,minute)&&!VenueRules.mealOpen(lot,minute)){notice("Shop is closed");return;}
        java.util.ArrayList<String> labels=new java.util.ArrayList<>();
        java.util.ArrayList<Integer> items=new java.util.ArrayList<>();
        labels.add("Eat here");items.add(-1);
        labels.add("Groceries ($12 / 3 portions)");items.add(HomeSupplies.GROCERIES);
        if(hasHome()&&lot==6){
            if(!supplies.owned(HomeSupplies.MATTRESS)){labels.add("Comfort mattress ($30)");items.add(HomeSupplies.MATTRESS);}
            if(!supplies.owned(HomeSupplies.STOVE)){labels.add("Better stove ($40)");items.add(HomeSupplies.STOVE);}
            if(!supplies.owned(HomeSupplies.SOFA)){labels.add("Comfort sofa ($25)");items.add(HomeSupplies.SOFA);}
        }
        new AlertDialog.Builder(this).setTitle("Shop counter · $"+funds+" · "+supplies.stock()+" grocery portions")
            .setItems(labels.toArray(new String[0]),(d,i)->{
                if(!atService(VenueRules.MEAL)||selectedLot()!=lot)return;
                int item=items.get(i);if(item<0){eatPreparedMeal();return;}
                int left=supplies.buy(lot,item,funds,minute,hasHome());
                if(left<0){notice("Purchase unavailable: check hours, money, stock or ownership");return;}
                funds=left;advanceTime(15);updateDetails();saveLife();notice(item==HomeSupplies.GROCERIES?"Groceries added":"Upgrade installed at home");
            }).setNegativeButton("Cancel",null).show();
    }
    private String activityDetails(int[] v){
        String description=NativeWorld.activityText(v[ActivityOpening.ID],3);
        String effects="Energy −"+v[3]+(v[7]>0?" (+"+v[7]+" recovery)":"")+
            " · Fun +"+v[4]+" · Social +"+v[5]+(v[6]>0?" · Food +"+v[6]:"")+
            "\n"+SKILL_NAMES[v[8]]+" +"+v[9];
        int gain=ActivityOpening.contactGain(v);
        return description+"\n"+effects+(gain>0?"\nPotential local contact gain: +"+gain:"");
    }
    private void showActivities(){
        if(lifeX!=selectedX||lifeY!=selectedY){notice("Travel to this lot first");return;}
        if(requestVenueService(VenueRules.ACTIVITY))return;
        if(inInterior&&!atService(VenueRules.ACTIVITY))return;
        int[] a=NativeWorld.activity(lifeX,lifeY,weekday,0,minute,funds,energy);
        int[] b=NativeWorld.activity(lifeX,lifeY,weekday,1,minute,funds,energy);
        if(!ActivityOpening.validEntry(a)||!ActivityOpening.validEntry(b)){notice("No scheduled venue activities on this lot");return;}
        int[][] options={a,b};
        ActivityOpening.At offered=activityOpeningAt();
        int[] waits=new int[options.length];
        boolean choose=offered!=null&&((a[0]==0&&ActivityOpening.contactGain(a)>0)||
                (b[0]==0&&ActivityOpening.contactGain(b)>0));
        String[] labels=new String[choose?3:2];
        if(choose)labels[2]="Choose a guest…";
        for(int i=0;i<2;i++){
            int[] v=options[i];
            if(offered!=null)waits[i]=ActivityOpening.waitMinutes(minute,v);
            labels[i]=NativeWorld.activityText(v[ActivityOpening.ID],0)+" ($"+v[2]+", "+v[10]+" min)\n"+
                clock(v[ActivityOpening.OPENS])+"–"+clock(v[ActivityOpening.CLOSES])+" · "+NativeWorld.activityText(v[0],2)+
                (ActivityOpening.contactGain(v)>0?"\nGuests free for the whole session may join.":"")+
                (waits[i]>0?"\nWait until opening · "+waits[i]+" min":"");
        }
        AlertDialog.Builder activities=new AlertDialog.Builder(this).setTitle("Local activities").setItems(labels,(d,i)->{
            if(i==2){
                if(offered!=null&&offered.equals(activityOpeningAt()))showActivityGuests(offered,options);
                return;
            }
            int id=options[i][ActivityOpening.ID];
            if(waits[i]>0)showActivityOpeningWait(offered,i,id,waits[i]);
            else finishActivity(i,id,-1);
        }).setNegativeButton("Close",null);
        if(atFetchPark()&&dog!=null){
            FamilyDog companion=dog;
            activities.setNeutralButton("Fetch challenge",(d,i)->startDogFetch(companion));
        }
        activities.show();
    }
    private ActivityOpening.At activityOpeningAt(){return openingAt(VenueRules.ACTIVITY);}
    private ActivityOpening.At openingAt(int service){
        if(!resumed||!atSelected()||travelRoute!=null||outdoorRoute!=null||replacingLife||decorating)return null;
        if(inInterior?!atService(service):VenueRules.supported(selectedLot()))return null;
        int cell=inInterior?interiorView.cell():OutdoorPath.pack(tileX,tileY);
        return new ActivityOpening.At(seed,generation,lifeDay,weekday,minute,LifeRules.pack(lifeX,lifeY),roomFloor,cell);
    }
    private void showActivityOpeningWait(ActivityOpening.At offered,int slot,int id,int elapsed){
        if(!offered.equals(activityOpeningAt()))return;
        Runnable returnToActivities=()->{if(offered.equals(activityOpeningAt()))showActivities();};
        new AlertDialog.Builder(this).setTitle("Wait until opening")
            .setMessage(NativeWorld.activityText(id,0)+" opens at "+clock(minute+elapsed)+".\n\n"+waitPreview(elapsed))
            .setPositiveButton("Wait",(d,i)->{
                ActivityOpening.At current=activityOpeningAt();
                int[] activity=current==null?null:NativeWorld.activity(lifeX,lifeY,weekday,slot,minute,funds,energy);
                if(!ActivityOpening.confirms(offered,current,id,elapsed,activity)){notice("The activity wait is no longer available");return;}
                commitWait(elapsed);
                showActivities();
            }).setNegativeButton("Cancel",(d,i)->returnToActivities.run())
            .setOnCancelListener(d->returnToActivities.run()).show();
    }
    private java.util.ArrayList<ResidentSchedule.Entry> activityGuests(int[] activity){
        return VenueAttendance.admitThroughout(venueEntries(),LifeRules.pack(lifeX,lifeY),lifeDay,
                minute,minute+activity[10],meetup,key->residentAgenda(resident(key)));
    }
    private void showActivityGuests(ActivityOpening.At offered,int[][] options){
        // Only build the full guest lists on request, never during rendering.
        record Choice(int slot,int key){}
        java.util.ArrayList<Choice> choices=new java.util.ArrayList<>();
        java.util.ArrayList<String> rows=new java.util.ArrayList<>();
        for(int slot=0;slot<options.length;slot++){
            int[] activity=options[slot];
            int gain=ActivityOpening.contactGain(activity);
            if(activity[0]!=0||gain==0)continue;
            for(ResidentSchedule.Entry guest:activityGuests(activity)){
                int reward=contacts.activityGain(guest.home,lifeDay,minute+activity[10],gain);
                if(reward==0)continue;
                int bond=contacts.affinity(guest.home);
                choices.add(new Choice(slot,guest.home));
                rows.add(resident(guest.home).name+" · "+bond+" → "+(bond+reward)+" relationship\n"+
                        NativeWorld.activityText(activity[ActivityOpening.ID],0)+" · $"+activity[2]+" · "+activity[10]+" min");
            }
        }
        Runnable back=()->{if(offered.equals(activityOpeningAt()))showActivities();};
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle("Start an activity together")
                .setNegativeButton("Back",(d,i)->back.run()).setOnCancelListener(d->back.run());
        if(rows.isEmpty())dialog.setMessage("Nobody is free to join for the whole session. You can still go solo.");
        else dialog.setItems(rows.toArray(new String[0]),(d,i)->{
            if(!offered.equals(activityOpeningAt()))return;
            Choice choice=choices.get(i);
            finishActivity(choice.slot(),options[choice.slot()][ActivityOpening.ID],choice.key());
        });
        dialog.show();
    }
    private void finishActivity(int slot,int expected,int guest){
        if(lifeX!=selectedX||lifeY!=selectedY)return;
        if(VenueRules.supported(selectedLot())&&!atService(VenueRules.ACTIVITY))return;
        int[] v=NativeWorld.activity(lifeX,lifeY,weekday,slot,minute,funds,energy);
        if(!ActivityOpening.validEntry(v)||v[1]!=expected){notice("The venue schedule changed");return;}
        if(v[0]!=0){notice(NativeWorld.activityText(v[0],2));return;}
        int contactGain=ActivityOpening.contactGain(v),startDay=lifeDay,startMinute=minute,startPlace=LifeRules.pack(lifeX,lifeY);
        java.util.ArrayList<ResidentSchedule.Entry> before=contactGain>0?activityGuests(v):null;
        // Keep the full community roster even when the player pins one
        // relationship reward. Only the selected list goes to awardActivity.
        var eligible=guest>=0&&before!=null?new java.util.ArrayList<>(before):before;
        if(guest>=0&&!VenueAttendance.keepGuest(eligible,contacts,guest,startDay,startMinute+v[10],contactGain)){
            notice("Your guest is no longer available");
            return;
        }
        funds-=v[2];energy=clamp100(energy-v[3]+v[7]);fun=clamp100(fun+v[4]);
        social=clamp100(social+v[5]);food=clamp100(food+v[6]);
        if(v[8]>=0&&v[8]<skills.length)skills[v[8]]=Math.min(4400,skills[v[8]]+v[9]);
        advanceTime(v[10]);sessions=LifeRules.credit(sessions,1);
        var after=eligible!=null&&!eligible.isEmpty()&&startDay==lifeDay?venueEntries():null;
        MobileContacts.ActivityReward connection=contacts.awardActivity(eligible,after,startPlace,startDay,minute,contactGain);
        int partner=VenueAttendance.introduce(peerHistory,seed,startDay,startPlace,contactGain,connection,before,after);
        String result=NativeWorld.activityText(v[1],1);
        if(partner>=0){
            boolean familiar=peerHistory.strengthBefore(seed,connection.key(),partner,startDay)>0;
            result=resident(connection.key()).name+" +"+connection.gain()+(familiar?" caught up with ":" met ")+resident(partner).name+" · "+result;
        }else if(connection!=null){
            result+=" · "+resident(connection.key()).name+" joined · +"+connection.gain()+" relationship";
        }
        updateDetails();saveLife();actionPose(selectedLot()==8?IndoorPose.EXERCISE:selectedLot()==27?IndoorPose.READ:IndoorPose.WORK,VenueRules.ACTIVITY);
        notice(result);
    }
    private void saveLife(){
        if(replacingLife||starting)return;
        SharedPreferences.Editor e=prefs.edit().putInt("seed",seed).putInt("worldGeneration",generation).putInt("lifeX",lifeX).putInt("lifeY",lifeY)
             .putInt("day",weekday).putInt("minute",minute).putInt("walkRemainder",walkRemainder).putInt("funds",funds).putInt("energy",energy)
             .putInt("fun",fun).putInt("social",social).putInt("food",food).putInt("sessions",sessions)
             .putInt("lifeDay",lifeDay).putInt("lastShiftDay",career.lastDay())
             .putString("career",career.save(seed)).putInt("jobKey",career.employer()).putInt("jobLot",career.lot()).putInt("jobShifts",career.shifts())
             .putInt("homeX",homeX).putInt("homeY",homeY).putInt("rentDebt",rentDebt)
             .putInt("careerShifts",careerShifts).putInt("trips",trips).putInt("homeNights",homeNights)
             .putInt("x",cx).putInt("y",cy).putInt("radius",radius).putBoolean("view3d",in3d)
             .putBoolean("weekend",weekday==5).putString("contacts",contacts.save())
             .putString("meetup",meetup==null?"":meetup.save(seed)).putInt("meetupsDone",meetupsDone)
             .putBoolean("insideHome",inInterior&&!interiorPlan.commercial).putBoolean("insideVenue",inInterior&&interiorPlan.commercial)
             .putInt("insideX",interiorX).putInt("insideY",interiorY).putInt("insideLot",inInterior?interiorPlan.lot:-1)
             .putInt("roomCell",inInterior?interiorView.cell():-1).putInt("roomFloor",roomFloor)
             .putInt("tileX",tileX).putInt("tileY",tileY).putBoolean("crowdMotion",crowdMotion)
             .putInt("avatarStyle",appearance.encode()).putString("avatarName",playerName).putString("homeDecor",savedDecor).putString("household",household.save(seed)).putInt("roommate",household.member())
             .putInt("supplyStock",supplies.stock()).putInt("furnitureUpgrades",supplies.upgrades()).putInt("upgradeHome",rentedKey())
             .putString("homeCare",care.save(seed,rentedKey(),household.member())).putInt("homeDirt",care.dirt());
        String peers=peerHistory.save(seed);
        if(peers.isEmpty())e.remove(LocalResidents.PeerHistory.KEY);else e.putString(LocalResidents.PeerHistory.KEY,peers);
        if(dog==null)e.remove(FamilyDog.KEY);else e.putString(FamilyDog.KEY,dog.save(seed));
        if(ownsHome)e.putBoolean(LifeBackup.HOME_OWNERSHIP,true);else e.remove(LifeBackup.HOME_OWNERSHIP);
        for(int i=0;i<skills.length;i++)e.putInt("skill"+i,skills[i]);e.apply();
    }
    private void showClockAndNeeds(){
        deck.show(appearance,playerName,weekdayName()+"  "+clock(minute),funds,energy,food,fun,social);
        world3d.setClock(minute);
    }
    private void updateDetails(){
        String text=NativeWorld.describe(selectedX,selectedY,weekday);
        selectedDescription=text;updateTitle();
        showClockAndNeeds();
        updateGuide();
        int best=0;for(int i=1;i<skills.length;i++)if(skills[i]>skills[best])best=i;
        String day=new String[]{"Mon","Tue","Wed","Thu","Fri","Sat","Sun"}[weekday];
        lifeStatus.setText(String.format(java.util.Locale.US,"%s %02d:%02d · $%d · Energy %d\nFood %d · Fun %d · Social %d\n%s · %s %d\n%s · Shifts %d · Trips %d",
            day,minute/60,minute%60,funds,energy,food,fun,social,
            atSelected()?playerName+" · Here":playerName+" · Out in town",SKILL_NAMES[best],skills[best],
            !hasHome()?"Find a home":(atHome()?"At home":ownsHome?"Home owned":"Home rented")+(rentDebt>0?" · Rent due $"+rentDebt:""),careerShifts,trips));
        if(meetup!=null&&meetup.state(lifeDay,minute)!=MeetupPlan.MISSED){
            int ready=meetupConversationMinute(meetup);
            lifeStatus.append("\nMeetup: "+resident(meetup.contact).name+" · "+(meetup.day==lifeDay?"Today ":"Tomorrow ")+clock(meetup.start)+
                (ready<0?" · Chat unavailable this window":ready>meetup.start?" · Chat at "+clock(ready):""));
        }
        if(career.employed())lifeStatus.append("\nCareer: "+career.rank()+" · "+career.shifts()+" shifts");
        if(supplies.stock()>0||supplies.upgrades()>0)lifeStatus.append("\nGroceries: "+supplies.stock()+" · Home upgrades: "+Integer.bitCount(supplies.upgrades())+"/3");
        if(household.member()>=0)lifeStatus.append("\nRoommate: "+resident(household.member()).name+(ownsHome?"":" · Rent $"+household.dailyRent(rentedKey())+"/day"));
        if(inInterior&&interiorPlan!=null&&!interiorPlan.commercial)interiorView.companion(dog);
        petBadge.setVisibility(dog==null?View.GONE:View.VISIBLE);
        if(dog!=null){
            petBadge.setDog(dog);
            petBadge.setContentDescription("Open Pet Center for "+dog.name);
            lifeStatus.append("\n"+dog.name+" · "+dog.needs()+(dog.food<10?" · Hungry":""));
        }
        map.setContentDescription("San Boreas map. Selected lot: "+text+" · Block "+selectedX+", "+selectedY);
        world3d.setContentDescription("San Boreas 3D neighborhood. Selected lot: "+text+" · Block "+selectedX+", "+selectedY);
        if(inInterior&&interiorPlan!=null&&!interiorPlan.commercial)interiorView.setDirt(care.dirt());
        // The route already owns the next visual step. A HUD refresh must
        // not snap the actor back to the last committed outdoor tile.
        if(outdoorRoute==null)world3d.playerTile(tileX,tileY,0);
        world3d.select(selectedX,selectedY);updateStreetResidents();updateIndoorResidents();map.invalidate();
    }
    @Override protected void onResume(){
        super.onResume();resumed=true;
        if(soundtrack!=null)soundtrack.resume();
        if(interiorView!=null){interiorView.setMotionEnabled(crowdMotion);interiorView.setActive(!starting&&inInterior);}
        if(world3d!=null){world3d.onResume();world3d.setCrowdActive(!starting&&in3d&&!inInterior&&crowdMotion);if(in3d){requestScene();world3d.requestRender();}}
    }
    @Override public void onTopResumedActivityChanged(boolean isTopResumedActivity){
        if(Build.VERSION.SDK_INT>=29)super.onTopResumedActivityChanged(isTopResumedActivity);
        if(soundtrack!=null)soundtrack.foregroundReady(AudioFocusRecovery.TOP_RESUMED,isTopResumedActivity);
    }
    @Override public void onWindowFocusChanged(boolean hasFocus){
        super.onWindowFocusChanged(hasFocus);
        if(soundtrack!=null)soundtrack.foregroundReady(AudioFocusRecovery.WINDOW_FOCUSED,hasFocus);
    }
    @Override protected void onPause(){
        if(soundtrack!=null)soundtrack.pause();
        resumed=false;if(world3d!=null)world3d.setCrowdActive(false);
        if(interiorView!=null)interiorView.setActive(false);
        cancelTravel(false);if(walkMode)endWalkMode(false);if(inInterior)interiorView.cancel();
        if(!starting){saveLife();saveView();}
        if(world3d!=null)world3d.onPause();super.onPause();
    }
    private void saveView(){
        if(replacingLife||starting)return;
        prefs.edit().putInt("seed",seed).putInt("worldGeneration",generation).putInt("x",cx).putInt("y",cy)
             .putInt("radius",radius).putBoolean("weekend",weekday==5).putBoolean("view3d",in3d).apply();
    }
    @Override protected void onActivityResult(int requestCode,int resultCode,Intent data){
        if(lifeFiles!=null&&lifeFiles.result(requestCode,resultCode,data))return;
        super.onActivityResult(requestCode,resultCode,data);
    }
    @Override protected void onDestroy(){if(lifeFiles!=null)lifeFiles.close();if(soundtrack!=null)soundtrack.close();if(world3d!=null)world3d.setCrowdActive(false);if(interiorView!=null)interiorView.close();travelHandler.removeCallbacks(travelTick);travelHandler.removeCallbacks(outdoorTick);serial++;meshWorker.shutdownNow();super.onDestroy();}
    private final class MapView extends View {
        private final Paint paint=new Paint();
        private final int[] terrain={0xff2a6475,0xffb6a075,0xff76915d,0xff416c50,0xffb89b68,0xff777a73};
        private float startX,startY,offsetX,offsetY;
        private boolean down,drag;
        MapView(){super(MainActivity.this);setFocusable(true);setClickable(true);}
        private float size(){return Math.min(getWidth(),getHeight());}
        private float cell(){return size()/(radius*2+1);}
        private float left(){return (getWidth()-size())/2f;}
        private float top(){return (getHeight()-size())/2f;}
        @Override protected void onDraw(Canvas c){
            c.drawColor(BG);
            int side=2*radius+1;float step=cell();
            if(step<=0||tiles.length!=side*side)return;
            float lx=left(),ly=top();
            c.save();c.clipRect(lx,ly,lx+size(),ly+size());
            paint.setStyle(Paint.Style.FILL);paint.setAntiAlias(false);
            for(int iy=0;iy<side;iy++)for(int ix=0;ix<side;ix++){
                int code=tiles[iy*side+ix],land=code&7,lot=(code>>>3)&63;
                int road=(code>>>9)&255,floors=(code>>>17)&7;
                float x=lx+ix*step+offsetX,y=ly+iy*step+offsetY;
                paint.setColor(terrain[Math.min(terrain.length-1,land)]);
                c.drawRect(x,y,x+step+0.5f,y+step+0.5f,paint);
                if(lot>0&&lot!=19&&land!=0){
                    float margin=step*.20f;
                    if(lot<=5)paint.setColor(0xffe4c8a0);
                    else if(lot==16||lot==18||lot==20)paint.setColor(0xffaccb83);
                    else if(lot==32)paint.setColor(0xff478a9f);
                    else paint.setColor(0xffca8f72);
                    c.drawRect(x+margin,y+margin,x+step*.90f,y+step*.90f,paint);
                    if(floors>1){paint.setColor(0xff71584c);
                        c.drawRect(x+step*.64f,y+margin,x+step*.9f,y+step*.90f,paint);}
                }
                paint.setColor(0xff434b4a);
                if((road&1)!=0)c.drawRect(x,y,x+step,y+step*.18f,paint);
                if((road&2)!=0)c.drawRect(x,y,x+step*.18f,y+step,paint);
            }
            paint.setAntiAlias(true);paint.setColor(0xff80d9cd);paint.setStrokeWidth(Math.max(2,step*.12f));
            for(int i=1;i<lastRoute.length;i++){
                int a=lastRoute[i-1],b=lastRoute[i];
                c.drawLine(lx+((a&65535)-cx+radius+.5f)*step+offsetX,ly+((a>>>16)-cy+radius+.5f)*step+offsetY,
                    lx+((b&65535)-cx+radius+.5f)*step+offsetX,ly+((b>>>16)-cy+radius+.5f)*step+offsetY,paint);
            }
            if(hasHome()){
                int hx=homeX-cx+radius,hy=homeY-cy+radius;
                if(hx>=0&&hy>=0&&hx<side&&hy<side){
                    float x=lx+(hx+.5f)*step+offsetX,y=ly+(hy+.5f)*step+offsetY;
                    paint.setColor(0xfff5bd79);paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(Math.max(2,step*.09f));
                    c.drawRect(x-step*.38f,y-step*.38f,x+step*.38f,y+step*.38f,paint);paint.setStyle(Paint.Style.FILL);
                }
            }
            int px=visualX()-cx+radius,py=visualY()-cy+radius;
            if(px>=0&&py>=0&&px<side&&py<side){
                float x=lx+(px+.5f)*step+offsetX,y=ly+(py+.5f)*step+offsetY;
                paint.setColor(0xff142d2a);c.drawCircle(x,y,step*.35f,paint);
                paint.setColor(0xff80d9cd);c.drawCircle(x,y,step*.23f,paint);
            }
            int sx=selectedX-cx+radius,sy=selectedY-cy+radius;
            if(sx>=0&&sy>=0&&sx<side&&sy<side){
                paint.setColor(0xfff6da75);paint.setStyle(Paint.Style.STROKE);
                paint.setStrokeWidth(Math.max(2,step*.1f));
                float x=lx+sx*step+offsetX,y=ly+sy*step+offsetY;
                c.drawRect(x+1,y+1,x+step-1,y+step-1,paint);
                paint.setStyle(Paint.Style.FILL);
            }
            c.restore();
        }
        @Override public boolean onTouchEvent(MotionEvent event){
            if(travelRoute!=null)return true;
            float x=event.getX(),y=event.getY();
            switch(event.getActionMasked()){
                case MotionEvent.ACTION_DOWN:
                    down=true;drag=false;startX=x;startY=y;offsetX=offsetY=0;return true;
                case MotionEvent.ACTION_MOVE:
                    if(!down)return false;
                    float dx=x-startX,dy=y-startY;
                    if(Math.abs(dx)>dp(6)||Math.abs(dy)>dp(6))drag=true;
                    if(drag){offsetX=dx;offsetY=dy;invalidate();}
                    return true;
                case MotionEvent.ACTION_UP:
                    if(!down)return false;down=false;
                    float step=cell();
                    if(step>0&&drag){
                        cx-=Math.round((x-startX)/step);cy-=Math.round((y-startY)/step);
                        selectedX=clampCenter(cx);selectedY=clampCenter(cy);
                        offsetX=offsetY=0;refresh();
                    }else if(step>0&&x>=left()&&y>=top()&&x<left()+size()&&y<top()+size()){
                        selectedX=cx-radius+(int)((x-left())/step);
                        selectedY=cy-radius+(int)((y-top())/step);
                        offsetX=offsetY=0;updateDetails();performClick();invalidate();
                    }
                    return true;
                case MotionEvent.ACTION_CANCEL:
                    down=false;offsetX=offsetY=0;invalidate();return true;
                default:return true;
            }
        }
        @Override public boolean performClick(){super.performClick();return true;}
    }
}
