package com.bore2.game;

import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Canvas;
import android.graphics.ColorFilter;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.PixelFormat;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

/** Full-screen entry point, mounted inside the Activity's system-bar insets. */
final class WelcomeScreen extends FrameLayout {
    private static final int NAVY=0xff102338,TEAL=0xff0b776b,IVORY=0xfffff5de,GOLD=0xffffca68;
    private final LayoutParams picture,controls;
    private final LinearLayout.LayoutParams column;
    private final boolean saved;

    WelcomeScreen(Context ctx,boolean hasSave,String name,String summary,AvatarStyle style,FamilyDog dog,
                  Runnable play,Runnable worlds,Runnable restore,Runnable settings){
        super(ctx);
        saved=hasSave;
        setClickable(true);
        setBackgroundColor(NAVY);
        picture=new LayoutParams(-1,-1,Gravity.TOP|Gravity.LEFT);
        addView(new HarborArt(ctx),picture);
        ScrollView scroll=new ScrollView(ctx);
        scroll.setFillViewport(true);
        scroll.setVerticalScrollBarEnabled(false);
        controls=new LayoutParams(-1,-1,Gravity.BOTTOM|Gravity.RIGHT);
        addView(scroll,controls);

        LinearLayout center=new LinearLayout(ctx);
        center.setOrientation(LinearLayout.VERTICAL);
        center.setGravity(Gravity.CENTER);
        scroll.addView(center,new ScrollView.LayoutParams(-1,-2));
        LinearLayout menu=new LinearLayout(ctx);
        menu.setOrientation(LinearLayout.VERTICAL);
        menu.setPadding(dp(12),dp(11),dp(12),dp(12));
        GradientDrawable menuSurface=new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{0xff1e4554,0xff122d43,0xff14283b});
        menuSurface.setCornerRadius(dp(23));menuSurface.setStroke(dp(1),0xff375e6c);
        menu.setBackground(menuSurface);
        column=new LinearLayout.LayoutParams(-1,-2);
        column.setMargins(dp(14),dp(7),dp(14),dp(8));
        center.addView(menu,column);

        if(saved){
            LinearLayout family=new LinearLayout(ctx);
            family.setGravity(Gravity.CENTER_VERTICAL);
            family.addView(new Portrait(ctx,style==null?AvatarStyle.defaults():style),
                    new LinearLayout.LayoutParams(dp(50),dp(50)));
            LinearLayout words=new LinearLayout(ctx);
            words.setOrientation(LinearLayout.VERTICAL);
            words.setPadding(dp(12),0,dp(6),0);
            words.addView(label(name,19,IVORY,true));
            if(summary!=null&&!summary.isEmpty())words.addView(label(summary,13,0xffc1dcd9,false));
            family.addView(words,new LinearLayout.LayoutParams(0,-2,1));
            if(dog!=null){
                DogPreview pet=new DogPreview(ctx);
                pet.setDog(dog);
                family.addView(pet,new LinearLayout.LayoutParams(dp(52),dp(52)));
            }
            family.setPadding(dp(3),0,dp(3),dp(9));
            menu.addView(family);
        }else{
            TextView objective=label("Buy your first home in Bore City",14,0xffb5eddb,true);
            objective.setPadding(dp(4),0,0,dp(8));
            menu.addView(objective);
        }
        menu.addView(action(saved?"Continue":"Create a Bore",0,GOLD,NAVY,play),new LinearLayout.LayoutParams(-1,-2));
        Button worldsButton=action("Worlds",4,TEAL,IVORY,worlds);
        LinearLayout.LayoutParams worldsRow=new LinearLayout.LayoutParams(-1,-2);
        worldsRow.topMargin=dp(7);
        menu.addView(worldsButton,worldsRow);
        pair(menu,action("Life saves",2,NAVY,IVORY,restore),action("Settings",3,NAVY,IVORY,settings));
    }

    private void pair(LinearLayout menu,Button left,Button right){
        LinearLayout pair=new LinearLayout(getContext());
        pair.setPadding(0,dp(7),0,0);
        pair.setBaselineAligned(false);
        LinearLayout.LayoutParams first=new LinearLayout.LayoutParams(0,-1,1);
        first.rightMargin=dp(8);
        pair.addView(left,first);
        pair.addView(right,new LinearLayout.LayoutParams(0,-1,1));
        menu.addView(pair,new LinearLayout.LayoutParams(-1,-2));
    }

    private int dp(int value){return Math.round(value*getResources().getDisplayMetrics().density);}

    @Override protected void onMeasure(int widthSpec,int heightSpec){
        int w=MeasureSpec.getSize(widthSpec),h=MeasureSpec.getSize(heightSpec);
        boolean wide=w>h*1.08f&&w>=dp(520);
        int menuWidth=wide?Math.min(dp(488),Math.max(dp(302),Math.round(w*.43f))):w;
        int menuHeight=wide?h:Math.min(Math.round(h*.67f),
                Math.max(dp(saved?272:242),Math.round(h*.35f)));
        picture.width=wide?w-menuWidth:w;
        picture.height=wide?h:h-menuHeight;
        controls.width=menuWidth;
        controls.height=menuHeight;
        column.width=Math.max(0,Math.min(menuWidth-dp(28),dp(444)));
        super.onMeasure(widthSpec,heightSpec);
    }

    private TextView label(String text,int sp,int color,boolean bold){
        TextView label=new TextView(getContext());
        label.setText(text);label.setTextSize(sp);label.setTextColor(color);
        label.setMaxLines(bold?1:2);
        label.setEllipsize(TextUtils.TruncateAt.END);
        if(bold)label.setTypeface(Typeface.DEFAULT_BOLD);
        return label;
    }

    private Button action(String text,int kind,int bg,int ink,Runnable callback){
        Button b=new Button(getContext());
        b.setText(text);b.setAllCaps(false);b.setTextColor(ink);
        b.setTextSize(kind==0?22:14);
        b.setTypeface(Typeface.DEFAULT_BOLD);b.setLetterSpacing(0);
        b.setMinWidth(0);b.setMinimumWidth(0);
        b.setMinHeight(dp(kind==0?62:48));
        b.setStateListAnimator(null);
        GradientDrawable surface=new GradientDrawable();
        surface.setCornerRadius(dp(16));surface.setColor(bg);
        if(kind==2||kind==3)surface.setStroke(dp(1),0xff537389);
        b.setBackground(new RippleDrawable(ColorStateList.valueOf(kind==0?0x33102338:0x50fff5de),surface,null));
        int pad=dp(kind==0?18:8),iconSize=dp(kind==0?24:18);
        b.setPadding(pad,dp(7),pad,dp(7));
        Symbol icon=new Symbol(kind,kind==0?ink:0xff91dccc);
        icon.setBounds(0,0,iconSize,iconSize);
        b.setCompoundDrawablesRelative(icon,null,null,null);
        b.setCompoundDrawablePadding(dp(kind==0?10:5));
        b.setGravity(Gravity.CENTER);
        b.setOnClickListener(v->callback.run());
        return b;
    }

    /** Menu glyphs inherit the enabled button's foreground colors. */
    private static final class Symbol extends Drawable {
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path path=new Path();
        private final int kind;
        Symbol(int kind,int color){
            this.kind=kind;p.setColor(color);p.setStrokeWidth(2.1f);
            p.setStyle(Paint.Style.STROKE);p.setStrokeCap(Paint.Cap.ROUND);
            p.setStrokeJoin(Paint.Join.ROUND);
        }
        @Override public void draw(Canvas c){
            c.save();c.translate(getBounds().left,getBounds().top);
            float s=getBounds().width()/24f;c.scale(s,s);path.rewind();
            if(kind==0){
                p.setStyle(Paint.Style.FILL_AND_STROKE);
                path.moveTo(6,4);path.lineTo(20,12);path.lineTo(6,20);path.close();c.drawPath(path,p);
            }else if(kind==1){
                c.drawCircle(9,7,4,p);path.moveTo(2,20);path.quadTo(2,14,9,14);path.quadTo(16,14,16,20);
                c.drawPath(path,p);c.drawLine(19,6,19,12,p);c.drawLine(16,9,22,9,p);
            }else if(kind==2){
                path.moveTo(2,5);path.lineTo(9,5);path.lineTo(12,8);path.lineTo(22,8);
                path.lineTo(22,20);path.lineTo(2,20);path.close();c.drawPath(path,p);
                c.drawLine(3,11,21,11,p);
            }else if(kind==4){
                c.drawCircle(12,12,8.5f,p);c.drawOval(8,3.5f,16,20.5f,p);
                c.drawLine(4,12,20,12,p);
            }else{
                c.drawCircle(12,12,7.2f,p);c.drawCircle(12,12,2.6f,p);
                c.translate(12,12);
                for(int i=0;i<8;i++){c.drawLine(0,-7.5f,0,-10,p);c.rotate(45);}
            }
            c.restore();
        }
        @Override public void setAlpha(int alpha){p.setAlpha(alpha);}
        @Override public void setColorFilter(ColorFilter filter){p.setColorFilter(filter);}
        @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
    }

    /** A small, front-facing likeness in the saved resident's actual palette. */
    private static final class Portrait extends View {
        private final AvatarStyle style;
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        Portrait(Context ctx,AvatarStyle style){super(ctx);this.style=style;}
        @Override protected void onDraw(Canvas c){
            c.save();c.scale(getWidth()/50f,getHeight()/50f);
            p.setColor(0xff8ed1be);c.drawCircle(25,25,25,p);
            int hair=0xff000000|style.color(1),skin=0xff000000|style.color(0);
            int cut=style.choice(4);
            p.setColor(hair);c.drawRoundRect(10,6,40,cut==2?39:29,13,13,p);
            p.setColor(0xff000000|style.color(2));c.drawRoundRect(11,34,39,46,9,9,p);
            p.setColor(skin);c.drawCircle(25,33,5,p);c.drawCircle(12,24,3,p);c.drawCircle(38,24,3,p);
            c.drawRoundRect(12,10,38,36,12,12,p);
            p.setColor(hair);
            c.drawRoundRect(11,6,39,cut==3?14:17,9,9,p);
            if(cut==1)c.drawOval(8,8,28,20,p);
            if(cut==0){c.drawCircle(15,14,5,p);c.drawCircle(26,13,6,p);}
            p.setColor(IVORY);c.drawCircle(19,23,3,p);c.drawCircle(31,23,3,p);
            p.setColor(NAVY);c.drawCircle(19,23,2,p);c.drawCircle(31,23,2,p);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.5f);p.setStrokeCap(Paint.Cap.ROUND);
            c.drawArc(21,26,29,31,15,150,false,p);p.setStyle(Paint.Style.FILL);c.restore();
        }
    }
}
