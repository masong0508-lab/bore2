package com.bore2.game;

import android.app.AlertDialog;
import android.text.InputFilter;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;
import com.bore2.game.FamilyDog.Action;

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
    private LinearLayout body(){
        LinearLayout body=new LinearLayout(owner);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(18),dp(6),dp(18),dp(8));
        return body;
    }
    private ScrollView scroll(LinearLayout body){
        ScrollView scroll=new ScrollView(owner);scroll.addView(body);
        return scroll;
    }
    private TextView label(LinearLayout body,String text,int size){
        TextView line=new TextView(owner);
        line.setText(text);line.setTextSize(size);line.setGravity(Gravity.CENTER);
        line.setPadding(0,dp(4),0,dp(4));body.addView(line);
        return line;
    }
    private Button button(LinearLayout body,String text,Runnable run){
        Button button=new Button(owner);
        button.setAllCaps(false);button.setText(text);button.setOnClickListener(v->run.run());
        body.addView(button,new LinearLayout.LayoutParams(-1,-2));
        return button;
    }
    private DogPreview portrait(LinearLayout body,FamilyDog dog){
        DogPreview view=new DogPreview(owner);
        body.addView(view,new LinearLayout.LayoutParams(-1,dp(160)));
        view.setDog(dog);
        return view;
    }
    private Spinner select(LinearLayout body,String title,String[] choices,int selected){
        LinearLayout row=new LinearLayout(owner);row.setGravity(Gravity.CENTER_VERTICAL);
        body.addView(row,new LinearLayout.LayoutParams(-1,-2));
        if(!title.isEmpty()){
            TextView name=new TextView(owner);name.setText(title);name.setTextSize(14);
            row.addView(name,new LinearLayout.LayoutParams(0,-2,2));
        }
        Spinner spinner=new Spinner(owner);
        spinner.setContentDescription(title.isEmpty()?"Dogs available to adopt":title);
        ArrayAdapter<String> adapter=new ArrayAdapter<>(owner,android.R.layout.simple_spinner_item,choices);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(adapter);spinner.setSelection(selected);
        row.addView(spinner,new LinearLayout.LayoutParams(0,dp(48),3));
        return spinner;
    }
    private void watch(Spinner spinner,Runnable refresh){
        spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){refresh.run();}
            @Override public void onNothingSelected(AdapterView<?> parent){}
        });
    }

    AlertDialog show(){
        LinearLayout body=body();
        if(current==null)browse(body);else care(body);
        center=new AlertDialog.Builder(owner).setTitle("Pet Center").setView(scroll(body))
            .setNegativeButton("Close",null).show();
        return center;
    }

    private void browse(LinearLayout body){
        String[] names=new String[FamilyDog.BREEDS.length];
        for(int i=0;i<names.length;i++){
            FamilyDog dog=FamilyDog.adoptable(i);
            names[i]=dog.name+" · "+FamilyDog.BREEDS[i];
        }
        DogPreview picture=portrait(body,FamilyDog.adoptable(0));
        Spinner dogs=select(body,"",names,0);
        TextView bio=label(body,"",14);
        Runnable refresh=()->{
            int index=dogs.getSelectedItemPosition();
            if(index<0||index>=names.length)return;
            FamilyDog dog=FamilyDog.adoptable(index);
            picture.setDog(dog);
            bio.setText(FamilyDog.TRAITS[dog.trait]+" · "+FamilyDog.TEMPERAMENT[dog.trait]);
        };
        watch(dogs,refresh);refresh.run();
        label(body,"One dog per family  ·  Funds $"+cash,13);
        boolean enough=cash>=FamilyDog.FEE;
        button(body,enough?"Review adoption · $"+FamilyDog.FEE:"Adoption needs $"+FamilyDog.FEE,
            ()->{
                int index=dogs.getSelectedItemPosition();
                if(index>=0&&index<names.length)confirm(FamilyDog.adoptable(index));
            }).setEnabled(enough);
        button(body,"Create a dog · Free",this::editor);
    }

    private void confirm(FamilyDog dog){
        new AlertDialog.Builder(owner).setTitle("Adopt "+dog.name+"?")
            .setMessage(dog.summary()+"\n\nAdoption costs $"+FamilyDog.FEE+". You’ll have $"+
                (cash-FamilyDog.FEE)+" left. You can edit your dog for free.")
            .setPositiveButton("Adopt for $"+FamilyDog.FEE,(dialog,which)->finish(Action.ADOPT,dog))
            .setNegativeButton("Back",null).show();
    }

    private void care(LinearLayout body){
        portrait(body,current);
        label(body,current.summary(),18);
        label(body,current.needs(),14);
        label(body,"Funds $"+cash+"  ·  "+FamilyDog.TEMPERAMENT[current.trait],13);
        String feed=current.food==100?"Already full":cash<FamilyDog.MEAL?"Feeding needs $"+FamilyDog.MEAL:"Feed · $"+FamilyDog.MEAL;
        button(body,feed,()->finish(Action.FEED,null)).setEnabled(current.food<100&&cash>=FamilyDog.MEAL);
        button(body,current.food<10?"Feed before playing":"Play · "+FamilyDog.PLAY_MINUTES+" min",
            ()->finish(Action.PLAY,null)).setEnabled(current.food>=10);
        button(body,"Edit dog · Free",this::editor);
    }

    private void editor(){
        FamilyDog base=current!=null?current:FamilyDog.adoptable(0);
        LinearLayout body=body();
        DogPreview picture=portrait(body,base);
        EditText name=new EditText(owner);
        name.setSingleLine(true);name.setHint("Dog name");name.setContentDescription("Dog name");
        name.setFilters(new InputFilter[]{new InputFilter.LengthFilter(40)});
        name.setText(base.name);name.setSelectAllOnFocus(true);body.addView(name);
        Spinner breed=select(body,"Breed",FamilyDog.BREEDS,base.breed);
        Spinner coat=select(body,"Coat",FamilyDog.COATS,base.coat);
        Spinner collar=select(body,"Collar",FamilyDog.COLLARS,base.collar);
        Spinner trait=select(body,"Personality",FamilyDog.TRAITS,base.trait);
        TextView bio=label(body,"",13);
        Runnable refresh=()->{
            FamilyDog draft=base.customize(base.name,breed.getSelectedItemPosition(),coat.getSelectedItemPosition(),
                collar.getSelectedItemPosition(),trait.getSelectedItemPosition());
            if(draft!=null){picture.setDog(draft);bio.setText(FamilyDog.TEMPERAMENT[draft.trait]);}
        };
        watch(breed,refresh);watch(coat,refresh);watch(collar,refresh);watch(trait,refresh);refresh.run();
        AlertDialog editor=new AlertDialog.Builder(owner).setTitle(current==null?"Create a dog":"Edit dog")
            .setView(scroll(body)).setPositiveButton(current==null?"Keep dog · Free":"Save changes",null)
            .setNegativeButton("Cancel",null).create();
        editor.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN);
        editor.show();
        editor.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            FamilyDog dog=base.customize(name.getText().toString(),breed.getSelectedItemPosition(),
                coat.getSelectedItemPosition(),collar.getSelectedItemPosition(),trait.getSelectedItemPosition());
            if(dog==null){name.setError("Give your dog a name");return;}
            editor.dismiss();finish(current==null?Action.CREATE:Action.EDIT,dog);
        });
    }

    private void finish(Action action,FamilyDog draft){
        if(!center.isShowing())return;
        owner.changeDog(current,action,draft);
        center.dismiss();
    }
}
