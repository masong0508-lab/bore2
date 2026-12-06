package com.bore2.game;

public final class SceneCoverageTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static void inside(double x,double z,String where){
        check(Math.abs(x)<=SceneCoverage.FADE_START+.001&&Math.abs(z)<=SceneCoverage.FADE_START+.001,
            where+" leaves continuously rendered terrain: "+x+", "+z);
    }
    // Trace the actual perspective camera rays to the target's ground plane.
    // This is independent of the analytic axis limits used by the camera.
    private static void coverage(float d,int w,int h,float yaw,float pitch,float tx,float tz){
        double y=Math.toRadians(yaw),p=Math.toRadians(pitch),sin=Math.sin(p),cos=Math.cos(p);
        double ex=tx+d*Math.sin(y)*cos,ey=d*sin,ez=tz+d*Math.cos(y)*cos;
        inside(ex,ez,"eye");
        double fx=tx-ex,fy=-ey,fz=tz-ez;
        double len=Math.sqrt(fx*fx+fy*fy+fz*fz);fx/=len;fy/=len;fz/=len;
        double rx=-fz,rz=fx,rl=Math.hypot(rx,rz);rx/=rl;rz/=rl;
        double ux=-rz*fy,uy=rz*fx-rx*fz,uz=rx*fy;
        double half=Math.tan(Math.toRadians(SceneCoverage.FIELD_OF_VIEW/2));
        for(int row=-1;row<=0;row++)for(int side=-1;side<=1;side+=2){
            double x=fx+side*half*w/h*rx+row*half*ux;
            double Y=fy+row*half*uy,z=fz+side*half*w/h*rz+row*half*uz;
            check(Y<0,"foreground ray must point toward ground");
            double t=-ey/Y;inside(ex+x*t,ez+z*t,"foreground ray");
        }
    }
    private static final float[][] REBASES={
        {17.5f,-.5f,18,0},{-17.5f,.5f,-18,0},{-.5f,17.5f,0,18},{.5f,-17.5f,0,-18},
        {20.5f,6.5f,36,0},{-20.5f,-6.5f,-36,0},{6.5f,20.5f,0,36},{-6.5f,-20.5f,0,-36},
        {26.5f,26.5f,18,18},{-26.5f,-26.5f,-18,-18},{20.5f,20.5f,36,36},{-20.5f,-20.5f,-36,-36}
    };
    private static double[] eye(float requested,float pitch,float[] rebase,boolean after){
        float ox=after?rebase[2]:0,oz=after?rebase[3]:0,tx=rebase[0]-ox,tz=rebase[1]-oz;
        float d=SceneCoverage.distance(requested,1280,512,42,pitch,tx,tz,true);
        double yaw=Math.toRadians(42),p=Math.toRadians(pitch);
        return new double[]{ox+tx+d*Math.cos(p)*Math.sin(yaw),d*Math.sin(p),oz+tz+d*Math.cos(p)*Math.cos(yaw)};
    }
    private static void rebaseCamera(){
        for(float pitch:new float[]{24,49,76})for(float requested:new float[]{22,48,105})for(float[] rebase:REBASES){
            double[] before=eye(requested,pitch,rebase,false),after=eye(requested,pitch,rebase,true);
            for(int i=0;i<3;i++)check(Math.abs(before[i]-after[i])<.00001,
                "mesh rebase moves physical camera: pitch="+pitch+" request="+requested+" axis="+i+" "+before[i]+" -> "+after[i]);
        }
    }
    private static float fog(float x,float z,float tx,float tz,boolean following){
        float edge=Math.max(Math.abs(x-SceneCoverage.fogOrigin(tx,following)),Math.abs(z-SceneCoverage.fogOrigin(tz,following)));
        float start=SceneCoverage.fadeStart(following),end=SceneCoverage.halfSize(following);
        float t=Math.max(0,Math.min(1,(edge-start)/(end-start)));
        return t*t*(3-2*t);
    }
    private static void rebaseFog(){
        for(float[] r:REBASES)for(float x=-80.5f;x<=80.5f;x++)for(float z=-80.5f;z<=80.5f;z++){
            float before=fog(x,z,r[0],r[1],true),after=fog(x-r[2],z-r[3],r[0]-r[2],r[1]-r[3],true);
            check(before==after,"same world point changes fog on mesh rebase: "+x+","+z+" "+before+" -> "+after);
            if(Math.abs(x-r[2])>81||Math.abs(z-r[3])>81)
                check(before==1,"departing geometry must already be fully faded");
            if(Math.abs(x+r[2])>81||Math.abs(z+r[3])>81)
                check(fog(x,z,r[0]-r[2],r[1]-r[3],true)==1,"newly loaded geometry must still be fully faded");
        }
    }
    private static void followLifecycle(){
        SceneCoverage.FollowState f=new SceneCoverage.FollowState();
        check(!f.active(true,0,0),"overview never uses follow coverage");
        f.request(true);
        check(!f.active(false,0,0)&&!f.active(true,27,0)&&!f.active(true,0,-27),"old or missing actor mesh cannot activate follow");
        check(f.activate(false,48)==48,"incompatible old overview retains its zoom");
        check(f.zoom(2,48)==48,"pinch while pending does not move unrelated old overview");
        check(f.active(true,26.5f,-26.5f),"compatible mesh activates follow");
        check(f.activate(true,48)==44,"first compatible frame applies queued follow zoom once");
        float requested=f.zoom(10,44);
        check(requested==105,"full pinch request is retained");
        for(float[] r:REBASES){
            check(f.active(true,r[0]-r[2],r[1]-r[3]),"rebased walking offset remains compatible");
            check(f.activate(true,requested)==requested,"later mesh swaps never reset requested zoom");
        }
        f.request(true);check(f.activate(true,requested)==105,"repeated follow request is not a new activation");
        f.request(false);check(!f.active(true,0,0)&&f.activate(false,48)==48,"cancel follow restores ordinary overview behavior");
        f.request(true);check(f.activate(true,48)==22,"new walk mode starts at normal22 once ready");
        f.request(false);f.request(true);f.zoom(2,48);f.request(false);
        check(f.activate(false,48)==48,"cancel before activation leaves overview unchanged");
    }
    public static void main(String[] args){
        int failures=0;
        try{rebaseCamera();}catch(AssertionError failure){System.err.println(failure.getMessage());failures++;}
        try{rebaseFog();}catch(AssertionError failure){System.err.println(failure.getMessage());failures++;}
        check(failures==0,"camera/fog rebase continuity failures: "+failures);
        followLifecycle();
        check(SceneCoverage.HALF_SIZE==81&&SceneCoverage.FADE_START==72,"native mesh coverage uses nine 18-tile blocks");
        check(SceneCoverage.halfSize(true)==54.5f&&SceneCoverage.fadeStart(true)==45.5f,"fixed follow coverage leaves complete walking margin");
        check(SceneCoverage.canFollow(-26.5f,26.5f)&&!SceneCoverage.canFollow(26.5001f,0)&&!SceneCoverage.canFollow(0,-26.5001f),"off-centre old overview cannot activate the bounded follow view");
        int[][] sizes={{360,800},{1080,1920},{1280,512},{1920,1080},{800,360}};
        float[] pitches={24,35,49,65,76},yaws={0,42,90,135,180,225,270,315};
        float[] follow={-26.5f,-18,0,18,26.5f}; // Full 3 by 3 walking window before recentering.
        int n=0;
        for(int[] size:sizes)for(float pitch:pitches)for(float yaw:yaws)for(float x:follow)for(float z:follow){
            float last=0;
            for(boolean following:new boolean[]{false,true}){
                last=0;
                for(int requested=10;requested<=105;requested+=5){
                    float d=SceneCoverage.distance(requested,size[0],size[1],yaw,pitch,x,z,following);
                    check(Float.isFinite(d)&&d>=10&&d<=requested,"bounded requested zoom");
                    check(d>=last,"pinching outward must never move the camera inward");last=d;
                    coverage(d,size[0],size[1],yaw,pitch,x,z);n++;
                }
            }
        }
        check(SceneCoverage.distance(48,360,800,42,49,0,0,false)==48,"ordinary portrait camera retains its distance");
        check(SceneCoverage.distance(105,1280,512,42,76,0,0,false)<80,"steep wide camera fits foreground inside mesh");
        for(float pitch:pitches)for(float yaw:yaws)for(int[] size:sizes)
            check(SceneCoverage.distance(22,size[0],size[1],yaw,pitch,26.5f,26.5f,true)==22,"normal follow zoom remains22");
        System.out.println("SceneCoverage: "+n+" foreground configurations, physical-eye/fog continuity through +/-18 and +/-36 rebases, fully faded streaming strips and deferred follow activation PASS");
    }
}
