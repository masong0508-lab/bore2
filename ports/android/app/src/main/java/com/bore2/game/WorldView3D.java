package com.bore2.game;

import android.app.Activity;
import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.graphics.Rect;
import android.os.Handler;
import android.os.Looper;
import android.os.Build;
import android.os.SystemClock;
import android.opengl.GLES20;
import android.opengl.GLSurfaceView;
import android.opengl.Matrix;
import android.util.Log;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;
import android.view.SurfaceHolder;
import android.view.View;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.egl.EGL10;
import javax.microedition.khronos.egl.EGLDisplay;
import javax.microedition.khronos.egl.EGLSurface;
import javax.microedition.khronos.opengles.GL10;

/** A depth-buffered, on-demand renderer for the native BORE neighborhood mesh. */
final class WorldView3D extends GLSurfaceView {
    private static final long FIRST_FRAME_GRACE_MS=12_000, CROWD_FRAME_MS=50;
    interface Picker { void onPick(int x,int y,int tileX,int tileY,int originX,int originY,int revision); }
    private final SceneRenderer scene;
    private final Handler ui=new Handler(Looper.getMainLooper());
    private final RenderFailure renderFailure;
    private final String debugFailure;
    private final ScaleGestureDetector scale;
    private float startX,startY,lastX,lastY;
    private boolean dragged,multiple;
    private boolean crowdActive,crowdPresent;
    private boolean rendererResumed;
    private Runnable firstFrameTimeout;
    private int watchedWidth,watchedHeight;
    private int lastClock=-1;
    private final Runnable crowdTick=new Runnable(){
        public void run(){
            if(!available()||!crowdActive||!crowdPresent)return;
            // Camera, mesh, roster and player changes request their own frames.
            if(scene.residentLanes!=0)requestRender();
            ui.postDelayed(this,CROWD_FRAME_MS);
        }
    };
    WorldView3D(Context context,Picker pick,Runnable failed){
        super(context);
        renderFailure=new RenderFailure(task->ui.post(task),()->{
            cancelFirstFrame();crowdActive=false;ui.removeCallbacks(crowdTick);failed.run();
        },error->Log.e("BoreRenderer","3D renderer unavailable",error));
        // CI can exercise the real shader/link/EGL error paths in a debug APK.
        // Release packages ignore the extra, and it is never written to a save.
        debugFailure=(context.getApplicationInfo().flags&ApplicationInfo.FLAG_DEBUGGABLE)!=0&&context instanceof Activity?
            ((Activity)context).getIntent().getStringExtra("bore2.test.glFailure"):null;
        setEGLContextClientVersion(2);
        setEGLConfigChooser((egl,display)->{
            if("egl".equals(debugFailure))throw new IllegalArgumentException("Forced EGL configuration failure");
            return chooseDepthConfig(egl,display);
        });
        if("surface".equals(debugFailure))setEGLWindowSurfaceFactory(new EGLWindowSurfaceFactory(){
            @Override public EGLSurface createWindowSurface(EGL10 egl,EGLDisplay display,EGLConfig config,Object window){
                Log.w("BoreRenderer","Forced EGL window surface rejection");
                return EGL10.EGL_NO_SURFACE;
            }
            @Override public void destroySurface(EGL10 egl,EGLDisplay display,EGLSurface surface){
                egl.eglDestroySurface(display,surface);
            }
        });
        setPreserveEGLContextOnPause(true);
        scene=new SceneRenderer(pick);
        setRenderer(scene);
        // GLSurfaceView drains queued events before it initializes EGL. Install
        // this only on our GL thread, including errors before onSurfaceCreated.
        super.queueEvent(renderFailure::protectCurrentThread);
        setRenderMode(RENDERMODE_WHEN_DIRTY);
        setClickable(true);setFocusable(true);
        scale=new ScaleGestureDetector(context,new ScaleGestureDetector.SimpleOnScaleGestureListener(){
            @Override public boolean onScale(ScaleGestureDetector detector){
                float factor=detector.getScaleFactor();
                if(Float.isFinite(factor)&&factor>0)zoomBy(1f/factor);
                multiple=true;return true;
            }
        });
    }
    boolean available(){return renderFailure.available();}
    private boolean canExpectFrame(SurfaceHolder holder){
        return rendererResumed&&available()&&isAttachedToWindow()&&isShown()&&getWindowVisibility()==VISIBLE&&
            holder.getSurface().isValid()&&!holder.getSurfaceFrame().isEmpty();
    }
    private void cancelFirstFrame(){
        if(firstFrameTimeout!=null)ui.removeCallbacks(firstFrameTimeout);
        firstFrameTimeout=null;
        watchedWidth=watchedHeight=0;
        renderFailure.cancelFrameDeadline();
    }
    private void watchFirstFrame(SurfaceHolder holder){
        Rect frame=holder.getSurfaceFrame();
        watchFirstFrame(holder,frame.width(),frame.height());
    }
    private void watchFirstFrame(SurfaceHolder holder,int width,int height){
        if(!canExpectFrame(holder)||width<=0||height<=0){cancelFirstFrame();return;}
        if(width==watchedWidth&&height==watchedHeight)return;
        cancelFirstFrame();
        watchedWidth=width;watchedHeight=height;
        // Publish before the framework can draw. A queued GL event might run
        // only after the first clear and an expensive first mesh upload.
        RenderFailure.FrameDeadline frame=renderFailure.awaitFrame(width,height);
        firstFrameTimeout=()->{firstFrameTimeout=null;frame.expire(canExpectFrame(holder));};
        ui.postDelayed(firstFrameTimeout,FIRST_FRAME_GRACE_MS);
    }
    @Override public void surfaceCreated(SurfaceHolder holder){
        watchFirstFrame(holder);
        super.surfaceCreated(holder);
    }
    @Override public void surfaceChanged(SurfaceHolder holder,int format,int width,int height){
        watchFirstFrame(holder,width,height);
        super.surfaceChanged(holder,format,width,height);
    }
    @Override public void surfaceDestroyed(SurfaceHolder holder){
        cancelFirstFrame();
        super.surfaceDestroyed(holder);
    }
    @Override public void onResume(){
        rendererResumed=true;
        watchFirstFrame(getHolder());
        super.onResume();
    }
    @Override public void onPause(){
        rendererResumed=false;
        cancelFirstFrame();
        super.onPause();
    }
    @Override protected void onVisibilityChanged(View changedView,int visibility){
        if(renderFailure!=null&&!isShown())cancelFirstFrame();
        super.onVisibilityChanged(changedView,visibility);
    }
    @Override public void surfaceRedrawNeededAsync(SurfaceHolder holder,Runnable drawingFinished){
        // GLSurfaceView does not finish this callback if EGL setup terminates
        // its thread. Leaving it pending also strands the window's first draw.
        Runnable completion=renderFailure.trackDraw(drawingFinished);
        if(!available()||Build.VERSION.SDK_INT<26){completion.run();return;}
        super.surfaceRedrawNeededAsync(holder,completion);
    }
    @Override protected void onAttachedToWindow(){
        super.onAttachedToWindow();
        // A real detach/reattach creates a new GL thread; rotation does not.
        super.queueEvent(renderFailure::protectCurrentThread);
    }
    @Override protected void onDetachedFromWindow(){
        cancelFirstFrame();
        super.onDetachedFromWindow();
    }
    @Override public void queueEvent(Runnable task){
        if(renderFailure==null||available())super.queueEvent(()->{if(renderFailure==null||available())task.run();});
    }
    @Override public void requestRender(){if(renderFailure==null||available())super.requestRender();}
    void setScene(PreparedScene v,int x,int y,int revision,int[] people,Runnable ready,Runnable failed){
        queueEvent(()->scene.setScene(v,x,y,revision,people,ready,failed));requestRender();
    }
    void select(int x,int y){
        queueEvent(()->{scene.selX=x;scene.selY=y;});requestRender();
    }
    void player(int x,int y){playerTile(x*18+2,y*18+2,0);}
    void playerTile(int x,int y,int ms){long issued=SystemClock.uptimeMillis();queueEvent(()->scene.movePlayer(x,y,ms,issued));requestRender();}
    void followPlayer(boolean follow){queueEvent(()->scene.setFollow(follow));requestRender();}
    void appearance(AvatarStyle style){queueEvent(()->scene.setAppearance(style));requestRender();}
    void residentSeed(int seed){queueEvent(()->scene.setResidentSeed(seed));requestRender();}
    void residents(int[] people,int revision){
        crowdPresent=people!=null&&people.length>0;
        queueEvent(()->scene.setResidents(people,revision));refreshCrowdTimer();requestRender();
    }
    private void refreshCrowdTimer(){ui.removeCallbacks(crowdTick);if(crowdActive&&crowdPresent)ui.postDelayed(crowdTick,CROWD_FRAME_MS);}
    void setCrowdActive(boolean active){
        active=active&&available();
        if(crowdActive==active)return;
        final boolean moving=active;
        crowdActive=moving;queueEvent(()->scene.setCrowdAnimation(moving));refreshCrowdTimer();requestRender();
    }
    void setClock(int minute){
        if(lastClock==minute)return;lastClock=minute;
        float[] lighting=NeighborhoodMotion.light(minute);
        queueEvent(()->scene.lighting=lighting);requestRender();
    }
    void zoomBy(float factor){
        queueEvent(()->scene.zoom(factor));requestRender();
    }
    void resetCamera(){
        queueEvent(()->{scene.yaw=42;scene.pitch=49;scene.distance=48;});requestRender();
    }
    void openStreetView(){
        queueEvent(()->{scene.yaw=42;scene.pitch=36;scene.distance=36;});requestRender();
    }
    @Override public boolean onTouchEvent(MotionEvent event){
        if(!available())return false;
        scale.onTouchEvent(event);
        float x=event.getX(),y=event.getY();
        switch(event.getActionMasked()){
            case MotionEvent.ACTION_DOWN:
                startX=lastX=x;startY=lastY=y;dragged=multiple=false;return true;
            case MotionEvent.ACTION_POINTER_DOWN:
            case MotionEvent.ACTION_POINTER_UP:
                multiple=true;dragged=true;lastX=x;lastY=y;return true;
            case MotionEvent.ACTION_MOVE:
                float dx=x-lastX,dy=y-lastY;lastX=x;lastY=y;
                float slop=6*getResources().getDisplayMetrics().density;
                if(Math.abs(x-startX)>slop||Math.abs(y-startY)>slop)dragged=true;
                if(dragged&&!multiple&&!scale.isInProgress()){
                    queueEvent(()->{scene.yaw=(scene.yaw-dx*.32f)%360;scene.pitch=Math.max(24,Math.min(76,scene.pitch+dy*.23f));});
                    requestRender();
                }return true;
            case MotionEvent.ACTION_UP:
                if(!dragged&&!multiple){
                    queueEvent(()->scene.pick(x,y));performClick();
                }return true;
            case MotionEvent.ACTION_CANCEL:dragged=multiple=true;return true;
            default:return true;
        }
    }
    @Override public boolean performClick(){super.performClick();return true;}

    private static EGLConfig chooseDepthConfig(EGL10 egl,EGLDisplay display){
        // Prefer 24-bit depth on devices that support it; retain RGB565/16
        // fallback instead of preventing older phones from starting.
        int[][] choices={{8,8,8,24},{8,8,8,16},{5,6,5,16}};
        for(int[] c:choices){
            int[] attrs={EGL10.EGL_RED_SIZE,c[0],EGL10.EGL_GREEN_SIZE,c[1],EGL10.EGL_BLUE_SIZE,c[2],
                EGL10.EGL_DEPTH_SIZE,c[3],0x3040,4,EGL10.EGL_SURFACE_TYPE,4,EGL10.EGL_NONE};
            EGLConfig[] cfg=new EGLConfig[1];int[] n=new int[1];
            if(egl.eglChooseConfig(display,attrs,cfg,1,n)&&n[0]>0)return cfg[0];
        }
        throw new IllegalArgumentException("No GLES2 configuration with a depth buffer");
    }
    private int loadCityTexture(){return CitySurfaceTexture.load(getContext().getAssets());}
    private int loadGroundTexture(){return CitySurfaceTexture.loadGround();}
    private final class SceneRenderer implements Renderer {
        private static final String VS=
            "attribute vec3 aPosition;attribute vec3 aColor;attribute float aLimb;attribute float aSurface;uniform mat4 uVP;uniform vec3 uEye;uniform vec3 uOffset;uniform vec4 uPose;uniform lowp float uActors;uniform vec3 uTint;"+
            "varying mediump vec2 vUV;varying mediump float vMaterial;varying lowp vec4 vWeights;varying mediump vec3 vColor;varying mediump float vDist;varying mediump vec3 vPosition;"+
            "void main(){vec3 p=aPosition;vMaterial=aSurface;if(uActors<.5){"+
            "float tag=max(aSurface-1.,0.);float kind=floor(tag*.5);float axis=mod(tag,2.);"+
            "vec2 groundUV=mix(p.xz,p.zx,axis);vec2 wallUV=vec2(groundUV.x,-p.y);vUV=mix(groundUV*.5,wallUV*(kind<2.5?1.:.5),step(2.,kind));"+
            "vWeights=max(vec4(0.),vec4(1.)-abs(vec4(0.,1.,2.,3.)-kind))*step(.5,aSurface);"+
            "if(aSurface>8.5){vUV=p.xz/6.;vWeights=max(vec4(0.),vec4(1.)-abs(vec4(9.,10.,11.,12.)-aSurface));}"+
            "}else{vUV=vec2(0.);vWeights=vec4(0.);"+
            // One pose per actor. Shorten the stance when the feet spread.
            "float side=sign(aLimb),s=uPose.z,drop=.32*s*s;"+
            "if(abs(aLimb)>1.5){float a=-side*s,c=sqrt(1.-s*s);p.y-=1.32;p.yz=vec2(c*p.y-a*p.z,a*p.y+c*p.z);p.y+=1.32-drop;}"+
            // Keep soles horizontal. Bend the passing knee and leave the
            // supporting shoe at ground height throughout the step.
            "else if(abs(aLimb)>.5){float foot=clamp((.76-p.y)/.60,0.,1.);float lift=max(0.,side*uPose.w);"+
            "p.z+=foot*(4.*(1.-foot)*lift-side*s*.76);p.y+=mix(-drop,lift,foot);}else{p.y-=drop;}"+
            // Transfer weight toward the supporting leg, keeping both
            // shoes anchored. The shoulders counter-rotate with the hips.
            "p.x-=.30*uPose.w*clamp((aPosition.y-.16)/.60,0.,1.);"+
            "p.z+=.18*s*aPosition.x*clamp((aPosition.y-.76)/.55,0.,1.);"+
            "p.xz=vec2(dot(uPose.xy,p.xz),dot(vec2(-uPose.y,uPose.x),p.xz));}"+
            "p+=uOffset;gl_Position=uVP*vec4(p,1.);vColor=aColor*uTint;vDist=length(p-uEye);vPosition=p;}";
        private static final String FS=
            "precision mediump float;uniform sampler2D uSurfaces;varying mediump vec2 vUV;varying mediump float vMaterial;varying lowp vec4 vWeights;varying mediump vec3 vColor;varying mediump float vDist;varying mediump vec3 vPosition;"+
            "uniform vec2 uSelection;uniform float uSelected;uniform vec3 uSky;uniform vec3 uPlayer;uniform float uPlayerVisible;uniform vec2 uCoverage;uniform vec2 uCoverageOrigin;"+
            "uniform lowp float uActors;uniform vec3 uContact;uniform sampler2D uGround;uniform sampler2D uSun;"+
            "uniform float uDay;"+
            "void main(){vec3 c=vColor;if(uActors<.5){vec2 q=abs(vPosition.xz-uSelection);float sel=uSelected*(1.-step(9.,max(q.x,q.y)));"+
            // Use stable world coordinates for ground and shadow UVs. Both
            // textures use linear filtering and the ground detail has mipmaps.
            "vec4 facade=texture2D(uSurfaces,vUV)-vec4(.70);vec4 land=texture2D(uGround,vUV)-vec4(.50);"+
            "float grain=dot(mix(facade*1.35,land*.82,step(8.5,vMaterial)),vWeights);c*=1.+grain;"+
            "if(vMaterial>13.5&&vMaterial<15.5){"+
            "float glint=.5+.5*sin(vPosition.y*3.2);c=mix(c,uSky,.12+.27*glint);"+
            "c=mix(c,vec3(1.,.76,.39)*(.83+.17*glint),step(14.5,vMaterial)*(1.-uDay));}"+
            "c=mix(c,vec3(.99,.85,.49),sel*.14);vec2 p=abs(vPosition.xz-uPlayer.xz);float d=max(p.x,p.y);"+
            "float nearGround=1.-smoothstep(.18,.45,abs(vPosition.y-uPlayer.y));float edge=uPlayerVisible*step(7.9,d)*(1.-step(9.,d))*nearGround;"+
            "c=mix(c,vec3(.35,.95,.80),edge*.7);"+
            // A soft contact shadow follows the interpolated position on
            // slopes. Reject surfaces above the feet, including roofs.
            "vec2 delta=clamp((vPosition.xz-uContact.xz)*vec2(1.45,2.),-1.,1.);"+
            "float shade=max(0.,1.-dot(delta,delta));c*=1.-.29*shade*shade*(1.-smoothstep(.07,.32,abs(vPosition.y-uContact.y)));}"+
            // Match the worker's shear. A soft depth threshold avoids hard
            // steps from the 8-bit map. Include residents and the player.
            "vec2 sunUV=.5+(vPosition.xz+vPosition.y*vec2(.506,.434))*(2.5/512.);"+
            "float caster=texture2D(uSun,sunUV).r*63.75;"+
            "float receive=max(uActors,max(step(8.5,vMaterial)*(1.-step(12.5,vMaterial)),step(15.5,vMaterial)));"+
            "float shadow=receive*smoothstep(.25,1.25,caster-vPosition.y)*(.30+.70*uDay);"+
            "c*=1.-vec3(.33,.28,.20)*shadow;"+
            "vec2 coverage=abs(vPosition.xz-uCoverageOrigin);float boundary=smoothstep(uCoverage.x,uCoverage.y,max(coverage.x,coverage.y));float f=max(smoothstep(85.,172.,vDist),boundary);"+
            "gl_FragColor=vec4(mix(c,uSky,f),1.);}";
        private final Picker picker;
        private final float[] projection=new float[16],view=new float[16],vp=new float[16],inverse=new float[16];
        private float[] mesh=new float[0];
        private PreparedScene pendingMesh;
        private int[] pendingResidents;
        private GroundIndex groundIndex;
        private RayIndex rayIndex;
        private float[] lighting=NeighborhoodMotion.light(600);
        private final NeighborhoodMotion.LaneClock crowdClock=new NeighborhoodMotion.LaneClock();
        private final float[] lanePose=new float[4],walkPose=new float[2];
        void setCrowdAnimation(boolean moving){crowdClock.setActive(moving,SystemClock.uptimeMillis());}
        private float groundAt(float x,float z){return groundIndex==null?ActorMesh.ground(mesh,x,z):groundIndex.height(x,z);}
        private int pendingX,pendingY,pendingRevision,revision;
        private Runnable pendingReady,pendingFailure,activeFailure;
        private int originX,originY,selX=Integer.MIN_VALUE,selY,width,height,program,vbo;
        private int cityTexture,groundTexture,sunTexture,aSurface,uSurfaces,uGround,uSun,uDay;
        private ByteBuffer committedSun;
        private final ByteBuffer emptySun=ByteBuffer.allocateDirect(4);
        private int uploadSun(ByteBuffer pixels){
            int[] id=new int[1];
            int side=pixels==null?1:PreparedScene.SUN_SIZE;
            GLES20.glGenTextures(1,id,0);
            GLES20.glBindTexture(GLES20.GL_TEXTURE_2D,id[0]);
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_MAG_FILTER,GLES20.GL_LINEAR);
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_MIN_FILTER,GLES20.GL_LINEAR);
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_WRAP_S,GLES20.GL_CLAMP_TO_EDGE);
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_WRAP_T,GLES20.GL_CLAMP_TO_EDGE);
            GLES20.glTexImage2D(GLES20.GL_TEXTURE_2D,0,GLES20.GL_LUMINANCE,side,side,0,
                GLES20.GL_LUMINANCE,GLES20.GL_UNSIGNED_BYTE,pixels==null?emptySun:pixels);
            if(GLES20.glGetError()==GLES20.GL_NO_ERROR)return id[0];
            GLES20.glDeleteTextures(1,id,0);
            return 0;
        }
        private int aPosition,aColor,aLimb,uVP,uEye,uSelection,uSelected,uSky,uPlayer,uPlayerVisible,uOffset,uPose,uContact,uActors,uTint,uCoverage,uCoverageOrigin;
        private final class AvatarModel {
            final FloatBuffer buffer;final int count;
            AvatarModel(AvatarStyle appearance,boolean detailed){
                float[] data=AvatarMesh.create(appearance,detailed);
                buffer=ByteBuffer.allocateDirect(data.length*4).order(ByteOrder.nativeOrder()).asFloatBuffer();
                buffer.put(data).flip();count=data.length/AvatarMesh.STRIDE;
            }
        }
        private AvatarModel playerModel;
        private int playerStyle=-1,residentSeed;
        private AvatarModel[] residentModels=new AvatarModel[0];
        private java.util.HashMap<Integer,AvatarModel> residentCache=new java.util.HashMap<>();
        void setAppearance(AvatarStyle style){
            if(playerModel!=null&&playerStyle==style.encode())return;
            try{AvatarModel next=new AvatarModel(style,true);playerModel=next;playerStyle=style.encode();}
            catch(OutOfMemoryError ex){/* Keep the last valid character. */}
        }
        void setResidentSeed(int seed){if(residentSeed!=seed){residentSeed=seed;rebuildResidents();}}
        private void rebuildResidents(){
            java.util.HashMap<Integer,AvatarModel> next=new java.util.HashMap<>();AvatarModel[] models=new AvatarModel[residents.length/3];
            for(int i=0;i<models.length;i++){
                AvatarStyle style=AvatarStyle.resident(residentSeed,residents[i*3+2]);int key=style.encode();
                AvatarModel model=next.get(key);if(model==null)model=residentCache.get(key);
                if(model==null)try{model=new AvatarModel(style,false);}catch(OutOfMemoryError ex){continue;}
                next.put(key,model);models[i]=model;
            }
            residentCache=next;residentModels=models;
        }
        private int[] residents=new int[0];
        private final float[] residentY=new float[16];
        private int residentsRevision=-1,residentGroundRevision=-1;
        // Published by GL for the UI crowd timer. -1 means not tested yet.
        private volatile int residentLanes=-1;
        void setResidents(int[] people,int id){
            if(people==null||people.length%3!=0||people.length>48)return;
            if(residentsRevision==id&&java.util.Arrays.equals(residents,people))return;
            residents=people;residentsRevision=id;residentGroundRevision=-1;rebuildResidents();
        }
        private int actorX=-1,actorY=-1,actorRevision=-1,actorFromX=-1,actorFromY=-1;
        private float groundFrom=Float.POSITIVE_INFINITY,groundTo=Float.POSITIVE_INFINITY;
        private int playerX=-1,playerY=-1,fromX=-1,fromY=-1;
        private long stepStart;
        private int stepMs;
        private final SceneCoverage.FollowState follow=new SceneCoverage.FollowState();
        void setFollow(boolean enabled){follow.request(enabled);}
        void zoom(float factor){distance=follow.zoom(factor,distance);}
        private float actorPX,actorPZ,actorPY,facing,facingFrom,facingTo;
        private boolean actorVisible,animating;
        void movePlayer(int x,int y,int ms,long issued){
            float prior=NeighborhoodMotion.walkFacing(facingFrom,facingTo,NeighborhoodMotion.walkProgress(stepStart,issued,stepMs));
            boolean adjacent=playerX>=0&&Math.abs(x-playerX)+Math.abs(y-playerY)==1;
            boolean walking=adjacent&&ms>0;
            fromX=walking?playerX:x;fromY=walking?playerY:y;
            facingFrom=prior;facingTo=walking?(float)Math.atan2(x-playerX,y-playerY):prior;
            playerX=x;playerY=y;stepMs=walking?ms:0;stepStart=issued;
        }
        private void actorPose(){
            actorVisible=playerX>=0&&playerY>=0&&Math.abs(playerX/18-originX)<=4&&Math.abs(playerY/18-originY)<=4;
            animating=false;if(!actorVisible)return;
            int baseX=originX*18+9,baseY=originY*18+9;
            if(actorRevision!=revision||actorX!=playerX||actorY!=playerY||actorFromX!=fromX||actorFromY!=fromY){
                float old=groundTo;
                boolean reuse=actorRevision==revision&&actorX==fromX&&actorY==fromY;
                groundFrom=reuse?old:groundAt(fromX-baseX+.5f,fromY-baseY+.5f);
                groundTo=fromX==playerX&&fromY==playerY?groundFrom:groundAt(playerX-baseX+.5f,playerY-baseY+.5f);
                actorX=playerX;actorY=playerY;actorFromX=fromX;actorFromY=fromY;actorRevision=revision;
            }
            if(!Float.isFinite(groundFrom)||!Float.isFinite(groundTo)){actorVisible=false;return;}
            float t=NeighborhoodMotion.walkProgress(stepStart,SystemClock.uptimeMillis(),stepMs);
            facing=NeighborhoodMotion.walkFacing(facingFrom,facingTo,t);
            actorPX=fromX-baseX+.5f+(playerX-fromX)*t;actorPZ=fromY-baseY+.5f+(playerY-fromY)*t;
            actorPY=groundFrom+(groundTo-groundFrom)*t;
            // Follow the visible triangular ground during a stride, not
            // an imaginary straight line between tile centre elevations.
            if(stepMs>0&&groundIndex!=null){float h=groundAt(actorPX,actorPZ);if(Float.isFinite(h))actorPY=h;}
            animating=t<1f;
            NeighborhoodMotion.walkPose(t,playerX+playerY,walkPose);
        }
        private boolean dirty=true,validMatrix,inverseDirty;
        private final CameraCache cameraCache=new CameraCache();
        private void invalidateCamera(){cameraCache.invalidate();validMatrix=false;inverseDirty=true;}
        private ByteBuffer committedGpu;
        private float targetY=0;
        float yaw=42,pitch=49,distance=48;
        SceneRenderer(Picker pick){picker=pick;}
        void setScene(PreparedScene v,int x,int y,int id,int[] people,Runnable ready,Runnable failed){
            if(v==null||v.mesh.length==0||v.mesh.length%18!=0||people==null||people.length%3!=0||people.length>48){if(failed!=null)ui.post(failed);return;}
            pendingMesh=v;pendingX=x;pendingY=y;pendingRevision=id;
            pendingResidents=people;
            pendingReady=ready;pendingFailure=failed;dirty=true;
        }
        private void uploadScene(){
            float[] next=pendingMesh!=null?pendingMesh.mesh:mesh;
            if(next.length==0){dirty=false;return;}
            int[] buffers=new int[1];boolean ok=false;
            ByteBuffer sun=pendingMesh!=null?pendingMesh.sun:committedSun;
            int nextSun=0;
            // Never replace a valid GPU buffer until the new upload succeeds.
            // The second buffer exists only for the duration of a scene swap.
            try{
                ByteBuffer upload=pendingMesh!=null?pendingMesh.gpu:committedGpu;
                for(int i=0;i<8&&GLES20.glGetError()!=GLES20.GL_NO_ERROR;i++){}
                GLES20.glGenBuffers(1,buffers,0);
                GLES20.glBindBuffer(GLES20.GL_ARRAY_BUFFER,buffers[0]);
                GLES20.glBufferData(GLES20.GL_ARRAY_BUFFER,upload.remaining(),upload,GLES20.GL_STATIC_DRAW);
                if(buffers[0]!=0&&GLES20.glGetError()==GLES20.GL_NO_ERROR){
                    nextSun=uploadSun(sun);
                    if(nextSun==0&&sun!=null)nextSun=uploadSun(null);
                    ok=nextSun!=0;
                }
            }catch(OutOfMemoryError ex){ok=false;}
            if(ok){
                if(vbo!=0)GLES20.glDeleteBuffers(1,new int[]{vbo},0);
                if(sunTexture!=0)GLES20.glDeleteTextures(1,new int[]{sunTexture},0);
                sunTexture=nextSun;committedSun=sun;
                vbo=buffers[0];
                if(pendingMesh!=null){
                    mesh=next;committedGpu=pendingMesh.gpu;originX=pendingX;originY=pendingY;revision=pendingRevision;
                    groundIndex=pendingMesh.ground;rayIndex=pendingMesh.ray;residentGroundRevision=-1;
                    // The first frame of a new neighborhood must include its
                    // population. Its UI-ready callback runs after this draw.
                    setResidents(pendingResidents,revision);
                    activeFailure=pendingFailure;invalidateCamera();
                    float low=Float.POSITIVE_INFINITY;
                    for(int i=0;i<mesh.length;i+=6)
                        if(Math.abs(mesh[i])<=10&&Math.abs(mesh[i+2])<=10)low=Math.min(low,mesh[i+1]);
                    targetY=Float.isFinite(low)?low+1f:1f;
                    renderFailure.ready(pendingReady);
                }
            }else{
                if(buffers[0]!=0)GLES20.glDeleteBuffers(1,buffers,0);
                Runnable failure=pendingMesh!=null?pendingFailure:activeFailure;
                if(failure!=null)ui.post(failure);
            }
            pendingMesh=null;pendingResidents=null;pendingReady=null;pendingFailure=null;dirty=false;
        }
        private int shader(int type,String source){
            int id=GLES20.glCreateShader(type);GLES20.glShaderSource(id,source);GLES20.glCompileShader(id);
            int[] ok=new int[1];GLES20.glGetShaderiv(id,GLES20.GL_COMPILE_STATUS,ok,0);
            if(ok[0]==0){String error=GLES20.glGetShaderInfoLog(id);GLES20.glDeleteShader(id);throw new IllegalStateException(error);}
            return id;
        }
        @Override public void onSurfaceCreated(GL10 gl,EGLConfig cfg){
            if(!available())return;
            program=0;
            int vs=0,fs=0;
            try{
            vs=shader(GLES20.GL_VERTEX_SHADER,"shader".equals(debugFailure)?"invalid shader for debug failure test":VS);
            fs=shader(GLES20.GL_FRAGMENT_SHADER,"link".equals(debugFailure)?
                "precision mediump float;varying mediump vec4 vColor;void main(){gl_FragColor=vColor;}":FS);
            program=GLES20.glCreateProgram();GLES20.glAttachShader(program,vs);GLES20.glAttachShader(program,fs);GLES20.glLinkProgram(program);
            int[] ok=new int[1];GLES20.glGetProgramiv(program,GLES20.GL_LINK_STATUS,ok,0);
            if(ok[0]==0)throw new IllegalStateException(GLES20.glGetProgramInfoLog(program));
            cityTexture=loadCityTexture();groundTexture=loadGroundTexture();sunTexture=0;
            uGround=GLES20.glGetUniformLocation(program,"uGround");uSun=GLES20.glGetUniformLocation(program,"uSun");
            uDay=GLES20.glGetUniformLocation(program,"uDay");
            aSurface=GLES20.glGetAttribLocation(program,"aSurface");uSurfaces=GLES20.glGetUniformLocation(program,"uSurfaces");
            aPosition=GLES20.glGetAttribLocation(program,"aPosition");aColor=GLES20.glGetAttribLocation(program,"aColor");aLimb=GLES20.glGetAttribLocation(program,"aLimb");
            uVP=GLES20.glGetUniformLocation(program,"uVP");uEye=GLES20.glGetUniformLocation(program,"uEye");
            uSelection=GLES20.glGetUniformLocation(program,"uSelection");uSelected=GLES20.glGetUniformLocation(program,"uSelected");
            uSky=GLES20.glGetUniformLocation(program,"uSky");
            uPlayer=GLES20.glGetUniformLocation(program,"uPlayer");uPlayerVisible=GLES20.glGetUniformLocation(program,"uPlayerVisible");
            uContact=GLES20.glGetUniformLocation(program,"uContact");uActors=GLES20.glGetUniformLocation(program,"uActors");
            uOffset=GLES20.glGetUniformLocation(program,"uOffset");uPose=GLES20.glGetUniformLocation(program,"uPose");uTint=GLES20.glGetUniformLocation(program,"uTint");
            uCoverage=GLES20.glGetUniformLocation(program,"uCoverage");
            uCoverageOrigin=GLES20.glGetUniformLocation(program,"uCoverageOrigin");
            if(playerModel==null)setAppearance(AvatarStyle.defaults());
            vbo=0;dirty=true;invalidateCamera();actorRevision=-1;
            GLES20.glEnable(GLES20.GL_DEPTH_TEST);GLES20.glDepthFunc(GLES20.GL_LEQUAL);
            GLES20.glDisable(GLES20.GL_BLEND);GLES20.glDisable(GLES20.GL_CULL_FACE);
            }catch(RuntimeException|OutOfMemoryError error){
                if(program!=0)GLES20.glDeleteProgram(program);
                program=0;invalidateCamera();renderFailure.fail(error);
            }finally{
                if(vs!=0)GLES20.glDeleteShader(vs);
                if(fs!=0)GLES20.glDeleteShader(fs);
            }
        }
        @Override public void onSurfaceChanged(GL10 gl,int w,int h){
            if(!available())return;
            width=w;height=h;GLES20.glViewport(0,0,w,h);invalidateCamera();
        }
        @Override public void onDrawFrame(GL10 gl){
            if(!available())return;
            RenderFailure.FrameDeadline firstFrame=renderFailure.frameAtDrawStart(width,height);
            GLES20.glClearColor(lighting[0],lighting[1],lighting[2],1);GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT|GLES20.GL_DEPTH_BUFFER_BIT);
            if(width<=0||height<=0)return;
            if(firstFrame!=null)firstFrame.completed();
            if(dirty)uploadScene();
            if(vbo==0||mesh.length==0)return;
            GLES20.glBindBuffer(GLES20.GL_ARRAY_BUFFER,vbo);
            actorPose();
            boolean following=follow.active(actorVisible,actorPX,actorPZ);
            // Enter Walk mode only once its mesh can support the follow view.
            // Keep an unrelated old overview at its prior zoom while loading;
            // preserve any pinch input intended for the pending follow camera.
            distance=follow.activate(following,distance);
            float tx=following?actorPX:0,tz=following?actorPZ:0,ty=following?actorPY+1f:targetY;
            float cameraDistance=SceneCoverage.distance(distance,width,height,yaw,pitch,tx,tz,following);
            float yr=(float)Math.toRadians(yaw),pr=(float)Math.toRadians(pitch);
            float d=cameraDistance*(float)Math.cos(pr),ex=tx+d*(float)Math.sin(yr),ez=tz+d*(float)Math.cos(yr);
            float ey=ty+cameraDistance*(float)Math.sin(pr);
            if(cameraCache.update(width,height,ex,ey,ez,tx,ty,tz)){
                float aspect=width/(float)height;
                Matrix.perspectiveM(projection,0,SceneCoverage.FIELD_OF_VIEW,aspect,2.5f,220);
                Matrix.setLookAtM(view,0,ex,ey,ez,tx,ty,tz,0,1,0);
                Matrix.multiplyMM(vp,0,projection,0,view,0);
                cameraCache.frustum(vp);residentLanes=-1;
                validMatrix=true;inverseDirty=true;
            }
            GLES20.glUseProgram(program);
            GLES20.glUniform1f(uDay,(lighting[4]-.52f)/.48f);
            GLES20.glActiveTexture(GLES20.GL_TEXTURE2);GLES20.glBindTexture(GLES20.GL_TEXTURE_2D,sunTexture);GLES20.glUniform1i(uSun,2);
            GLES20.glActiveTexture(GLES20.GL_TEXTURE1);GLES20.glBindTexture(GLES20.GL_TEXTURE_2D,groundTexture);GLES20.glUniform1i(uGround,1);
            GLES20.glActiveTexture(GLES20.GL_TEXTURE0);GLES20.glBindTexture(GLES20.GL_TEXTURE_2D,cityTexture);GLES20.glUniform1i(uSurfaces,0);
            GLES20.glUniformMatrix4fv(uVP,1,false,vp,0);GLES20.glUniform3f(uOffset,0,0,0);GLES20.glUniform1f(uActors,0);GLES20.glUniform3f(uTint,lighting[3],lighting[4],lighting[5]);
            GLES20.glUniform3f(uEye,ex,ey,ez);GLES20.glUniform3f(uSky,lighting[0],lighting[1],lighting[2]);
            GLES20.glUniform2f(uCoverage,SceneCoverage.fadeStart(following),SceneCoverage.halfSize(following));
            GLES20.glUniform2f(uCoverageOrigin,SceneCoverage.fogOrigin(tx,following),SceneCoverage.fogOrigin(tz,following));
            boolean selected=Math.abs((long)selX-originX)<=4&&Math.abs((long)selY-originY)<=4;
            GLES20.glUniform1f(uSelected,selected?1:0);
            GLES20.glUniform2f(uSelection,selected?(selX-originX)*18f:0,selected?(selY-originY)*18f:0);
            boolean playerHere=actorVisible;
            GLES20.glUniform3f(uContact,actorPX,playerHere&&playerModel!=null?actorPY:-100f,actorPZ);
            GLES20.glUniform1f(uPlayerVisible,playerHere&&!following?1:0);
            GLES20.glUniform3f(uPlayer,playerHere?(playerX/18-originX)*18f:0,actorPY,playerHere?(playerY/18-originY)*18f:0);
            GLES20.glDisableVertexAttribArray(aLimb);GLES20.glVertexAttrib1f(aLimb,0);
            GLES20.glEnableVertexAttribArray(aPosition);GLES20.glEnableVertexAttribArray(aColor);
            GLES20.glVertexAttribPointer(aPosition,3,GLES20.GL_FLOAT,false,16,0);
            GLES20.glVertexAttribPointer(aColor,3,GLES20.GL_UNSIGNED_BYTE,true,16,12);
            GLES20.glEnableVertexAttribArray(aSurface);
            GLES20.glVertexAttribPointer(aSurface,1,GLES20.GL_UNSIGNED_BYTE,false,16,15);
            GLES20.glDrawArrays(GLES20.GL_TRIANGLES,0,mesh.length/6);
            GLES20.glDisableVertexAttribArray(aSurface);GLES20.glVertexAttrib1f(aSurface,0);
            // All actors share material state; only vertex data and pose
            // differ. Set these once instead of repeating per model.
            if(playerHere||residents.length>0){
                GLES20.glBindBuffer(GLES20.GL_ARRAY_BUFFER,0);
                GLES20.glUniform1f(uActors,1);
                GLES20.glEnableVertexAttribArray(aLimb);
                if(playerHere)drawActor();
                drawResidents();
            }
            if(animating)WorldView3D.this.requestRender();
            GLES20.glDisableVertexAttribArray(aPosition);GLES20.glDisableVertexAttribArray(aColor);GLES20.glDisableVertexAttribArray(aLimb);
            GLES20.glBindBuffer(GLES20.GL_ARRAY_BUFFER,0);
        }
        private void bindActor(AvatarModel model){
            FloatBuffer b=model.buffer;int stride=AvatarMesh.STRIDE*4;
            b.position(0);GLES20.glVertexAttribPointer(aPosition,3,GLES20.GL_FLOAT,false,stride,b);
            b.position(3);GLES20.glVertexAttribPointer(aColor,3,GLES20.GL_FLOAT,false,stride,b);
            b.position(6);GLES20.glVertexAttribPointer(aLimb,1,GLES20.GL_FLOAT,false,stride,b);b.position(0);
        }
        private void setPose(float turn,float swing,float lift){
            GLES20.glUniform4f(uPose,(float)Math.cos(turn),(float)Math.sin(turn),swing,lift);
        }
        private void drawActor(){
            if(!actorVisible||playerModel==null)return;
            bindActor(playerModel);GLES20.glUniform3f(uOffset,actorPX,actorPY+.035f,actorPZ);
            setPose(facing,walkPose[0],walkPose[1]);
            GLES20.glDrawArrays(GLES20.GL_TRIANGLES,0,playerModel.count);
        }
        private void drawResidents(){
            if(residentsRevision!=revision||residents.length==0||residentModels.length!=residents.length/3)return;
            int baseX=originX*18+9,baseY=originY*18+9;
            if(residentGroundRevision!=revision){
                for(int i=0;i<residents.length;i+=3)
                    residentY[i/3]=groundAt(residents[i]-baseX+.5f,residents[i+1]-baseY+.5f);
                residentGroundRevision=revision;residentLanes=-1;
            }
            int lanes=residentLanes;
            if(lanes<0){
                lanes=0;
                if(groundIndex!=null)for(int i=0;i<residents.length;i+=3){
                    float x=residents[i]-baseX+.5f,z=residents[i+1]-baseY+.5f;
                    if(cameraCache.laneVisible(x,z,groundIndex.minY,groundIndex.maxY))lanes|=1<<(i/3);
                }
                residentLanes=lanes;
            }
            long now=crowdClock.time(SystemClock.uptimeMillis());
            for(int i=0;i<residents.length;i+=3){
                if(groundIndex!=null&&(lanes&(1<<(i/3)))==0)continue;
                int key=residents[i+2],style=ResidentSchedule.mix(key);
                float x=residents[i]-baseX+.5f,z=residents[i+1]-baseY+.5f,h=residentY[i/3];
                float turn=(style&3)*1.5707963f,gait=0,lift=0;
                // Separate safe x lanes, no per-frame full-mesh searches. If
                // index allocation failed, retain the static resident.
                if(crowdClock.started()&&groundIndex!=null){
                    NeighborhoodMotion.lanePose(key,now,lanePose);
                    float nextZ=z-2f+lanePose[0],nextH=groundAt(x,nextZ);
                    if(Float.isFinite(nextH)){z=nextZ;h=nextH;turn=lanePose[1];gait=lanePose[2];lift=lanePose[3];}
                }
                AvatarModel model=residentModels[i/3];if(!Float.isFinite(h)||model==null||!cameraCache.avatarVisible(x,h+.035f,z))continue;
                bindActor(model);GLES20.glUniform3f(uOffset,x,h+.035f,z);
                setPose(turn,gait,lift);
                GLES20.glDrawArrays(GLES20.GL_TRIANGLES,0,model.count);
            }
        }
        // Pick the nearest actual visible triangle, including roof and wall
        // surfaces, not a guessed coordinate on a flat ground plane.
        void pick(float sx,float sy){
            if(!validMatrix||mesh.length==0||width<=0||height<=0)return;
            // Only actual taps need the inverse. Multiple taps of the same
            // rendered view reuse it; any camera/mesh/viewport change dirties it.
            if(inverseDirty){validMatrix=Matrix.invertM(inverse,0,vp,0);inverseDirty=false;}
            if(!validMatrix)return;
            float nx=2*sx/width-1,ny=1-2*sy/height;
            float[] n={nx,ny,-1,1},f={nx,ny,1,1},a=new float[4],b=new float[4];
            Matrix.multiplyMV(a,0,inverse,0,n,0);Matrix.multiplyMV(b,0,inverse,0,f,0);
            if(Math.abs(a[3])<1e-7f||Math.abs(b[3])<1e-7f)return;
            for(int j=0;j<3;j++){a[j]/=a[3];b[j]/=b[3];}
            float dx=b[0]-a[0],dz=b[2]-a[2];
            float best=RayIndex.hit(mesh,rayIndex,a,b);
            if(best>1)return;
            int tx=originX*18+9+(int)Math.floor(a[0]+best*dx),ty=originY*18+9+(int)Math.floor(a[2]+best*dz);
            int ox=originX,oy=originY,id=revision;
            if(OutdoorPath.valid(tx,ty))ui.post(()->picker.onPick(tx/18,ty/18,tx,ty,ox,oy,id));
        }
    }
}
