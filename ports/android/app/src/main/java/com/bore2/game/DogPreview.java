package com.bore2.game;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.os.SystemClock;
import android.view.View;

/** Companion portrait. The small HUD icon redraws only on demand. */
final class DogPreview extends View {
    private final Paint background=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final DogSprite sprite=new DogSprite();
    private final Runnable tick=this::invalidate;
    private FamilyDog dog;

    DogPreview(Context context){
        super(context);
        setContentDescription("No family dog");
    }

    void setDog(FamilyDog value){
        if(value==dog)return;
        dog=value;
        removeCallbacks(tick);
        setContentDescription(value==null?"No family dog":
                value.name+", "+FamilyDog.COATS[value.coat]+" "+FamilyDog.BREEDS[value.breed]+
                ", "+FamilyDog.COLLARS[value.collar]+" collar");
        invalidate();
    }

    private boolean visible(){
        return isShown()&&hasWindowFocus()&&getWindowVisibility()==VISIBLE;
    }

    private void updateAnimation(){
        removeCallbacks(tick);
        if(dog!=null&&visible())invalidate();
    }

    @Override protected void onDetachedFromWindow(){
        removeCallbacks(tick);
        super.onDetachedFromWindow();
    }

    @Override public void onWindowFocusChanged(boolean focus){
        super.onWindowFocusChanged(focus);
        updateAnimation();
    }

    @Override protected void onWindowVisibilityChanged(int visibility){
        super.onWindowVisibilityChanged(visibility);
        updateAnimation();
    }

    @Override protected void onVisibilityChanged(View changed,int visibility){
        super.onVisibilityChanged(changed,visibility);
        updateAnimation();
    }

    @Override protected void onDraw(Canvas c){
        removeCallbacks(tick);
        int width=getWidth(),height=getHeight();
        if(width<=0||height<=0)return;
        float cx=width*.5f,cy=height*.5f;
        float scale=Math.min(width/(float)DogPortrait.WIDTH,height/(float)DogPortrait.HEIGHT);
        boolean large=Math.min(width,height)>=96*getResources().getDisplayMetrics().density;
        background.setColor(0xff42696b);
        c.drawCircle(cx,cy,19*scale,background);
        if(dog==null){
            background.setColor(0xffa8d4ca);
            c.drawOval(cx-8*scale,cy-scale,cx+8*scale,cy+9*scale,background);
            for(int i=-3;i<=3;i+=2)
                c.drawCircle(cx+3*i*scale,cy-(Math.abs(i)==3?3:8)*scale,3*scale,background);
            return;
        }
        background.setColor(0xff1d3438);
        c.drawOval(cx-14*scale,cy+14*scale,cx+14*scale,cy+18*scale,background);
        sprite.draw(c,dog,cx,cy,scale,large?SystemClock.uptimeMillis():0);
        if(large&&visible())postDelayed(tick,90);
    }
}
