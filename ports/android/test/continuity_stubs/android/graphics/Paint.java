package android.graphics;

public class Paint {
    public static final int ANTI_ALIAS_FLAG=1;
    public enum Style {FILL,STROKE}
    public enum Cap {ROUND,SQUARE}
    public enum Align {CENTER}
    public Paint(int flags){}
    public void setStyle(Style style){}
    int color;
    public void setColor(int color){this.color=color;}
    public void setStrokeWidth(float width){}
    public void setStrokeCap(Cap cap){}
    public void setTextSize(float size){}
    public void setTextAlign(Align align){}
}
