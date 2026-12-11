package android.graphics;

public class Canvas {
    // Record actual draw order; identify the player from its visible selection ring.
    public final float[] actorX=new float[5],actorY=new float[5];
    public int actors,playerActor=-1;
    public float tile;
    public void translate(float x,float y){actorX[actors]=x;actorY[actors++]=y;}
    public void scale(float x,float y){tile=x;}
    public int save(){return 0;}
    public void restore(){}
    public void drawColor(int color){}
    public void drawLine(float x,float y,float x2,float y2,Paint p){}
    public void drawOval(float l,float t,float r,float b,Paint p){if(p.color==0x9950b7a0){if(playerActor>=0||actors==0)throw new AssertionError("duplicate or missing player marker");playerActor=actors-1;}}
    public void drawRect(float l,float t,float r,float b,Paint p){}
    public void drawPath(Path path,Paint p){}
    public void drawRoundRect(float l,float t,float r,float b,float rx,float ry,Paint p){}
    public void drawCircle(float x,float y,float radius,Paint p){}
    public void drawArc(float l,float t,float r,float b,float start,float sweep,boolean center,Paint p){}
    public void drawText(String text,float x,float y,Paint p){}
}
