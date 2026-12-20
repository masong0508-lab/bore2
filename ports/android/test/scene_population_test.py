#!/usr/bin/env python3
"""Exercise the actual SceneRenderer with a recording GLES boundary.

No Android framework or GPU is needed for this event-order regression: the
unmodified production renderer submits all draw commands, uploads and callbacks.
The negative control removes population adoption from the successful mesh
commit: the first frame then contains only terrain. Failed upload, replaced
pending requests and context recreation protect the same ownership boundary.
"""
from pathlib import Path
import subprocess,sys,tempfile
repo=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[3]
source=(repo/'ports/android/app/src/main/java/com/bore2/game/WorldView3D.java').read_text()
renderer=source[source.index('    private final class SceneRenderer'):source.rfind('\n}')]
legacy='int[] people' not in renderer[renderer.index('void setScene('):renderer.index('private void uploadScene()')]
wrapper='''package com.bore2.game;
import java.nio.*;
import java.util.*;
public final class WorldView3D {
 interface Picker {void onPick(int x,int y,int tx,int ty,int ox,int oy,int revision);}
 interface Renderer {void onSurfaceCreated(GL10 gl,EGLConfig cfg);void onSurfaceChanged(GL10 gl,int w,int h);void onDrawFrame(GL10 gl);}
 static final class GL10{} static final class EGLConfig{}
 static final class SystemClock {static long now=1000;static long uptimeMillis(){return now;}}
 static final class Matrix {
  static void perspectiveM(float[] a,int b,float c,float d,float e,float f){}
  static void setLookAtM(float[] a,int b,float c,float d,float e,float f,float g,float h,float i,float j,float k){}
  static void multiplyMM(float[] a,int b,float[] c,int d,float[] e,int f){}
  static boolean invertM(float[] a,int b,float[] c,int d){return true;}
  static void multiplyMV(float[] a,int b,float[] c,int d,float[] e,int f){}
 }
 static final class Queue {
  final ArrayDeque<Runnable> tasks=new ArrayDeque<>();
  void post(Runnable task){tasks.add(task);}
  void flush(){while(!tasks.isEmpty())tasks.remove().run();}
 }
 private final Queue ui=new Queue();
 private final RenderFailure renderFailure=new RenderFailure(ui::post,()->{},e->{throw new AssertionError(e);});
 private final String debugFailure=null;
 boolean available(){return renderFailure.available();}
 int loadCityTexture(){return 1;}
 int loadGroundTexture(){return 2;}
 void requestRender(){}
'''+renderer+'''
 static final int[] PEOPLE={1802,1802,123};
 static PreparedScene mesh(float ground){
  float[] data={-81,0,-81,1,1,1,81,0,-81,1,1,1,81,0,81,1,1,1,
                 -81,0,-81,1,1,1,81,0,81,1,1,1,-81,0,81,1,1,1};
  for(int i=1;i<data.length;i+=6)data[i]=ground;
  return PreparedScene.build(data,()->true);
 }
 int readyCount,failedCount;
 void submit(SceneRenderer scene,int x,int id,int[] people,float ground){
  SCENE_SUBMIT
 }
 static void require(boolean value,String label){if(!value)throw new AssertionError(label);}
 public static void main(String[] args){
  WorldView3D world=new WorldView3D();SceneRenderer scene=world.new SceneRenderer((a,b,c,d,e,f,g)->{});
  scene.onSurfaceCreated(null,null);scene.onSurfaceChanged(null,320,379);
  world.submit(scene,100,1,PEOPLE,0);scene.onDrawFrame(null);world.ui.flush();
  GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(GLES20.actorDraws==1,"fixture must submit one resident before rebase");
  world.submit(scene,101,2,PEOPLE,2);
  GLES20.actorDraws=0;scene.onDrawFrame(null);
  System.out.println("First rebase frame resident draw count="+GLES20.actorDraws+"; queued ready callbacks="+world.ui.tasks.size());
  require(GLES20.actorDraws==1,"mesh rebase must not omit the unchanged resident before UI-ready callback");
  world.ui.flush();GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(GLES20.actorDraws==1,"resident remains after ready callback");
  require(GLES20.lastX==-24.5f&&GLES20.lastY==2.035f&&GLES20.lastZ==-6.5f,"resident uses new origin and new ground on first frame");
  int beforeReady=world.readyCount,oldBuffer=scene.vbo,oldSun=scene.sunTexture;
  GLES20.failUpload=true;world.submit(scene,102,3,new int[]{1820,1802,234,1821,1802,345},9);
  GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(GLES20.actorDraws==1&&scene.vbo==oldBuffer,"failed upload keeps old resident and mesh");
  require(GLES20.lastX==-24.5f&&GLES20.lastY==2.035f,"failed upload keeps old origin and ground");
  world.ui.flush();require(world.readyCount==beforeReady&&world.failedCount==1,"failed upload reports failure without ready callback");
  require(scene.sunTexture==oldSun,"VBO failure retains committed shadow map");
  GLES20.failShadow=true;world.submit(scene,102,4,PEOPLE,4);scene.onDrawFrame(null);world.ui.flush();
  require(scene.vbo==oldBuffer&&scene.sunTexture==oldSun&&scene.originX==101,"shadow upload failure rolls back the whole swap");
  world.submit(scene,102,4,new int[]{1820,1802,234},4);
  world.submit(scene,103,5,new int[]{1820,1802,234,1821,1802,345},7);
  GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(GLES20.actorDraws==2&&scene.originX==103,"superseded pending handoff adopts only newest population and mesh");
  require(GLES20.lastX==-41.5f&&GLES20.lastY==7.035f,"latest resident is placed on latest ground");
  world.ui.flush();require(world.readyCount==beforeReady+1,"only latest pending ready callback runs");
  scene.onSurfaceCreated(null,null);GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(GLES20.actorDraws==2&&scene.originX==103,"GL context recreation retains committed population");
  require(scene.sunTexture!=0&&scene.sunTexture!=oldSun,"GL context recreation reuploads shadow map");
  world.submit(scene,104,6,new int[0],1);GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(GLES20.actorDraws==0&&scene.originX==104,"intentionally empty population replaces prior residents immediately");
  world.ui.flush();
  world.submit(scene,100,7,PEOPLE,3);scene.onDrawFrame(null);world.ui.flush();
  int invalidFailures=world.failedCount;
  for(int[] invalid:new int[][]{null,new int[1],new int[49],new int[51]}){
   world.submit(scene,104,8,invalid,20);GLES20.actorDraws=0;scene.onDrawFrame(null);
   require(GLES20.actorDraws==1&&scene.originX==100&&GLES20.lastY==3.035f,"invalid population must preserve valid scene and residents");
   world.ui.flush();
  }
  require(world.failedCount==invalidFailures+4,"each malformed population reports failure");
  System.out.println("Scene resident first-frame, coordinates, ground, failed upload, supersession, context recreation, empty and invalid population PASS");
  // Under an identity projection the lane at -6.5 cannot enter view.
  float[] identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  scene.setCrowdAnimation(true);
  scene.cameraCache.frustum(identity);scene.residentLanes=-1;
  GLES20.actorDraws=0;scene.drawResidents();
  require(scene.residentLanes==0&&GLES20.actorDraws==0,"no animation redraw for hidden streets");
  scene.setResidents(new int[]{1809,1809,123,1802,1802,456},7);
  scene.cameraCache.frustum(new float[]{1,0,0,0,0,1,0,0,0,0,1,0,0,-4,0,1});
  scene.drawResidents();
  require(scene.residentLanes==1&&GLES20.actorDraws==1,"roster change admits visible lane");
  scene.invalidateCamera();GLES20.actorDraws=0;scene.onDrawFrame(null);
  require(scene.residentLanes==3&&GLES20.actorDraws==2,"camera change wakes hidden lanes");
  scene.setCrowdAnimation(false);
  // Simulate a delayed GL event while the UI movement clock keeps going.
  scene.movePlayer(1802,1802,0,1000);
  SystemClock.now=1120;scene.movePlayer(1803,1802,200,1100);scene.actorPose();
  require(Math.abs(scene.actorPX-(-6.4f))<.001f&&scene.animating,"first frame samples elapsed UI time");
  require(scene.facing>0f&&scene.facing<(float)Math.PI/2,"turn blends instead of snapping");
  SystemClock.now=1200;scene.actorPose();
  require(Math.abs(scene.actorPX-(-6f))<.001f&&scene.facing==(float)Math.PI/2,"half stride and finished turn");
  world.submit(scene,101,9,PEOPLE,5);scene.onDrawFrame(null);world.ui.flush();
  require(Math.abs(scene.actorPX-(-24f))<.001f&&scene.actorPY==5f&&scene.stepStart==1100,"mesh rebase keeps active stride");
  SystemClock.now=1300;scene.actorPose();
  require(!scene.animating&&scene.actorPX==-23.5f,"arrival at original UI deadline");
  scene.movePlayer(1803,1803,200,1300);scene.actorPose();
  require(scene.facing==(float)Math.PI/2,"next turn begins at previous direction");
  SystemClock.now=1400;scene.actorPose();
  require(scene.facing==0f&&scene.actorPZ==-6f,"next stride turns toward target");
  scene.movePlayer(1803,1802,0,1400);scene.actorPose();
  require(!scene.animating&&scene.actorPZ==-6.5f,"explicit cancellation may return to last committed tile");
  System.out.println("Player renderer delayed queue, continuous turns, mesh rebase and cancellation PASS");
 }
}
'''
submit=('scene.setScene(mesh(ground),x,100,id,()->{readyCount++;scene.setResidents(people,id);},()->failedCount++);' if legacy else
        'scene.setScene(mesh(ground),x,100,id,people,()->{readyCount++;scene.setResidents(people,id);},()->failedCount++);')
wrapper=wrapper.replace('SCENE_SUBMIT',submit)
gles='''package com.bore2.game;
import java.nio.*;
final class GLES20 {
 static final int GL_ARRAY_BUFFER=1,GL_BLEND=2,GL_COLOR_BUFFER_BIT=4,GL_COMPILE_STATUS=8,GL_CULL_FACE=16,GL_DEPTH_BUFFER_BIT=32,GL_DEPTH_TEST=64,GL_FLOAT=128,GL_FRAGMENT_SHADER=256,GL_LEQUAL=512,GL_LINK_STATUS=1024,GL_NO_ERROR=0,GL_STATIC_DRAW=2048,GL_TRIANGLES=4096,GL_VERTEX_SHADER=8192;
 static final int GL_TEXTURE0=8193,GL_TEXTURE_2D=8194,GL_UNSIGNED_BYTE=8195;
 static final int GL_TEXTURE1=8196,GL_TEXTURE2=8197,GL_TEXTURE_MAG_FILTER=8198,GL_TEXTURE_MIN_FILTER=8199,
 GL_LINEAR=8200,GL_TEXTURE_WRAP_S=8201,GL_TEXTURE_WRAP_T=8202,GL_CLAMP_TO_EDGE=8203,GL_LUMINANCE=8204;
 static void glGenTextures(int n,int[] ids,int off){for(int i=0;i<n;i++)ids[off+i]=next++;}
 static void glTexParameteri(int target,int name,int value){}
 static void glTexImage2D(int target,int level,int format,int w,int h,int border,int components,int type,Buffer b){
  if(b.remaining()<w*h)throw new AssertionError("truncated shadow map");
  if(failShadow){error=99;failShadow=false;}
 }
 static boolean failShadow;
 static void glDeleteTextures(int n,int[] ids,int off){}
 static final java.util.Map<String,Integer> locations=new java.util.HashMap<>();
 static int actorDraws,bound,next=1,error;static boolean failUpload;
 static float x,y,z,lastX,lastY,lastZ;
 static void glGenBuffers(int n,int[] ids,int off){for(int i=0;i<n;i++)ids[off+i]=next++;}
 static void glBindBuffer(int target,int id){bound=id;}
 static void glBufferData(int target,int bytes,Buffer data,int usage){if(failUpload){error=99;failUpload=false;}}
 static int glGetError(){int result=error;error=0;return result;}
 static void glDrawArrays(int mode,int first,int count){if(bound==0&&count>0){actorDraws++;lastX=x;lastY=y;lastZ=z;}}
 static void glDeleteBuffers(int n,int[] ids,int off){}
 static int glCreateShader(int type){return next++;}static int glCreateProgram(){return next++;}
 static int glGetAttribLocation(int id,String name){return locations.computeIfAbsent(name,k->locations.size()+1);}
 static int glGetUniformLocation(int id,String name){return locations.computeIfAbsent(name,k->locations.size()+1);}
 static String glGetShaderInfoLog(int id){return "";}static String glGetProgramInfoLog(int id){return "";}
 static void glGetShaderiv(int a,int b,int[] out,int off){out[off]=1;}
 static void glGetProgramiv(int a,int b,int[] out,int off){out[off]=1;}
 static void glUniformMatrix4fv(int a,int b,boolean c,float[] d,int e){}
 static void glVertexAttribPointer(int a,int b,int c,boolean d,int e,int f){}
 static void glVertexAttribPointer(int a,int b,int c,boolean d,int e,Buffer f){}
 static void glUniform3f(int handle,float X,float Y,float Z){if(handle==locations.get("uOffset")){x=X;y=Y;z=Z;}}
 static void glShaderSource(int a,String b){}
'''
for name in ['glActiveTexture','glBindTexture','glUniform1i','glAttachShader','glClear','glClearColor','glCompileShader','glDeleteProgram','glDeleteShader','glDepthFunc','glDisable','glDisableVertexAttribArray','glEnable','glEnableVertexAttribArray','glLinkProgram','glUniform1f','glUniform2f','glUniform4f','glUseProgram','glVertexAttrib1f','glViewport']:
 gles+=' static void '+name+'(float... values){}\n'
gles+='}\n'
with tempfile.TemporaryDirectory(prefix='bore-renderer-') as temp:
 p=Path(temp);(p/'WorldView3D.java').write_text(wrapper);(p/'GLES20.java').write_text(gles)
 j=repo/'ports/android/app/src/main/java/com/bore2/game'
 deps=['RenderFailure','PreparedScene','GroundIndex','RayIndex','ActorMesh','AvatarStyle','AvatarMesh','NeighborhoodMotion','ResidentSchedule','Household','LifeRules','CameraCache','SceneCoverage','OutdoorPath']
 subprocess.run(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-Xlint:all','-d',str(p),str(p/'WorldView3D.java'),str(p/'GLES20.java')]+[str(j/(x+'.java')) for x in deps],check=True)
 subprocess.run(['java','-cp',str(p),'com.bore2.game.WorldView3D'],check=True)
