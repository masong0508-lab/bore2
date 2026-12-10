package com.bore2.game;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Dialog;
import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.os.SystemClock;
import android.text.InputType;
import android.view.ContextThemeWrapper;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;
import com.bore2.game.FamilyDraft.Page;
import java.util.function.IntConsumer;

import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;
import static android.view.ViewGroup.LayoutParams.WRAP_CONTENT;

/** A single modal keeps the game untouched while the player tries different families. */
final class FamilyCreator {
    interface Listener {void start(String name,AvatarStyle style,FamilyDog dog);}

    private static final int NAVY=0xff102338,TEAL=0xff0b776b,IVORY=0xfffff5de,GOLD=0xffffca68;
    private static final int PAPER=0xfffffcf4,MUTED=0xff435869,STUDIO=0xff263c40;
    private final Activity owner;
    private final Context ui;
    private final Listener listener;
    private final FamilyDraft draft;
    private final Dialog dialog;
    private final LinearLayout sheet;
    private final LinearLayout portraits;
    private final LinearLayout form;
    private final ScrollView scroll;
    private final TextView heading,step;
    private final View[] progress;
    private final Button previous,forward;
    private EditText name;
    private long lastPageChange;
    private int revision;

    FamilyCreator(Activity ctx,boolean replacing,Listener listener){
        owner=ctx;
        ui=new ContextThemeWrapper(ctx,android.R.style.Theme_Material_Light_NoActionBar);
        this.listener=listener;
        draft=new FamilyDraft(replacing);
        dialog=new Dialog(ctx){
            @Override public void onBackPressed(){back();}
        };
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        dialog.setCanceledOnTouchOutside(false);

        FrameLayout surround=new FrameLayout(ui);
        surround.setPadding(dp(10),dp(8),dp(10),dp(8));
        sheet=new LinearLayout(ui){
            @Override protected void onMeasure(int widthSpec,int heightSpec){
                super.onMeasure(limit(widthSpec,760),limit(heightSpec,676));
            }
            private int limit(int spec,int max){
                return MeasureSpec.makeMeasureSpec(Math.min(MeasureSpec.getSize(spec),dp(max)),MeasureSpec.EXACTLY);
            }
        };
        sheet.setOrientation(LinearLayout.VERTICAL);
        sheet.setBackground(tile(NAVY,20));
        sheet.setClipToOutline(true);
        surround.addView(sheet,new FrameLayout.LayoutParams(MATCH_PARENT,MATCH_PARENT,Gravity.CENTER));
        LinearLayout top=row();
        top.setPadding(dp(18),dp(12),dp(18),dp(12));
        heading=text("",22,IVORY,true);
        step=text("",14,GOLD,true);
        top.addView(heading,weight(1));
        top.addView(step);
        sheet.addView(top,fill());
        LinearLayout track=row();
        progress=new View[replacing?4:3];
        for(int i=0;i<progress.length;i++){
            LinearLayout.LayoutParams segment=new LinearLayout.LayoutParams(0,dp(4),1);
            if(i>0)segment.leftMargin=dp(4);
            progress[i]=new View(ui);
            track.addView(progress[i],segment);
        }
        sheet.addView(track,fill());

        portraits=row();
        portraits.setBackground(tile(STUDIO,15));
        portraits.setClipToOutline(true);
        form=new LinearLayout(ui);
        form.setOrientation(LinearLayout.VERTICAL);
        form.setFocusableInTouchMode(true);
        scroll=new ScrollView(ui);
        scroll.setVerticalFadingEdgeEnabled(false);
        scroll.addView(form,new ScrollView.LayoutParams(MATCH_PARENT,WRAP_CONTENT));
        sheet.addView(new Studio(),new LinearLayout.LayoutParams(MATCH_PARENT,0,1));

        LinearLayout bottom=row();
        bottom.setPadding(dp(12),dp(10),dp(12),dp(10));
        previous=button("",NAVY,IVORY,this::back);
        forward=button("",GOLD,NAVY,this::advance);
        bottom.addView(previous,weight(2));
        bottom.addView(forward,weight(3));
        sheet.addView(bottom,fill());
        dialog.setContentView(surround);
    }

    // Pin the live preview while the options scroll. Re-measure on rotation and
    // keyboard resize without rebuilding the inputs or losing a half-typed name.
    private final class Studio extends LinearLayout {
        Studio(){
            super(ui);
            setBackgroundColor(IVORY);
            setPadding(dp(14),dp(12),dp(14),dp(8));
            addView(portraits);addView(scroll);
        }
        @Override protected void onMeasure(int widthSpec,int heightSpec){
            int width=MeasureSpec.getSize(widthSpec),height=MeasureSpec.getSize(heightSpec);
            boolean wide=width>=dp(534)||(width>=dp(390)&&height<dp(265));
            setOrientation(wide?HORIZONTAL:VERTICAL);
            LayoutParams preview=(LayoutParams)portraits.getLayoutParams();
            preview.width=wide?Math.round(width*.34f):MATCH_PARENT;
            preview.height=wide?MATCH_PARENT:Math.min(dp(198),Math.round(height*.32f));
            preview.setMargins(0,0,wide?dp(16):0,wide?0:dp(8));
            portraits.setVisibility(height<dp(wide?105:224)?GONE:VISIBLE);
            LayoutParams controls=(LayoutParams)scroll.getLayoutParams();
            controls.width=wide?0:MATCH_PARENT;
            controls.height=wide?MATCH_PARENT:0;
            controls.weight=1;
            super.onMeasure(widthSpec,heightSpec);
        }
    }

    void show(){
        if(dialog.isShowing()||owner.isFinishing()||owner.isDestroyed()||draft.page()==Page.DONE)return;
        Window window=dialog.getWindow();
        window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
        window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN|
            WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        render();
        dialog.show();
        window.setLayout(MATCH_PARENT,MATCH_PARENT);
    }

    private void render(){
        revision++;
        name=null;
        portraits.removeAllViews();
        form.removeAllViews();
        step.setText((draft.page().ordinal()+1)+" / "+progress.length);
        for(int i=0;i<progress.length;i++)
            progress[i].setBackgroundColor(i<=draft.page().ordinal()?GOLD:0xff435869);
        previous.setText(draft.page()==Page.BORE?"Cancel":"Back");
        switch(draft.page()){
            case BORE:character();break;
            case DOG:companion();break;
            case REVIEW:summary();break;
            case REPLACE:replacement();break;
            default:return;
        }
        dialog.setTitle(heading.getText());
        form.requestFocus();
        scroll.scrollTo(0,0);
    }

    private void readName(){
        if(name!=null)draft.typeName(name.getText().toString());
    }
    private void hideKeyboard(){
        InputMethodManager keyboard=owner.getSystemService(InputMethodManager.class);
        if(keyboard!=null)keyboard.hideSoftInputFromWindow(sheet.getWindowToken(),0);
    }
    private void back(){
        if(!dialog.isShowing())return;
        readName();
        hideKeyboard();
        if(draft.back()){lastPageChange=SystemClock.uptimeMillis();render();return;}
        if(!draft.changed()){dialog.dismiss();return;}
        new AlertDialog.Builder(owner).setTitle("Discard this family?")
            .setMessage("You’ll lose your edits here. Your saved life will stay as it is.")
            .setPositiveButton("Discard",(d,which)->dialog.dismiss())
            .setNegativeButton("Keep editing",null).show();
    }
    private void advance(){
        long now=SystemClock.uptimeMillis();
        if(!dialog.isShowing()||owner.isFinishing()||owner.isDestroyed()||now-lastPageChange<400)return;
        readName();
        if(draft.start()){
            hideKeyboard();
            dialog.dismiss();
            listener.start(draft.name(),draft.style(),draft.dog());
        }else if(draft.next()){
            lastPageChange=now;hideKeyboard();render();
        }else if(name!=null){
            name.requestFocus();
            name.setError(draft.page()==Page.DOG?"Give your dog a name":"Enter your name");
        }
    }

    private void character(){
        heading.setText("Create a Bore");
        forward.setText("Next");
        AvatarPreview preview=new AvatarPreview(ui,draft.style());
        portrait(preview);
        nameField("Your name",draft.name());
        for(int i=0;i<AvatarStyle.FIELDS.length;i++){
            final int field=i;
            option(AvatarStyle.FIELDS[i],AvatarStyle.options(i),draft.style().choice(i),i,value->{
                if(draft.style().choice(field)==value)return;
                draft.dress(field,value);
                preview.appearance(draft.style());
            });
        }
        note("You can change your look later in Character.");
    }

    private void companion(){
        heading.setText("Family dog");
        forward.setText("Review family");
        boolean together=draft.dog()!=null;
        DogPreview dog=new DogPreview(ui);
        dog.setDog(draft.petPreview());
        portrait(dog);
        LinearLayout choices=row();
        Button solo=button("Just me",together?PAPER:TEAL,together?NAVY:Color.WHITE,()->chooseDog(false));
        Button add=button("Add dog · Free",together?TEAL:PAPER,together?Color.WHITE:NAVY,()->chooseDog(true));
        solo.setSelected(!together);add.setSelected(together);
        choices.addView(solo,weight(2));
        LinearLayout.LayoutParams right=weight(3);right.leftMargin=dp(6);
        choices.addView(add,right);
        form.addView(choices,fill());
        if(!together){
            line("A friend for the journey",20,NAVY,true,18);
            note("Choose a name, breed and personality for one dog. Your starting funds stay the same.");
            note("Prefer to start solo? You can visit the Pet Center later.");
            return;
        }
        FamilyDog pet=draft.petPreview();
        nameField("Dog name",draft.dogName());
        TextView traits=text(FamilyDog.TEMPERAMENT[pet.trait],14,MUTED,false);
        String[][] values={FamilyDog.BREEDS,FamilyDog.COATS,FamilyDog.COLLARS,FamilyDog.TRAITS};
        String[] labels={"Breed","Coat","Collar","Personality"};
        int[] picks={pet.breed,pet.coat,pet.collar,pet.trait};
        for(int i=0;i<values.length;i++){
            final int field=i;
            option(labels[i],values[i],picks[i],-1,v->{
                if(picks[field]==v)return;
                picks[field]=v;
                draft.customize(picks[0],picks[1],picks[2],picks[3]);
                dog.setDog(draft.petPreview());
                traits.setText(FamilyDog.TEMPERAMENT[draft.petPreview().trait]);
            });
        }
        traits.setPadding(dp(4),dp(9),dp(4),dp(8));form.addView(traits,fill());
    }
    private void chooseDog(boolean include){
        if((draft.dog()!=null)==include)return;
        readName();
        draft.includeDog(include);
        hideKeyboard();render();
    }
    private void familyPortrait(){
        portrait(new AvatarPreview(ui,draft.style()));
        if(draft.dog()!=null){
            DogPreview dog=new DogPreview(ui);dog.setDog(draft.dog());portrait(dog);
        }
    }
    private void summary(){
        heading.setText("Your family");
        forward.setText(draft.replacing?"Continue":"Start life");
        familyPortrait();
        line(draft.name(),23,NAVY,true,2);
        FamilyDog dog=draft.dog();
        if(dog!=null){
            line(dog.summary(),17,TEAL,true,6);
            note(FamilyDog.TEMPERAMENT[dog.trait]);
        }else note("Starting solo. The Pet Center is open whenever you’re ready.");
        line("San Boreas",18,NAVY,true,16);
        line("Monday   ·   10:00 AM   ·   $250",16,TEAL,true,4);
        note("Find a home for $"+LifeRules.LEASE+", then pay $"+LifeRules.DAILY_RENT+" a day in rent.");
        if(draft.replacing)note("You’ll confirm before replacing your saved life.");
    }
    private void replacement(){
        heading.setText("Replace saved life?");
        forward.setText("Start life");
        familyPortrait();
        line("Start over with "+draft.name()+"?",20,NAVY,true,6);
        note("Starting this life will replace the saved world, home, pets, money and progress on this device.");
        line("This can’t be undone.",16,0xff973f28,true,12);
        note("To keep a copy, go back and export your current life from Life saves first.");
    }

    private void nameField(String title,String value){
        line(title,14,TEAL,true,6);
        name=new EditText(ui);
        name.setSingleLine(true);
        name.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_CAP_WORDS);
        name.setImeOptions(EditorInfo.IME_ACTION_DONE);
        name.setContentDescription(title);
        name.setHint(title);
        name.setTextColor(NAVY);
        name.setTextSize(18);
        name.setSelectAllOnFocus(true);
        name.setMinHeight(dp(48));
        name.setFilters(new android.text.InputFilter[]{(src,start,end,dest,lo,hi)->{
            int available=20-Character.codePointCount(dest,0,lo)-Character.codePointCount(dest,hi,dest.length());
            if(available<=0)return "";
            if(Character.codePointCount(src,start,end)<=available)return null;
            return src.subSequence(start,Character.offsetByCodePoints(src,start,available));
        }});
        name.setText(value);
        form.addView(name,fill());
    }
    private void option(String title,String[] values,int selected,int avatarField,IntConsumer pick){
        LinearLayout row=row();
        row.setBackground(tile(PAPER,10));
        row.setPadding(dp(12),0,dp(6),0);
        TextView label=text(title,14,NAVY,true);
        boolean swatch=avatarField>=0&&avatarField<4;
        if(swatch)swatch(label,avatarField);
        row.addView(label,weight(2));
        Spinner spinner=new Spinner(ui);
        spinner.setContentDescription(title);
        ArrayAdapter<String> options=new ArrayAdapter<>(ui,android.R.layout.simple_spinner_item,values);
        options.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(options);spinner.setSelection(selected);
        spinner.setMinimumHeight(dp(48));
        row.addView(spinner,weight(3));
        int current=revision;
        spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> p,View v,int index,long id){
                if(revision!=current||index<0||index>=values.length)return;
                pick.accept(index);
                if(swatch)swatch(label,avatarField);
            }
            @Override public void onNothingSelected(AdapterView<?> p){}
        });
        label.setOnClickListener(v->spinner.performClick());
        LinearLayout.LayoutParams params=fill();params.topMargin=dp(5);
        form.addView(row,params);
    }
    private void swatch(TextView label,int field){
        GradientDrawable sample=tile(0xff000000|draft.style().color(field),7);
        sample.setBounds(0,0,dp(14),dp(14));
        sample.setStroke(dp(1),0x50102338);
        label.setCompoundDrawablePadding(dp(7));
        label.setCompoundDrawablesRelative(sample,null,null,null);
    }
    private void portrait(View view){portraits.addView(view,new LinearLayout.LayoutParams(0,MATCH_PARENT,1));}
    private int dp(int value){return Math.round(value*owner.getResources().getDisplayMetrics().density);}
    private LinearLayout row(){
        LinearLayout row=new LinearLayout(ui);
        row.setBaselineAligned(false);row.setGravity(Gravity.CENTER_VERTICAL);return row;
    }
    private LinearLayout.LayoutParams fill(){return new LinearLayout.LayoutParams(MATCH_PARENT,WRAP_CONTENT);}
    private LinearLayout.LayoutParams weight(int n){return new LinearLayout.LayoutParams(0,WRAP_CONTENT,n);}
    private GradientDrawable tile(int color,int radius){
        GradientDrawable tile=new GradientDrawable();tile.setColor(color);tile.setCornerRadius(dp(radius));return tile;
    }
    private TextView text(String value,int size,int color,boolean bold){
        TextView label=new TextView(ui);label.setText(value);label.setTextSize(size);label.setTextColor(color);
        if(bold)label.setTypeface(Typeface.DEFAULT_BOLD);
        return label;
    }
    private void line(String value,int size,int color,boolean bold,int gap){
        TextView label=text(value,size,color,bold);
        label.setPadding(dp(4),dp(gap),dp(4),dp(2));
        form.addView(label,fill());
    }
    private void note(String value){line(value,15,MUTED,false,9);}
    private Button button(String label,int color,int ink,Runnable action){
        Button b=new Button(ui);
        b.setText(label);b.setTextColor(ink);b.setAllCaps(false);
        b.setTypeface(Typeface.DEFAULT_BOLD);b.setTextSize(15);
        b.setLetterSpacing(0);b.setStateListAnimator(null);
        b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(dp(48));
        b.setPadding(dp(6),dp(8),dp(6),dp(8));
        b.setBackground(new RippleDrawable(ColorStateList.valueOf(0x40368591),tile(color,13),null));
        b.setOnClickListener(v->action.run());return b;
    }
}
