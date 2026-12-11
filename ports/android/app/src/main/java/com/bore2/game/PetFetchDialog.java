package com.bore2.game;

import android.app.AlertDialog;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.os.SystemClock;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.function.Consumer;

/** A real-time, three-throw park activity. The life changes only on Finish. */
final class PetFetchDialog {
    private static final String[] LANES={"Left","Middle","Right"};
    private final MainActivity owner;
    private final FamilyDog dog;
    private final FetchRound round;
    private final Consumer<FetchRound.Outcome> completion;
    private final Button[] aim=new Button[3];
    private Button launch;
    private TextView status;
    private AlertDialog dialog;
    private Field field;
    private int lane=1;
    private String shownStatus="";

    PetFetchDialog(MainActivity owner,FamilyDog dog,long seed,Consumer<FetchRound.Outcome> completion){
        this.owner=owner;this.dog=dog;this.completion=completion;
        round=new FetchRound(seed,dog.trait);
    }
    private int dp(int n){return Math.round(n*owner.getResources().getDisplayMetrics().density);}
    void show(){
        LinearLayout body=new LinearLayout(owner);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(12),dp(4),dp(12),dp(8));
        status=new TextView(owner);status.setTextSize(14);body.addView(status);
        field=new Field();
        int height=owner.getResources().getConfiguration().screenHeightDp<440?136:200;
        body.addView(field,new LinearLayout.LayoutParams(-1,dp(height)));
        LinearLayout row=new LinearLayout(owner);
        for(int i=0;i<3;i++){
            final int target=i;
            Button button=new Button(owner);
            button.setAllCaps(false);button.setMinWidth(0);button.setMinimumWidth(0);
            button.setOnClickListener(v->{lane=target;refresh();field.invalidate();});
            row.addView(button,new LinearLayout.LayoutParams(0,-2,1));aim[i]=button;
        }
        body.addView(row);
        launch=new Button(owner);launch.setAllCaps(false);launch.setText("Throw");
        launch.setOnClickListener(v->{if(round.release(lane,field.time(),field.presentedAt)){field.presentedAt=-1;refresh();field.invalidate();}});
        body.addView(launch);
        TextView help=new TextView(owner);help.setTextSize(13);
        help.setText("Aim for the marked lane. Throw when the moving power marker enters the gold zone. Three throws; cancel any time without spending needs. Finishing costs 30 game minutes, 6 energy and 3 food, and 12 of your dog's food.");
        body.addView(help);
        ScrollView scroll=new ScrollView(owner);scroll.addView(body);
        dialog=new AlertDialog.Builder(owner).setTitle("Park fetch · "+dog.name).setView(scroll)
            .setNegativeButton("Cancel",null).setPositiveButton("Finish",(d,i)->{
                FetchRound.Outcome outcome=round.claim(field.time());
                if(outcome!=null)completion.accept(outcome);
            }).create();
        dialog.setOnDismissListener(d->field.stop());
        dialog.show();refresh();
    }
    private void refresh(){
        if(field==null||dialog==null||!dialog.isShowing())return;
        long now=field.time();boolean ready=round.ready(now),done=round.finished(now);
        String message;
        if(done)message="Round complete · "+round.hits()+"/3 targets. Finish to collect rewards.";
        else if(ready){
            FetchRound.Target target=round.target();
            message="Throw "+(round.count()+1)+"/3 · Aim "+LANES[target.lane()]+" · "+round.hits()+" hits";
        }else message=dog.name+" is retrieving the ball · "+round.hits()+" hits";
        if(!message.equals(shownStatus)){shownStatus=message;status.setText(message);}
        for(int i=0;i<3;i++){
            String label=(i==lane?"✓ ":"")+LANES[i];
            if(!label.contentEquals(aim[i].getText()))aim[i].setText(label);
            if(aim[i].isEnabled()!=ready)aim[i].setEnabled(ready);
        }
        boolean canThrow=round.canRelease(now,field.presentedAt);
        if(launch.isEnabled()!=canThrow)launch.setEnabled(canThrow);
        Button finish=dialog.getButton(AlertDialog.BUTTON_POSITIVE);
        if(finish!=null&&finish.isEnabled()!=done)finish.setEnabled(done);
    }

    private final class Field extends View {
        private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
        private final DogSprite sprite=new DogSprite();
        private long elapsed,started,presentedAt=-1;
        private boolean running;
        private final Runnable frame=new Runnable(){
            @Override public void run(){
                if(!running)return;
                refresh();invalidate();
                if(!round.finished(time()))postDelayed(this,40);
            }
        };
        Field(){
            super(owner);
            setContentDescription("Park, target, power meter and animated dog retrieving the ball");
        }
        long time(){return elapsed+(running?Math.max(0,SystemClock.uptimeMillis()-started):0);}
        private void resume(){
            if(running)return;
            started=SystemClock.uptimeMillis();running=true;
            removeCallbacks(frame);post(frame);
        }
        void stop(){
            if(running){elapsed=time();running=false;}
            removeCallbacks(frame);
        }
        @Override public void onWindowFocusChanged(boolean focus){
            super.onWindowFocusChanged(focus);
            if(focus&&isShown())resume();else stop();
        }
        @Override protected void onAttachedToWindow(){super.onAttachedToWindow();if(hasWindowFocus()&&isShown())resume();}
        @Override protected void onDetachedFromWindow(){stop();super.onDetachedFromWindow();}
        @Override protected void onWindowVisibilityChanged(int visibility){
            super.onWindowVisibilityChanged(visibility);
            if(visibility!=VISIBLE)stop();else if(hasWindowFocus()&&isShown())resume();
        }
        private void rect(Canvas c,float x,float y,float w,float h,int color){
            paint.setStyle(Paint.Style.FILL);paint.setColor(color);c.drawRect(x,y,x+w,y+h,paint);
        }
        private void circle(Canvas c,float x,float y,float r,int color){
            paint.setStyle(Paint.Style.FILL);paint.setColor(color);c.drawCircle(x,y,r,paint);
        }
        private void label(Canvas c,String s,float x,float y,int color,float size){
            paint.setStyle(Paint.Style.FILL);paint.setColor(color);paint.setTextSize(size);
            paint.setTextAlign(Paint.Align.CENTER);c.drawText(s,x,y,paint);
        }
        private float laneX(int i){return 65+85*i;}
        private float powerY(int power){return 155-power*1.15f;}
        private float smooth(float v){v=Math.max(0,Math.min(1,v));return v*v*(3-2*v);}
        @Override protected void onDraw(Canvas c){
            super.onDraw(c);
            c.drawColor(0xff163d36);
            float scale=Math.min(getWidth()/300f,getHeight()/200f);
            if(scale<=0)return;
            c.save();c.translate((getWidth()-300*scale)*.5f,(getHeight()-200*scale)*.5f);c.scale(scale,scale);
            rect(c,10,10,280,170,0xff3b8654);
            for(int i=0;i<3;i++){
                rect(c,23+i*85,17,84,157,i%2==0?0xff428f5c:0xff38814f);
                label(c,LANES[i],laneX(i),29,0xffe7f2d7,11);
            }
            rect(c,laneX(lane)-40,172,80,4,0xfffee29a);
            long now=time();
            FetchRound.Throw last=round.last();
            boolean moving=last!=null&&!round.ready(now)&&!round.finished(now);
            FetchRound.Target target=moving?last.target():round.target();
            if(!round.finished(now)){
                circle(c,laneX(target.lane()),powerY(target.power()),13,0xfff4d16a);
                circle(c,laneX(target.lane()),powerY(target.power()),9,0xff855c2c);
                circle(c,laneX(target.lane()),powerY(target.power()),4,0xfff7efbc);
            }
            float dogX=150,dogY=161,ballX=150,ballY=166;
            if(moving){
                float t=Math.max(0,Math.min(1,(now-last.time())/(float)FetchRound.RETURN_MS));
                float x=laneX(last.lane()),y=powerY(last.power());
                float flight=Math.min(1,t/.28f);
                ballX=150+(x-150)*flight;ballY=166+(y-166)*flight-(float)Math.sin(flight*Math.PI)*23;
                float reach=t<.63f?smooth((t-.08f)/.55f):1-smooth((t-.63f)/.37f);
                dogX=150+(x-150)*reach;dogY=161+(y-161)*reach;
                if(t>=.63f){
                    float returning=Math.max(0f,Math.min(1f,(t-.63f)/.37f));
                    float carry=(float)Math.sin(returning*Math.PI);
                    ballX=dogX+7*carry;ballY=dogY+5*returning-3*carry;
                }
                if(t>=.48f)label(c,last.hit()?"Great fetch!":"Retrieved!",150,14,0xfffef1a6,11);
            }
            paint.setColor(0x60303226);paint.setStyle(Paint.Style.FILL);
            c.drawOval(dogX-13,dogY+10,dogX+13,dogY+15,paint);
            sprite.draw(c,dog,dogX,dogY,30f/DogPortrait.WIDTH,now);
            circle(c,ballX+1,ballY+2,5,0xff526b37);circle(c,ballX,ballY,4,0xffebdc62);
            circle(c,ballX-1,ballY-1,1.5f,Color.WHITE);
            rect(c,24,185,252,8,0xff183d35);
            if(round.ready(now)){
                float lower=Math.max(0,target.power()-round.tolerance()),upper=Math.min(100,target.power()+round.tolerance());
                rect(c,24+lower*2.52f,185,(upper-lower)*2.52f,8,0xffffcd63);
                rect(c,24+round.meter(now)*2.52f-1.5f,182,3,14,Color.WHITE);
                presentedAt=now; // Actual visible marker, not a later touch timestamp.
            }else if(moving){
                presentedAt=-1;
                rect(c,24,185,252*Math.min(1,(now-last.time())/(float)FetchRound.RETURN_MS),8,0xffbadbad);
            }
            c.restore();
        }
    }
}
