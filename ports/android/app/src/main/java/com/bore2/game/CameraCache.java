package com.bore2.game;

/** Tracks actual camera inputs, not frame numbers or animation flags. GL-thread only. */
final class CameraCache {
    private boolean valid;
    private int width,height;
    private float ex,ey,ez,tx,ty,tz;
    private final float[] planes=new float[24];
    private boolean frustumValid;
    // Conservative sphere encloses the complete avatar, including shoes,
    // all hairstyles and rotated limbs. Store planes once per camera change.
    static final float AVATAR_RADIUS=2.1f;
    void invalidate(){valid=false;frustumValid=false;}
    void frustum(float[] matrix){
        frustumValid=false;
        if(matrix==null||matrix.length<16)return;
        for(int i=0;i<6;i++){
            int row=i/2,sign=(i&1)==0?1:-1,k=i*4;
            float a=matrix[3]+sign*matrix[row],b=matrix[7]+sign*matrix[4+row],
                c=matrix[11]+sign*matrix[8+row],d=matrix[15]+sign*matrix[12+row];
            // L1 normal length overestimates Euclidean length. This is
            // intentionally looser than a normalized sphere test.
            float margin=(Math.abs(a)+Math.abs(b)+Math.abs(c))*AVATAR_RADIUS;
            if(!Float.isFinite(margin)||!Float.isFinite(d)||margin<=0)return;
            planes[k]=a;planes[k+1]=b;planes[k+2]=c;
            planes[k+3]=d+margin+.01f;
            if(!Float.isFinite(planes[k+3]))return;
        }
        frustumValid=true;
    }
    // A resident can move from z-2 through z+1, including its fallback
    // position at z. Reject only if the entire lane and all terrain heights
    // miss one plane. A person currently out of frame can still walk in.
    boolean laneVisible(float x,float z,float low,float high){
        if(!frustumValid||!Float.isFinite(low)||!Float.isFinite(high)||low>high||
           !Float.isFinite(x)||!Float.isFinite(z))return true;
        for(int i=0;i<24;i+=4){
            float y=(planes[i+1]>=0?high:low)+.035f+1f;
            float end=planes[i+2]>=0?z+1f:z-2f;
            if(planes[i]*x+planes[i+1]*y+planes[i+2]*end+planes[i+3]<0)return false;
        }
        return true;
    }
    boolean avatarVisible(float x,float footY,float z){
        if(!frustumValid||!Float.isFinite(x)||!Float.isFinite(footY)||!Float.isFinite(z))return true;
        float y=footY+1f;
        for(int i=0;i<24;i+=4)
            if(planes[i]*x+planes[i+1]*y+planes[i+2]*z+planes[i+3]<0)return false;
        return true;
    }
    boolean update(int width,int height,float ex,float ey,float ez,float tx,float ty,float tz){
        if(valid&&this.width==width&&this.height==height&&
                same(this.ex,ex)&&same(this.ey,ey)&&same(this.ez,ez)&&
                same(this.tx,tx)&&same(this.ty,ty)&&same(this.tz,tz))return false;
        this.width=width;this.height=height;this.ex=ex;this.ey=ey;this.ez=ez;
        this.tx=tx;this.ty=ty;this.tz=tz;valid=true;return true;
    }
    private static boolean same(float a,float b){return Float.floatToIntBits(a)==Float.floatToIntBits(b);}
}
