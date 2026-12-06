package com.bore2.game;

/** Camera coverage for the native 9 by 9 block mesh (18 tiles per block). */
final class SceneCoverage {
    static final float HALF_SIZE=9*18/2f,FADE_START=HALF_SIZE-9;
    static final float FIELD_OF_VIEW=46,MIN_DISTANCE=10,MAX_DISTANCE=105;
    private SceneCoverage(){}
    private static float axisLimit(float target,float direction){
        if(Math.abs(direction)<.000001f)return MAX_DISTANCE;
        return (FADE_START-target*Math.signum(direction))/Math.abs(direction);
    }
    static float distance(float requested,int width,int height,float yaw,float pitch,float tx,float tz){
        float result=Math.max(MIN_DISTANCE,Math.min(MAX_DISTANCE,requested));
        if(width<=0||height<=0)return result;
        float y=(float)Math.toRadians(yaw),p=(float)Math.toRadians(pitch);
        float sy=(float)Math.sin(y),cy=(float)Math.cos(y),sp=(float)Math.sin(p),cp=(float)Math.cos(p);
        float half=(float)Math.tan(Math.toRadians(FIELD_OF_VIEW/2)),aspect=width/(float)height;
        // Keep the eye over the loaded terrain even at a shallow orbit.
        result=Math.min(result,axisLimit(tx,sy*cp));
        result=Math.min(result,axisLimit(tz,cy*cp));
        // Ground intersections scale linearly with camera distance. Cover
        // both lower corners and both sides at the viewport's midline.
        // The upper rays can approach the horizon, where a finite window
        // cannot cover the view; only the outer half block fades to sky.
        for(int row=-1;row<=0;row++)for(int side=-1;side<=1;side+=2){
            float denominator=sp-row*half*cp;
            float forward=-row*half/denominator,right=side*half*aspect*sp/denominator;
            result=Math.min(result,axisLimit(tx,sy*forward+cy*right));
            result=Math.min(result,axisLimit(tz,cy*forward-sy*right));
        }
        return Math.max(MIN_DISTANCE,result);
    }
}
