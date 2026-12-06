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
    public static void main(String[] args){
        check(SceneCoverage.HALF_SIZE==81&&SceneCoverage.FADE_START==72,"native mesh coverage uses nine 18-tile blocks");
        int[][] sizes={{360,800},{1080,1920},{1280,512},{1920,1080},{800,360}};
        float[] pitches={24,35,49,65,76},yaws={0,42,90,135,180,225,270,315};
        float[] follow={-26.5f,-18,0,18,26.5f}; // Full 3 by 3 walking window before recentering.
        int n=0;
        for(int[] size:sizes)for(float pitch:pitches)for(float yaw:yaws)for(float x:follow)for(float z:follow){
            float last=0;
            for(int requested=10;requested<=105;requested+=5){
                float d=SceneCoverage.distance(requested,size[0],size[1],yaw,pitch,x,z);
                check(Float.isFinite(d)&&d>=10&&d<=requested,"bounded requested zoom");
                check(d>=last,"pinching outward must never move the camera inward");last=d;
                coverage(d,size[0],size[1],yaw,pitch,x,z);n++;
            }
        }
        check(SceneCoverage.distance(48,360,800,42,49,0,0)==48,"ordinary portrait camera retains its distance");
        check(SceneCoverage.distance(105,1280,512,42,76,0,0)<80,"steep wide camera fits foreground inside mesh");
        System.out.println("SceneCoverage: "+n+" viewport/orbit/pitch/follow/zoom combinations retain foreground terrain PASS");
    }
}
