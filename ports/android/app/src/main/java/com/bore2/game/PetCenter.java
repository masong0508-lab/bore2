package com.bore2.game;

import android.app.AlertDialog;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.text.InputFilter;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;
import com.bore2.game.FamilyDog.Action;
import static com.bore2.game.LifeDeck.*;

/** Browse and edit in a draft. The Activity owns money, game time and the saved dog. */
final class PetCenter {
    private final MainActivity owner;
    private final FamilyDog current;
    private final int cash;
    private AlertDialog center;

    PetCenter(MainActivity owner,FamilyDog current,int cash){
        this.owner=owner;this.current=current;this.cash=cash;
    }

    private int dp(int value){return Math.round(value*owner.getResources().getDisplayMetrics().density);}
    private LinearLayout row(){
        LinearLayout r=new LinearLayout(owner);r.setGravity(Gravity.CENTER_VERTICAL);
        r.setBaselineAligned(false);
        return r;
    }
    private static LinearLayout.LayoutParams share(){return new LinearLayout.LayoutParams(0,-2,1);}
    private TextView text(String value,int size,int color,boolean bold){
        TextView t=new TextView(owner);t.setText(value);t.setTextSize(size);t.setTextColor(color);
        if(bold)t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }
    private TextView caption(LinearLayout body,String value,int size,int color,boolean bold){
        TextView t=text(value,size,color,bold);
        t.setGravity(Gravity.CENTER);t.setPadding(0,dp(5),0,dp(3));
        body.addView(t,new LinearLayout.LayoutParams(-1,-2));
        return t;
    }
    private LinearLayout body(String title){
        LinearLayout body=new LinearLayout(owner);
        body.setOrientation(LinearLayout.VERTICAL);body.setFocusableInTouchMode(true);
        body.setPadding(dp(14),dp(12),dp(14),dp(12));
        LinearLayout top=row();
        top.setPadding(0,0,0,dp(10));
        top.addView(text(title,21,INK,true),share());
        TextView wallet=text("Funds $"+cash,13,GOLD,true);
        wallet.setBackground(round(CARD,dp(12)));
        wallet.setPadding(dp(10),dp(6),dp(10),dp(6));
        top.addView(wallet);body.addView(top);
        return body;
    }
    private AlertDialog dialog(LinearLayout body){
        // Scroll the whole sheet so no controls are stranded in landscape or above the IME.
        ScrollView scroll=new ScrollView(owner);
        scroll.setVerticalFadingEdgeEnabled(false);
        scroll.addView(body,new ScrollView.LayoutParams(-1,-2));
        return new AlertDialog.Builder(owner).setView(scroll).create();
    }

    private Button action(String label,int color,Runnable run){
        Button b=new Button(owner);skin(b,color,color==GOLD?NIGHT:INK);
        b.setText(label);b.setTextSize(15);b.setMinimumHeight(dp(48));
        b.setPadding(dp(5),dp(6),dp(5),dp(6));
        b.setOnClickListener(v->run.run());
        return b;
    }
    private Button button(LinearLayout body,String label,int color,boolean enabled,Runnable run){
        Button b=action(label,color,run);
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);
        lp.topMargin=dp(8);
        if(!enabled){
            b.setEnabled(false);b.setBackground(round(0xff183c48,dp(12)));b.setTextColor(0xffacd4d2);
        }
        body.addView(b,lp);
        return b;
    }
    private void footer(LinearLayout body,String back,Runnable cancel,String label,int color,Runnable next){
        LinearLayout pair=row();pair.setPadding(0,dp(8),0,0);
        LinearLayout.LayoutParams first=new LinearLayout.LayoutParams(0,-2,2);
        first.rightMargin=dp(8);
        pair.addView(action(back,CARD,cancel),first);
        pair.addView(action(label,color,next),new LinearLayout.LayoutParams(0,-2,3));
        body.addView(pair,new LinearLayout.LayoutParams(-1,-2));
    }

    private DogPreview portrait(LinearLayout body,FamilyDog dog,Spinner picker){
        FrameLayout stage=new FrameLayout(owner);
        GradientDrawable backdrop=new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{0xff205861,0xff1a474c,0xff13344c});
        backdrop.setCornerRadius(dp(16));stage.setBackground(backdrop);
        DogPreview view=new DogPreview(owner);
        view.setDog(dog);
        stage.addView(view,new FrameLayout.LayoutParams(-1,-1,Gravity.CENTER));
        if(picker!=null){
            for(int dir:new int[]{-1,1}){
                Button arrow=action(dir<0?"‹":"›",TEAL,()->{
                    int count=picker.getCount(),index=picker.getSelectedItemPosition();
                    if(index>=0&&count>0)picker.setSelection((index+dir+count)%count);
                });
                arrow.setTextSize(28);arrow.setPadding(0,0,0,0);
                arrow.setContentDescription(dir<0?"Previous dog":"Next dog");
                FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(dp(48),dp(48),
                        Gravity.CENTER_VERTICAL|(dir<0?Gravity.START:Gravity.END));
                lp.setMargins(dp(6),0,dp(6),0);stage.addView(arrow,lp);
            }
        }
        int height=owner.getResources().getConfiguration().screenHeightDp<440?104:144;
        body.addView(stage,new LinearLayout.LayoutParams(-1,dp(height)));
        return view;
    }

    private Spinner picker(String title,String[] options,int selected){
        Spinner spinner=new Spinner(owner);
        spinner.setContentDescription(title);
        spinner.setMinimumHeight(dp(48));
        ArrayAdapter<String> adapter=new ArrayAdapter<String>(owner,android.R.layout.simple_spinner_item,options){
            @Override public View getView(int pos,View previous,ViewGroup parent){
                TextView v=(TextView)super.getView(pos,previous,parent);
                v.setTextColor(INK);v.setTextSize(15);v.setTypeface(Typeface.DEFAULT_BOLD);
                return v;
            }
        };
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(adapter);spinner.setSelection(selected);
        return spinner;
    }
    private Spinner select(LinearLayout body,String title,String[] choices,int selected){
        LinearLayout r=row();r.setBackground(round(CARD,dp(12)));
        r.setPadding(dp(12),0,dp(3),0);
        r.addView(text(title,14,MINT,true),new LinearLayout.LayoutParams(0,-2,2));
        Spinner spinner=picker(title,choices,selected);
        r.addView(spinner,new LinearLayout.LayoutParams(0,-2,3));
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);
        lp.topMargin=dp(5);body.addView(r,lp);
        return spinner;
    }
    private void watch(Spinner spinner,Runnable refresh){
        spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){refresh.run();}
            @Override public void onNothingSelected(AdapterView<?> parent){}
        });
    }

    AlertDialog show(){
        LinearLayout body=body("Pet Center");
        if(current==null)browse(body);else care(body);
        center=dialog(body);center.show();
        return center;
    }

    private void browse(LinearLayout body){
        String[] names=new String[FamilyDog.BREEDS.length];
        for(int i=0;i<names.length;i++){
            FamilyDog dog=FamilyDog.adoptable(i);
            names[i]=dog.name+" · "+FamilyDog.BREEDS[i];
        }
        Spinner dogs=picker("Dogs available to adopt",names,0);
        DogPreview picture=portrait(body,FamilyDog.adoptable(0),dogs);
        LinearLayout choice=row();choice.setBackground(round(CARD,dp(12)));
        TextView number=text("",13,MINT,true);
        choice.setPadding(dp(8),0,dp(10),0);
        choice.addView(dogs,share());choice.addView(number);
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);
        lp.topMargin=dp(8);body.addView(choice,lp);
        TextView trait=caption(body,"",15,MINT,true);
        TextView bio=caption(body,"",14,INK,false);
        Runnable refresh=()->{
            int index=dogs.getSelectedItemPosition();
            if(index<0||index>=names.length)return;
            FamilyDog dog=FamilyDog.adoptable(index);
            picture.setDog(dog);
            number.setText((index+1)+" / "+names.length);
            trait.setText(FamilyDog.TRAITS[dog.trait]);
            bio.setText(FamilyDog.TEMPERAMENT[dog.trait]);
        };
        watch(dogs,refresh);refresh.run();
        caption(body,"One dog per family",13,MUTED,false);
        boolean enough=cash>=FamilyDog.FEE;
        button(body,enough?"Review adoption · $"+FamilyDog.FEE:"Adoption needs $"+FamilyDog.FEE,
            GOLD,enough,()->{
                int index=dogs.getSelectedItemPosition();
                if(index>=0&&index<names.length)confirm(FamilyDog.adoptable(index));
            });
        footer(body,"Close",()->center.dismiss(),"Create a dog · Free",TEAL,this::editor);
    }

    private void confirm(FamilyDog dog){
        LinearLayout body=body("Adopt "+dog.name+"?");
        portrait(body,dog,null);
        caption(body,dog.summary(),16,INK,true);
        caption(body,"Adoption costs $"+FamilyDog.FEE+". You can edit your dog for free.",14,MUTED,false);
        caption(body,"After adoption   $"+(cash-FamilyDog.FEE),17,MINT,true);
        AlertDialog review=dialog(body);
        footer(body,"Back",review::dismiss,"Adopt for $"+FamilyDog.FEE,GOLD,()->{
            review.dismiss();finish(Action.ADOPT,dog);
        });
        review.show();
    }

    private void meter(LinearLayout body,String name,int amount,int color){
        LinearLayout head=row();
        head.setPadding(0,dp(7),0,dp(4));
        head.addView(text(name,14,INK,true),share());
        head.addView(text(amount+" / 100",13,MUTED,false));
        body.addView(head);
        View gauge=new View(owner){
            private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
            @Override protected void onDraw(Canvas c){
                float w=getWidth(),h=getHeight(),r=h*.5f;
                p.setColor(0xff38576b);c.drawRoundRect(0,0,w,h,r,r,p);
                if(amount>0){
                    p.setColor(amount<=20?0xffff9577:color);
                    c.drawRoundRect(0,0,w*amount/100f,h,r,r,p);
                }
            }
        };
        gauge.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        body.addView(gauge,new LinearLayout.LayoutParams(-1,dp(9)));
    }
    private void care(LinearLayout body){
        portrait(body,current,null);
        caption(body,current.name,20,INK,true);
        caption(body,FamilyDog.BREEDS[current.breed]+" · "+FamilyDog.TRAITS[current.trait],14,MINT,true);
        meter(body,"Food",current.food,MINT);
        meter(body,"Happiness",current.happiness,GOLD);
        caption(body,FamilyDog.TEMPERAMENT[current.trait],14,MUTED,false);
        boolean hungry=current.food<10;
        String feed=current.food==100?"Already full":cash<FamilyDog.MEAL?"Feeding needs $"+FamilyDog.MEAL:"Feed · $"+FamilyDog.MEAL;
        button(body,feed,hungry?GOLD:TEAL,current.food<100&&cash>=FamilyDog.MEAL,()->finish(Action.FEED,null));
        button(body,hungry?"Feed before playing":"Play · "+FamilyDog.PLAY_MINUTES+" min",
            GOLD,!hungry,()->finish(Action.PLAY,null));
        if(owner.atFetchPark()){
            boolean ready=owner.canFetchDog(current);
            caption(body,"Three throws · 30 game minutes. Aim and time each throw.",13,MINT,false);
            button(body,ready?"Fetch challenge":"Fetch: eat and rest first",TEAL,ready,()->{
                if(center.isShowing()){center.dismiss();owner.startDogFetch(current);}
            });
        }else caption(body,"Visit a park together to play the fetch challenge.",13,MUTED,false);
        footer(body,"Close",()->center.dismiss(),"Edit dog · Free",TEAL,this::editor);
    }

    private void editor(){
        FamilyDog base=current!=null?current:FamilyDog.adoptable(0);
        LinearLayout body=body(current==null?"Create a dog":"Edit dog");
        DogPreview picture=portrait(body,base,null);
        EditText name=new EditText(owner);
        name.setSingleLine(true);name.setHint("Dog name");name.setContentDescription("Dog name");
        name.setImeOptions(EditorInfo.IME_ACTION_DONE);
        name.setFilters(new InputFilter[]{new InputFilter.LengthFilter(40)});
        name.setText(base.name);name.setSelectAllOnFocus(true);name.setTextColor(INK);name.setHintTextColor(MUTED);
        name.setTextSize(18);name.setGravity(Gravity.CENTER);name.setMinimumHeight(dp(48));
        name.setBackground(round(CARD,dp(12)));name.setPadding(dp(12),dp(6),dp(12),dp(6));
        LinearLayout.LayoutParams nameLp=new LinearLayout.LayoutParams(-1,-2);
        nameLp.topMargin=dp(8);body.addView(name,nameLp);
        Spinner breed=select(body,"Breed",FamilyDog.BREEDS,base.breed);
        Spinner coat=select(body,"Coat",FamilyDog.COATS,base.coat);
        Spinner collar=select(body,"Collar",FamilyDog.COLLARS,base.collar);
        Spinner trait=select(body,"Personality",FamilyDog.TRAITS,base.trait);
        TextView bio=caption(body,"",13,MUTED,false);
        Runnable refresh=()->{
            FamilyDog draft=base.customize(base.name,breed.getSelectedItemPosition(),coat.getSelectedItemPosition(),
                collar.getSelectedItemPosition(),trait.getSelectedItemPosition());
            if(draft!=null){picture.setDog(draft);bio.setText(FamilyDog.TEMPERAMENT[draft.trait]);}
        };
        watch(breed,refresh);watch(coat,refresh);watch(collar,refresh);watch(trait,refresh);refresh.run();
        AlertDialog editor=dialog(body);
        footer(body,"Cancel",editor::dismiss,current==null?"Keep dog · Free":"Save changes",GOLD,()->{
            FamilyDog dog=base.customize(name.getText().toString(),breed.getSelectedItemPosition(),
                coat.getSelectedItemPosition(),collar.getSelectedItemPosition(),trait.getSelectedItemPosition());
            if(dog==null){name.requestFocus();name.setError("Give your dog a name");return;}
            editor.dismiss();finish(current==null?Action.CREATE:Action.EDIT,dog);
        });
        editor.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN|
                WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        body.requestFocus();editor.show();
    }

    private void finish(Action action,FamilyDog draft){
        if(!center.isShowing())return;
        owner.changeDog(current,action,draft);
        center.dismiss();
    }
}
