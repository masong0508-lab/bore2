package com.bore2.game;

/** Tracks actual camera inputs, not frame numbers or animation flags. GL-thread only. */
final class CameraCache {
    private boolean valid;
    private int width,height;
    private float ex,ey,ez,tx,ty,tz;
    void invalidate(){valid=false;}
    boolean update(int width,int height,float ex,float ey,float ez,float tx,float ty,float tz){
        if(valid&&this.width==width&&this.height==height&&
                same(this.ex,ex)&&same(this.ey,ey)&&same(this.ez,ez)&&
                same(this.tx,tx)&&same(this.ty,ty)&&same(this.tz,tz))return false;
        this.width=width;this.height=height;this.ex=ex;this.ey=ey;this.ez=ez;
        this.tx=tx;this.ty=ty;this.tz=tz;valid=true;return true;
    }
    private static boolean same(float a,float b){return Float.floatToIntBits(a)==Float.floatToIntBits(b);}
}
