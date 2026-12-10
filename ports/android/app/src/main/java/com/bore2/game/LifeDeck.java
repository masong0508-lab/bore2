package com.bore2.game;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

/** Resident, needs, one group of actions and the five destinations. No polling. */
final class LifeDeck extends LinearLayout {
    static final int NIGHT=0xff102338, INK=0xfffff5de, MUTED=0xffb2ccdc,
            MINT=0xff7ce0c6, GOLD=0xffffca68, TEAL=0xff0b776b, CARD=0xff233e55;
    static final String[] TABS={"Live","Places","My day","People","Game"};
    static final String[] NEEDS={"Energy","Food","Fun","Social"};
    private final LinearLayout[] pages=new LinearLayout[TABS.length];
    private final Button[] tabs=new Button[TABS.length];
    private final Need[] bars=new Need[4];
    private final ScrollView scroll;
    private final LinearLayout sections,nav;
    final LinearLayout room;
    final TextView resident,clock,balance;
    final Button menu;
    final DogPreview badge;
    final Portrait portrait;
    private int current=-1;
    private boolean indoors,large;

    int dp(float n){return Math.round(getResources().getDisplayMetrics().density*n);}
    static GradientDrawable round(int color,float radius){
        GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(radius);return d;
    }
    static void skin(Button b, int bg, int fg){
        float unit=b.getResources().getDisplayMetrics().density;
        StateListDrawable states=new StateListDrawable();
        states.addState(new int[]{-android.R.attr.state_enabled},round(0xff374b5b,unit*12));
        states.addState(new int[]{android.R.attr.state_pressed},round(bg==GOLD?0xfff3ac49:0xff376e7a,unit*12));
        states.addState(new int[]{android.R.attr.state_focused},round(bg==GOLD?0xffffda91:0xff386477,unit*12));
        states.addState(new int[]{},round(bg,unit*12));
        b.setBackground(states);b.setTextColor(fg);b.setAllCaps(false);b.setStateListAnimator(null);
        b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(0);b.setMinimumHeight(0);
        b.setGravity(Gravity.CENTER);b.setTextSize(13);b.setMaxLines(2);b.setEllipsize(TextUtils.TruncateAt.END);
        b.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        int padding=Math.round(3*unit);b.setPadding(padding,0,padding,0);
    }
    static void tile(LinearLayout row,Button button,int color){
        skin(button,color,color==GOLD?NIGHT:INK);
        int m=Math.round(row.getResources().getDisplayMetrics().density*2);
        LayoutParams lp=new LayoutParams(0,Math.round(row.getResources().getDisplayMetrics().density*44),1);
        lp.setMargins(m,m,m,m);row.addView(button,lp);
    }
    private LinearLayout column(){LinearLayout c=new LinearLayout(getContext());c.setOrientation(VERTICAL);return c;}
    private LinearLayout line(){LinearLayout l=new LinearLayout(getContext());l.setGravity(Gravity.CENTER_VERTICAL);return l;}
    private TextView caption(int sp,int color,boolean bold){
        TextView t=new TextView(getContext());t.setTextSize(sp);t.setTextColor(color);
        if(bold)t.setTypeface(Typeface.DEFAULT_BOLD);
        t.setSingleLine();t.setEllipsize(TextUtils.TruncateAt.END);return t;
    }
    LifeDeck(Context ctx){
        super(ctx);setOrientation(VERTICAL);setBackgroundColor(NIGHT);
        setPadding(dp(8),dp(3),dp(8),dp(3));
        LinearLayout identity=line();addView(identity,new LayoutParams(-1,dp(52)));
        portrait=new Portrait(ctx);identity.addView(portrait,new LayoutParams(dp(48),dp(48)));
        LinearLayout info=column();info.setGravity(Gravity.CENTER_VERTICAL);
        info.setPadding(dp(6),0,dp(2),0);identity.addView(info,new LayoutParams(0,-1,1));
        resident=caption(15,INK,true);clock=caption(12,MUTED,false);
        info.addView(resident);info.addView(clock);
        balance=caption(15,GOLD,true);balance.setGravity(Gravity.CENTER);balance.setMaxWidth(dp(90));
        balance.setPadding(dp(4),0,dp(6),0);
        identity.addView(balance,new LayoutParams(-2,-1));
        badge=new DogPreview(ctx);badge.setVisibility(GONE);
        identity.addView(badge,new LayoutParams(dp(47),dp(47)));
        menu=new Button(ctx);skin(menu,CARD,INK);menu.setText("Menu");
        identity.addView(menu,new LayoutParams(dp(58),dp(44)));
        LinearLayout needs=line();
        for(int i=0;i<4;i++){
            bars[i]=new Need(ctx,i);
            needs.addView(bars[i],new LayoutParams(0,-1,1));
        }
        addView(needs,new LayoutParams(-1,dp(42)));
        scroll=new ScrollView(ctx);scroll.setVerticalScrollBarEnabled(true);
        scroll.setOverScrollMode(View.OVER_SCROLL_IF_CONTENT_SCROLLS);
        sections=column();scroll.addView(sections,new ScrollView.LayoutParams(-1,-2));
        addView(scroll,new LayoutParams(-1,0,1));
        nav=line();addView(nav,new LayoutParams(-1,dp(54)));
        for(int i=0;i<TABS.length;i++){
            pages[i]=column();sections.addView(pages[i],new LayoutParams(-1,-2));
            final int page=i;
            Button b=tabs[i]=new Tab(ctx,i);b.setText(TABS[i]);b.setOnClickListener(v->select(page));
            nav.addView(b,new LayoutParams(0,dp(52),1));
        }
        room=column();room.setVisibility(GONE);sections.addView(room,new LayoutParams(-1,-2));
        select(0);
    }
    void onNeed(int i,Runnable action){bars[i].setOnClickListener(v->action.run());}
    LinearLayout row(int page){
        LinearLayout line=line();pages[page].addView(line,new LayoutParams(-1,-2));return line;
    }
    TextView heading(int page,String message){
        TextView t=caption(13,MUTED,true);t.setText(message);t.setGravity(Gravity.CENTER_VERTICAL);
        t.setPadding(dp(5),0,dp(3),0);pages[page].addView(t,new LayoutParams(-1,dp(30)));return t;
    }
    void select(int index){
        if(indoors||index<0||index>=tabs.length)return;
        for(int i=0;i<tabs.length;i++){
            pages[i].setVisibility(index==i?VISIBLE:GONE);tabs[i].setSelected(index==i);
            tabs[i].setTextColor(index==i?GOLD:MUTED);
        }
        current=index;scroll.scrollTo(0,0);
    }
    boolean goBack(){if(current==0||indoors)return false;select(0);return true;}
    void room(boolean in){
        if(indoors==in)return;
        indoors=in;
        room.setVisibility(in?VISIBLE:GONE);nav.setVisibility(in?GONE:VISIBLE);
        if(in){pages[current].setVisibility(GONE);scroll.scrollTo(0,0);}else select(0);
    }
    void show(AvatarStyle style,String who,String when,int cash,int energy,int food,int fun,int social){
        portrait.update(style);resident.setText(who);clock.setText(when);balance.setText("$"+cash);
        bars[0].set(energy);bars[1].set(food);bars[2].set(fun);bars[3].set(social);
    }
    void largerLabels(boolean value){
        large=value;resident.setTextSize(large?17:15);clock.setTextSize(large?14:12);
        for(Need need:bars)need.invalidate();
        for(Button b:tabs)b.setTextSize(large?13:12);
    }
    /** Small, accessible shape buttons without bitmap or font dependencies. */
    private final class Tab extends Button {
        final int kind;final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);final Path path=new Path();
        Tab(Context c,int k){
            super(c);kind=k;setAllCaps(false);setMinWidth(0);setMinimumWidth(0);setMinHeight(0);
            setMinimumHeight(0);setTextSize(12);setPadding(0,dp(23),0,0);
            // TextView.setSingleLine gives centered text a very wide scrolling
            // layout. Keep the icon, highlight and label in one coordinate space.
            setMaxLines(1);setHorizontallyScrolling(false);setEllipsize(TextUtils.TruncateAt.END);
            setGravity(Gravity.CENTER);setTypeface(Typeface.DEFAULT_BOLD);setStateListAnimator(null);
            setBackgroundColor(0);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);
        }
        @Override protected void onDraw(Canvas c){
            float u=getResources().getDisplayMetrics().density;
            c.save();c.translate(getScrollX(),getScrollY());
            if(isSelected()||isPressed()||isFocused()){
                p.setStyle(Paint.Style.FILL);p.setColor(isPressed()?TEAL:0xff233f53);
                c.drawRoundRect(2*u,2*u,getWidth()-2*u,getHeight()-2*u,13*u,13*u,p);
            }
            c.restore();
            super.onDraw(c);
            c.save();c.translate(getScrollX()+getWidth()/2f,getScrollY()+15*u);c.scale(u,u);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.85f);p.setColor(getCurrentTextColor());
            path.rewind();
            if(kind==0){
                path.moveTo(-9,0);path.lineTo(0,-8);path.lineTo(9,0);path.moveTo(-6,-1);
                path.lineTo(-6,7);path.lineTo(-1.8f,7);path.lineTo(-1.8f,2);path.lineTo(2,2);
                path.lineTo(2,7);path.lineTo(6,7);path.lineTo(6,-1);c.drawPath(path,p);
            }else if(kind==1){
                path.moveTo(0,9);path.cubicTo(-4,4,-7,1,-7,-2);path.cubicTo(-7,-11,7,-11,7,-2);
                path.cubicTo(7,1,4,4,0,9);c.drawPath(path,p);c.drawCircle(0,-2,2.2f,p);
            }else if(kind==2){
                c.drawCircle(0,0,8,p);c.drawLine(0,-4,0,0,p);c.drawLine(0,0,4,2,p);
            }else if(kind==3){
                c.drawCircle(-3,-3,3.3f,p);c.drawCircle(5,-2,2.5f,p);path.moveTo(-9,7);
                path.cubicTo(-9,0,3,0,3,7);path.moveTo(4,2);path.quadTo(9,2,9,7);c.drawPath(path,p);
            }else{
                for(int i=-1;i<=1;i++){float k=i==0?4:-4;c.drawLine(-8,5*i,k-2,5*i,p);
                    c.drawLine(k+2,5*i,8,5*i,p);c.drawCircle(k,5*i,1.9f,p);}
            }
            c.restore();
        }
    }
    private final class Need extends View{
        final int kind;int value=-1;
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        Need(Context c,int k){super(c);kind=k;setFocusable(true);p.setTypeface(Typeface.DEFAULT_BOLD);}
        void set(int v){
            if(value==v)return;value=v;
            setContentDescription(NEEDS[kind]+" "+v+" of 100. Show care options");invalidate();
        }
        @Override protected void onDraw(Canvas c){
            float u=getResources().getDisplayMetrics().density;
            float w=getWidth()/u-10;
            c.save();c.scale(u,u);c.translate(5,0);
            p.setColor(isPressed()?GOLD:INK);p.setTextSize(large?13:11);
            String number=Integer.toString(value),name=NEEDS[kind];
            float gap=p.measureText(name)+p.measureText(number)+4;
            if(gap>w)p.setTextSize(p.getTextSize()*w/gap);
            c.drawText(name,0,16,p);
            int color=value<=20?0xffff9077:value<45?GOLD:MINT;
            p.setColor(color);c.drawText(number,w-p.measureText(number),16,p);
            p.setColor(0xff39536a);c.drawRoundRect(0,23,w,30,4,4,p);
            if(value>0){p.setColor(color);c.drawRoundRect(0,23,w*value/100f,30,4,4,p);}
            c.restore();
        }
    }
    static final class Portrait extends View{
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path mask=new Path();
        private AvatarStyle style;
        Portrait(Context c){super(c);setFocusable(true);setContentDescription("Resident journal");}
        void update(AvatarStyle s){if(s!=style){style=s;invalidate();}}
        @Override protected void onDraw(Canvas c){
            if(style==null)return;
            float h=Math.min(getWidth(),getHeight())/48f;
            c.save();c.translate(getWidth()*.5f,getHeight()*.5f);c.scale(h,h);
            p.setColor(isPressed()?GOLD:MINT);c.drawCircle(0,0,23,p);
            mask.rewind();mask.addCircle(0,0,21.5f,Path.Direction.CW);c.clipPath(mask);
            p.setColor(0xffa8d9cd);c.drawCircle(0,0,22,p);
            p.setColor(0xff000000|style.color(2));c.drawOval(-20,11,20,38,p);
            int skin=0xff000000|style.color(0),hair=0xff000000|style.color(1);
            p.setColor(hair);int cut=style.choice(4);
            c.drawRoundRect(-14,-18,14,cut==2?13:2,10,10,p);
            p.setColor(skin);c.drawRoundRect(-5,7,5,16,4,4,p);
            c.drawCircle(-12,0,3,p);c.drawCircle(12,0,3,p);
            c.drawRoundRect(-12,-13,12,12,10,10,p);
            p.setColor(hair);c.drawOval(-12,-17,12,cut==3?-10:-7,p);
            if(cut==1||cut==2)c.drawOval(-13,-15,6,-4,p);
            if(cut==0)c.drawOval(1,-15,12,-5,p);
            p.setColor(NIGHT);c.drawOval(-6,-2,-3,2,p);c.drawOval(3,-2,6,2,p);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.4f);p.setStrokeCap(Paint.Cap.ROUND);
            c.drawArc(-4,1,4,7,25,130,false,p);p.setStyle(Paint.Style.FILL);c.restore();
        }
    }
}
