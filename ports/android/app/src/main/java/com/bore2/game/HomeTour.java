package com.bore2.game;

import android.app.AlertDialog;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.view.Gravity;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import static com.bore2.game.LifeDeck.*;

/** Listings for the actual lots around the household or a starting town. */
final class HomeTour {
    interface Visit {void preview(int x,int y);}
    private final Context context;
    private final LinearLayout list;
    private final AlertDialog dialog;

    private int dp(int v){return Math.round(context.getResources().getDisplayMetrics().density*v);}
    private TextView label(String text,int color,int size,boolean strong){
        TextView t=new TextView(context);t.setText(text);t.setTextColor(color);t.setTextSize(size);
        if(strong)t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }
    HomeTour(Context c,int cash,int[] places,int fromX,int fromY,int day,boolean purchase,Visit visit,Runnable back){
        context=c;
        list=new LinearLayout(c);list.setOrientation(LinearLayout.VERTICAL);
        list.setPadding(dp(12),dp(6),dp(12),0);
        ScrollView scroll=new ScrollView(c);scroll.addView(list);
        dialog=new AlertDialog.Builder(c).setTitle(purchase?"Homes in Bore City":"Find your first home").setView(scroll)
            .setNegativeButton("Back",(d,w)->{if(back!=null)back.run();}).create();
        if(back!=null)dialog.setOnCancelListener(d->back.run());
        list.addView(label(purchase?"Household funds · $"+cash:
                "$"+LifeRules.LEASE+" to move in   ·   $"+LifeRules.DAILY_RENT+" per day",GOLD,16,true));
        TextView hint=label(purchase?"Choose a home for your household.":cash<LifeRules.LEASE?"You have $"+cash+". You can still visit before you rent.":
                "You’ll have $"+(cash-LifeRules.LEASE)+" after moving in. Pick a home to preview the trip.",MUTED,14,false);
        hint.setPadding(0,dp(5),0,dp(10));list.addView(hint);
        int total=0;
        for(int place:places){
            int x=LifeRules.x(place),y=LifeRules.y(place);
            int[] path=purchase||fromX==x&&fromY==y?new int[0]:NativeWorld.route(fromX,fromY,x,y);
            if(!purchase&&!LifeRules.validRoute(fromX,fromY,x,y,path))continue;
            int floors=Math.max(1,NativeWorld.storeys(x,y));
            String title=NativeWorld.describe(x,y,day).split("[|\n]",2)[0].trim();
            int[] tile=purchase?NativeWorld.tiles(x,y,1):null;
            int price=tile!=null&&tile.length==9?LifeRules.starterPrice((tile[4]>>>3)&63):0;
            if(purchase&&(price==0||price>cash))continue;
            String info=floors+(floors==1?" floor":" floors")+"  ·  "+(purchase?"$"+price:path.length==0?"You’re here":
                LifeRules.travelMinutes(path.length)+" min  ·  "+LifeRules.travelEnergy(path.length)+" energy");
            String action=purchase?"Review home":path.length==0?"Review lease":"Preview trip";
            LinearLayout card=new LinearLayout(c);card.setGravity(Gravity.CENTER_VERTICAL);
            card.setPadding(dp(6),dp(9),dp(10),dp(9));
            card.setBackground(round(CARD,dp(13)));
            card.addView(new HouseIcon(c,x,y,floors),new LinearLayout.LayoutParams(dp(56),dp(56)));
            LinearLayout words=new LinearLayout(c);words.setOrientation(LinearLayout.VERTICAL);
            words.setPadding(dp(9),0,0,0);
            words.addView(label(title,INK,16,true));words.addView(label(info,MUTED,13,false));
            words.addView(label(action,MINT,13,true));
            card.addView(words,new LinearLayout.LayoutParams(0,-2,1));
            card.setFocusable(true);
            card.setOnClickListener(v->{dialog.dismiss();visit.preview(x,y);});
            card.setContentDescription(title+". "+info+". "+action);
            LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(-1,-2);
            params.bottomMargin=dp(7);list.addView(card,params);
            if(++total==8)break;
        }
        if(total==0)list.addView(label(purchase?"No homes in this price range.":
                "No reachable rentals here. Return to your location in Places and try again.",INK,15,true));
    }
    void show(){dialog.show();}

    /** Small illustrated listing icons, with roof and siding keyed to the address. */
    private static final class HouseIcon extends View {
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        final Path roof=new Path();
        final int wall,floors;
        HouseIcon(Context c,int x,int y,int floors){
            super(c);this.floors=Math.min(floors,3);
            wall=new int[]{0xffffcd70,0xfff38a69,0xff84d4bf,0xfff8e7c1}[(x+3*y)&3];
            int eaves=35-8*this.floors;
            roof.moveTo(7,eaves);roof.lineTo(26,eaves-10);roof.lineTo(45,eaves);roof.close();
        }
        @Override protected void onDraw(Canvas c){
            c.save();c.scale(getWidth()/56f,getHeight()/56f);
            p.setColor(0xff89c4d4);c.drawCircle(28,28,27,p);
            p.setColor(INK);c.drawCircle(40,13,6,p);
            p.setColor(TEAL);c.drawOval(8,39,48,50,p);
            p.setColor(wall);c.drawRect(11,35-8*floors,41,45,p);
            p.setColor(NIGHT);c.drawPath(roof,p);c.drawRect(23,36,29,45,p);
            for(int row=0;row<floors;row++)for(int x=15;x<=33;x+=9){
                if(row==0&&x==24)continue;
                c.drawRect(x,36-row*8,x+4,41-row*8,p);
            }
            p.setColor(TEAL);c.drawRect(45,36,47,46,p);c.drawOval(41,22,51,40,p);c.restore();
        }
    }
}
