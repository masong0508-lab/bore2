package android.graphics;

public class Canvas {
    // The room paints up to four residents, followed by the player.
    public final float[] actorX=new float[5],actorY=new float[5];
    public int actors;
    public float tile;
    public void translate(float x,float y){actorX[actors]=x;actorY[actors++]=y;}
    public void scale(float x,float y){tile=x;}
    public int save(){return 0;}
    public void restore(){}
    public void drawColor(int color){}
    public void drawLine(float x,float y,float x2,float y2,Paint p){}
    public void drawOval(float l,float t,float r,float b,Paint p){}
    public void drawRect(float l,float t,float r,float b,Paint p){}
    public void drawPath(Path path,Paint p){}
    public void drawRoundRect(float l,float t,float r,float b,float rx,float ry,Paint p){}
    public void drawCircle(float x,float y,float radius,Paint p){}
    public void drawArc(float l,float t,float r,float b,float start,float sweep,boolean center,Paint p){}
    public void drawText(String text,float x,float y,Paint p){}
}
