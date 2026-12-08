package android.view;

import android.content.Context;
import android.graphics.Canvas;
import android.os.SystemClock;
import java.util.Comparator;
import java.util.PriorityQueue;

public class View {
    public static final int VISIBLE=0,INVISIBLE=4;
    private record Callback(long due,long sequence,Runnable action){}
    private final PriorityQueue<Callback> queue=new PriorityQueue<>(
        Comparator.comparingLong(Callback::due).thenComparingLong(Callback::sequence));
    private int windowVisibility=VISIBLE;
    private boolean focused=true,shown=true;
    private long sequence;
    public int calls;
    public View(Context context){}
    public int callbackCount(){return queue.size();}
    public void nextCallback(){advance(queue.element().due-SystemClock.now);}
    public void advance(long duration){
        long end=SystemClock.now+duration;
        while(!queue.isEmpty()&&queue.element().due<=end){
            Callback next=queue.remove();
            SystemClock.now=next.due;
            if(++calls>20000)throw new AssertionError("callback loop");
            next.action.run();
        }
        SystemClock.now=end;
    }
    public boolean postDelayed(Runnable action,long delay){
        queue.add(new Callback(SystemClock.now+delay,sequence++,action));return true;
    }
    public void postOnAnimation(Runnable action){postDelayed(action,16);}
    public boolean removeCallbacks(Runnable action){return queue.removeIf(c->c.action==action);}
    public boolean isShown(){return shown;}
    public boolean hasWindowFocus(){return focused;}
    public int getWindowVisibility(){return windowVisibility;}
    public void focus(boolean value){focused=value;onWindowFocusChanged(value);}
    public void show(boolean value){shown=value;onVisibilityChanged(this,value?VISIBLE:INVISIBLE);}
    public void showWindow(boolean value){windowVisibility=value?VISIBLE:INVISIBLE;onWindowVisibilityChanged(windowVisibility);}
    public void detach(){onDetachedFromWindow();shown=false;}
    public void onWindowFocusChanged(boolean focused){}
    protected void onVisibilityChanged(View changed,int visibility){}
    protected void onWindowVisibilityChanged(int visibility){}
    protected void onDetachedFromWindow(){}
    protected void onDraw(Canvas canvas){}
    public void invalidate(){}
    public void setContentDescription(CharSequence description){}
    public void setClickable(boolean clickable){}
    public void setFocusable(boolean focusable){}
    public boolean onTouchEvent(MotionEvent event){return true;}
    public boolean performClick(){return true;}
    public int getWidth(){return 460;}
    public int getHeight(){return 460;}
    public Resources getResources(){return new Resources();}
    public static class Resources {public Metrics getDisplayMetrics(){return new Metrics();}}
    public static class Metrics {public float density=1;}
}
