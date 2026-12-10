package com.bore2.game;

import android.app.Activity;
import android.app.Dialog;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.view.Gravity;
import android.view.Window;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.function.IntConsumer;

import static com.bore2.game.LifeDeck.*;

/** The title's world library and new-world setup. A draft never writes a save. */
final class WorldSelect {
    static final int COUNT=3, STARTER_SEED=1234;
    record Slot(boolean saved,String name,int day,int funds){}
    interface Create { void start(int slot,boolean generated,boolean customize); }

    private final Activity owner;
    private final Slot[] slots;
    private final int current;
    private final IntConsumer play;
    private final Create create;
    private final Dialog dialog;
    private final ScrollView scroll;
    private final LinearLayout content;
    private int draft=-1;

    static int validSlot(int slot){return slot>=0&&slot<COUNT?slot:0;}

    WorldSelect(Activity owner,Slot[] slots,int current,IntConsumer play,Create create){
        this.owner=owner;this.slots=slots;this.current=current;this.play=play;this.create=create;
        dialog=new Dialog(owner){
            @Override public void onBackPressed(){back();}
        };
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        scroll=new ScrollView(owner){
            @Override protected void onMeasure(int width,int height){
                int capped=Math.min(MeasureSpec.getSize(width),dp(496));
                super.onMeasure(MeasureSpec.makeMeasureSpec(capped,MeasureSpec.EXACTLY),height);
            }
        };
        scroll.setFillViewport(true);
        scroll.setBackground(round(NIGHT,dp(24)));
        scroll.setClipToOutline(true);
        content=column();
        scroll.addView(content,new ScrollView.LayoutParams(-1,-2));
        FrameLayout surround=new FrameLayout(owner);
        surround.setPadding(dp(10),dp(10),dp(10),dp(10));
        surround.addView(scroll,new FrameLayout.LayoutParams(-1,-2,Gravity.CENTER));
        dialog.setContentView(surround);
    }

    void show(){
        library();
        Window window=dialog.getWindow();
        window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
        window.setDimAmount(.72f);
        dialog.show();
        window.setLayout(-1,-2);
    }

    private void back(){
        if(draft<0)dialog.dismiss();else library();
    }

    private void page(String title,String close){
        content.removeAllViews();scroll.scrollTo(0,0);
        dialog.setTitle(title);
        LinearLayout top=new LinearLayout(owner);
        top.setGravity(Gravity.CENTER_VERTICAL);
        top.setPadding(dp(16),dp(10),dp(12),dp(10));
        top.setBackground(new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
            new int[]{0xff194858,0xff183047}));
        TextView heading=label(title,24,INK,true);
        if(Build.VERSION.SDK_INT>=28)heading.setAccessibilityHeading(true);
        top.addView(heading,new LinearLayout.LayoutParams(0,-2,1));
        top.addView(button(close,CARD,this::back));
        content.addView(top,new LinearLayout.LayoutParams(-1,-2));
    }

    private void library(){
        draft=-1;
        page("Worlds","Close");
        LinearLayout cards=body();
        for(int i=0;i<slots.length;i++){
            int slot=i;
            Slot saved=slots[slot];
            LinearLayout card=new LinearLayout(owner);
            card.setGravity(Gravity.CENTER_VERTICAL);
            card.setPadding(dp(12),dp(9),dp(9),dp(9));
            card.setBackground(round(saved.saved()&&slot==current?0xff224b56:CARD,dp(16)));
            LinearLayout words=column();
            words.addView(label("World "+(slot+1),12,MINT,true));
            words.addView(label(saved.saved()?saved.name():"New life",18,INK,true));
            if(saved.saved())words.addView(label("Day "+((long)saved.day()+1)+"  ·  $"+saved.funds(),13,MUTED,false));
            card.addView(words,new LinearLayout.LayoutParams(0,-2,1));
            Button action=button(saved.saved()?"Play":"Create world",saved.saved()?GOLD:TEAL,()->{
                if(saved.saved()){dialog.dismiss();play.accept(slot);}else setup(slot);
            });
            action.setContentDescription((saved.saved()?"Play world ":"Create world ")+(slot+1));
            card.addView(action,new LinearLayout.LayoutParams(-2,-2));
            cards.addView(card,block(8));
        }
    }

    private void setup(int slot){
        draft=slot;
        page("Create world "+(slot+1),"Back");
        LinearLayout body=body();
        RadioGroup choices=new RadioGroup(owner);
        choices.setOrientation(LinearLayout.VERTICAL);
        RadioButton original=choice("San Boreas","Start in the original town with familiar streets and homes.");
        RadioButton generated=choice("New map","Generate a different town, with new streets, homes and neighbors.");
        choices.addView(original,block(8));
        choices.addView(generated,block(8));
        choices.check(original.getId());
        body.addView(choices);
        body.addView(button("Play",GOLD,()->start(slot,generated.isChecked(),false)),block(14));
        body.addView(button("Create a Bore",TEAL,()->start(slot,generated.isChecked(),true)),block(8));
    }

    private RadioButton choice(String title,String detail){
        RadioButton choice=new RadioButton(owner);
        choice.setId(android.view.View.generateViewId());
        choice.setText(title+"\n"+detail);
        choice.setTextColor(INK);choice.setTextSize(15);
        choice.setButtonTintList(android.content.res.ColorStateList.valueOf(MINT));
        choice.setPadding(dp(8),dp(11),dp(10),dp(11));
        choice.setBackground(round(CARD,dp(14)));
        return choice;
    }

    private void start(int slot,boolean generated,boolean customize){
        if(!dialog.isShowing())return;
        dialog.dismiss();create.start(slot,generated,customize);
    }
    private LinearLayout body(){
        LinearLayout body=column();
        body.setPadding(dp(12),dp(4),dp(12),dp(14));
        content.addView(body,new LinearLayout.LayoutParams(-1,-2));
        return body;
    }
    private LinearLayout column(){
        LinearLayout layout=new LinearLayout(owner);
        layout.setOrientation(LinearLayout.VERTICAL);
        return layout;
    }
    private LinearLayout.LayoutParams block(int margin){
        LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(-1,-2);
        params.topMargin=dp(margin);
        return params;
    }
    private TextView label(String text,int size,int color,boolean bold){
        TextView label=new TextView(owner);
        label.setText(text);label.setTextSize(size);label.setTextColor(color);
        if(bold)label.setTypeface(Typeface.DEFAULT_BOLD);
        return label;
    }
    private Button button(String text,int color,Runnable action){
        Button button=new Button(owner);
        skin(button,color,color==GOLD?NIGHT:INK);
        button.setText(text);button.setTextSize(color==GOLD?17:14);
        button.setMinHeight(dp(48));
        button.setPadding(dp(12),dp(5),dp(12),dp(5));
        button.setOnClickListener(v->action.run());
        return button;
    }
    private int dp(int n){return Math.round(n*owner.getResources().getDisplayMetrics().density);}
}
