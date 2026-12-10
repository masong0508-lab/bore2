package com.bore2.game;

import android.app.Dialog;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ColorFilter;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.PixelFormat;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import static com.bore2.game.LifeDeck.*;

/** A snapshot of the active household. Only a chosen action can change the game. */
final class GamePause {
    private static final String[] LABELS={"Resume","Resident journal","Save now","Music",
        "Settings","How to play","Save and title"};
    private final MainActivity owner;
    private final Dialog dialog;
    private final Runnable[] actions;
    private final LinearLayout card;

    static void show(MainActivity owner,String time,String name,AvatarStyle style,FamilyDog dog,
                     int funds,Runnable[] actions){
        if(owner.isFinishing()||owner.isDestroyed())return;
        GamePause menu=new GamePause(owner,actions);
        menu.open(time,name,style,dog,funds);
    }

    private GamePause(MainActivity owner,Runnable[] actions){
        this.owner=owner;this.actions=actions;
        dialog=new Dialog(owner);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        dialog.setTitle("San Boreas");
        card=new LinearLayout(owner);
        card.setOrientation(LinearLayout.VERTICAL);
    }

    private void open(String time,String name,AvatarStyle style,FamilyDog dog,int funds){
        FrameLayout surround=new FrameLayout(owner);
        surround.setPadding(dp(10),dp(10),dp(10),dp(10));
        ScrollView scroll=new ScrollView(owner){
            @Override protected void onMeasure(int w,int h){
                // Grow with the contents up to the available screen height. A
                // short window scrolls the entire card, including the artwork.
                int width=Math.min(MeasureSpec.getSize(w),dp(404));
                super.onMeasure(MeasureSpec.makeMeasureSpec(width,MeasureSpec.EXACTLY),h);
            }
        };
        scroll.setBackground(round(NIGHT,dp(22)));
        scroll.setClipToOutline(true);
        scroll.setOverScrollMode(View.OVER_SCROLL_IF_CONTENT_SCROLLS);
        scroll.addView(card,new ScrollView.LayoutParams(-1,-2));
        surround.addView(scroll,new FrameLayout.LayoutParams(-1,-2,Gravity.CENTER));

        FrameLayout banner=new FrameLayout(owner);
        banner.addView(new Waterfront(owner),new FrameLayout.LayoutParams(-1,-1));
        LinearLayout headline=row();
        headline.setPadding(dp(16),dp(10),dp(14),dp(41));
        headline.addView(label("San Boreas",22,INK,true),new LinearLayout.LayoutParams(0,-2,1));
        TextView paused=label("Paused",13,NIGHT,true);
        paused.setBackground(round(MINT,dp(14)));
        paused.setPadding(dp(11),dp(4),dp(11),dp(4));
        headline.addView(paused);
        banner.addView(headline,new FrameLayout.LayoutParams(-1,-2));
        card.addView(banner,new LinearLayout.LayoutParams(-1,-2));

        LinearLayout family=row();
        family.setPadding(dp(12),dp(10),dp(12),dp(4));
        LifeDeck.Portrait portrait=new LifeDeck.Portrait(owner);
        portrait.update(style==null?AvatarStyle.defaults():style);
        portrait.setFocusable(false);portrait.setContentDescription(null);
        family.addView(portrait,new LinearLayout.LayoutParams(dp(48),dp(48)));
        LinearLayout words=new LinearLayout(owner);
        words.setOrientation(LinearLayout.VERTICAL);
        words.setPadding(dp(8),0,dp(4),0);
        words.addView(label(name,18,INK,true));
        LinearLayout details=row();
        details.addView(label(time,13,MUTED,false),new LinearLayout.LayoutParams(0,-2,1));
        TextView balance=label("$"+funds,14,GOLD,true);
        balance.setPadding(dp(4),0,0,0);
        details.addView(balance);
        words.addView(details,new LinearLayout.LayoutParams(-1,-2));
        family.addView(words,new LinearLayout.LayoutParams(0,-2,1));
        if(dog!=null){
            DogPreview icon=new DogPreview(owner);icon.setDog(dog);
            family.addView(icon,new LinearLayout.LayoutParams(dp(46),dp(46)));
        }
        card.addView(family,new LinearLayout.LayoutParams(-1,-2));

        // Five rows keep all seven actions in sight on a 320 x 640 dp phone.
        buttons(0);buttons(1);buttons(2,3);buttons(4,5);buttons(6);
        card.setPadding(0,0,0,dp(13));
        dialog.setContentView(surround);
        Window window=dialog.getWindow();
        window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
        window.setDimAmount(.64f);
        dialog.show();
        window.setLayout(-1,-2);
    }

    private int dp(int n){return Math.round(n*owner.getResources().getDisplayMetrics().density);}
    private LinearLayout row(){
        LinearLayout row=new LinearLayout(owner);
        row.setGravity(Gravity.CENTER_VERTICAL);row.setBaselineAligned(false);
        return row;
    }
    private TextView label(String value,int size,int ink,boolean bold){
        TextView text=new TextView(owner);
        text.setText(value);text.setTextSize(size);text.setTextColor(ink);
        text.setSingleLine();text.setEllipsize(TextUtils.TruncateAt.END);
        if(bold)text.setTypeface(Typeface.DEFAULT_BOLD);
        return text;
    }
    private void buttons(int... indexes){
        LinearLayout row=row();
        row.setPadding(dp(12),dp(8),dp(12),0);
        boolean pair=indexes.length==2;
        for(int index:indexes){
            Button button=new Button(owner);
            int bg=index==0?GOLD:index==1?TEAL:index==6?0xff193247:CARD;
            int ink=index==0?NIGHT:INK;
            skin(button,bg,ink);
            button.setText(LABELS[index]);
            button.setTypeface(Typeface.DEFAULT_BOLD);button.setLetterSpacing(0);
            button.setTextSize(index==0?18:pair?14:15);
            button.setMinHeight(dp(index==0?54:48));
            button.setPadding(dp(6),dp(6),dp(6),dp(6));
            int side=dp(pair?18:21);
            Glyph glyph=new Glyph(index,index<2?ink:MINT);
            glyph.setBounds(0,0,side,side);
            button.setCompoundDrawablesRelative(glyph,null,null,null);
            button.setCompoundDrawablePadding(dp(pair?4:8));
            button.setOnClickListener(v->{
                if(!dialog.isShowing()||owner.isFinishing()||owner.isDestroyed())return;
                dialog.dismiss();
                if(actions[index]!=null)actions[index].run();
            });
            LinearLayout.LayoutParams cell=new LinearLayout.LayoutParams(0,-1,1);
            if(index!=indexes[0])cell.leftMargin=dp(8);
            row.addView(button,cell);
        }
        card.addView(row,new LinearLayout.LayoutParams(-1,-2));
    }

    /** The sunset reflected in the bay beneath the pause heading. */
    private static final class Waterfront extends View {
        private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
        private static final int[] ROOFS={19,11,16,25,14,10,17,9,12,6,4,3,5,8,15,21,12,17};
        Waterfront(Context ctx){
            super(ctx);
            setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{NIGHT,0xff29566a,0xffdb8a76}));
        }
        @Override protected void onDraw(Canvas c){
            float unit=getResources().getDisplayMetrics().density;
            float width=getWidth()/unit;
            c.save();c.translate(0,getHeight());c.scale(unit,unit);
            paint.setColor(GOLD);c.drawCircle(width*.64f,-13,12,paint);
            float block=width/ROOFS.length;
            for(int i=0;i<ROOFS.length;i++){
                float x=i*block,top=-10-ROOFS[i];
                paint.setColor((i&1)==0?0xff21465a:0xff193448);
                c.drawRect(x,top,x+block+.5f,-9,paint);
                paint.setColor(0xffffd795);
                for(int level=0;level<ROOFS[i]/6;level++)
                    c.drawRect(x+4,top+3+5*level,x+7,top+5+5*level,paint);
            }
            paint.setColor(TEAL);c.drawRect(0,-10,width,0,paint);
            paint.setColor(GOLD);
            for(int i=0;i<3;i++)c.drawRect(width*.64f-15+4*i,-9+3*i,width*.64f+15-4*i,-8+3*i,paint);
            paint.setColor(MINT);
            c.drawRect(13,-7,61,-6,paint);c.drawRect(47,-4,96,-3,paint);
            c.drawRect(width-62,-6,width-22,-5,paint);c.restore();
        }
    }

    private static final class Glyph extends Drawable {
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path path=new Path();
        private final int kind;
        Glyph(int kind,int color){
            this.kind=kind;p.setColor(color);p.setStrokeWidth(2);
            p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);
        }
        @Override public void draw(Canvas c){
            c.save();c.translate(getBounds().left,getBounds().top);
            float scale=getBounds().width()/24f;c.scale(scale,scale);
            p.setStyle(Paint.Style.STROKE);path.rewind();
            switch(kind){
                case 0:
                    p.setStyle(Paint.Style.FILL);path.moveTo(6,3);path.lineTo(21,12);path.lineTo(6,21);
                    path.close();c.drawPath(path,p);break;
                case 1:
                    c.drawRoundRect(4,3,20,21,3,3,p);c.drawLine(8,3,8,21,p);
                    c.drawLine(11,8,16,8,p);c.drawLine(11,12,15,12,p);break;
                case 2:
                    c.drawRoundRect(3,3,21,21,3,3,p);c.drawRect(8,3,16,9,p);c.drawRect(7,14,17,21,p);break;
                case 3:
                    path.moveTo(8,17);path.lineTo(8,6);path.lineTo(20,3);path.lineTo(20,14);
                    c.drawPath(path,p);p.setStyle(Paint.Style.FILL);
                    c.drawOval(1,14,9,21,p);c.drawOval(13,11,21,18,p);break;
                case 4:
                    for(int y=5;y<=19;y+=7){
                        int x=y==12?15:9;
                        c.drawLine(3,y,x-2,y,p);c.drawCircle(x,y,2,p);c.drawLine(x+2,y,21,y,p);
                    }break;
                case 5:
                    c.drawCircle(12,12,10,p);path.moveTo(9,9);path.cubicTo(9,5,16,5,15,10);
                    path.quadTo(15,12,12,13);path.lineTo(12,14);c.drawPath(path,p);
                    c.drawPoint(12,17,p);break;
                case 6:
                    path.moveTo(3,11);path.lineTo(12,3);path.lineTo(21,11);
                    path.moveTo(5,10);path.lineTo(5,21);path.lineTo(19,21);path.lineTo(19,10);
                    c.drawPath(path,p);c.drawRect(10,14,14,21,p);break;
            }
            c.restore();
        }
        @Override public void setAlpha(int alpha){p.setAlpha(alpha);}
        @Override public void setColorFilter(ColorFilter filter){p.setColorFilter(filter);}
        @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
    }
}
