package com.bore2.game;

import android.app.Dialog;
import android.content.Context;
import android.content.res.ColorStateList;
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
import android.text.Editable;
import android.text.SpannableString;
import android.text.TextWatcher;
import android.text.style.ForegroundColorSpan;
import android.text.style.RelativeSizeSpan;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckedTextView;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.RadioButton;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;
import java.util.Locale;

import static com.bore2.game.LifeDeck.*;

/** The player stays open behind the two pickers and listens for route changes. */
final class MusicPanel {
    private final MainActivity owner;
    private final SoundtrackPlayer music;
    private final TextView title,artist,status,output,level;
    private final Button previous,play,next,toukebox,archive,browse;
    private final Sleeve art;
    private final SeekBar slider;
    private int shownTrack=-1;
    private String shownAction;

    static void show(MainActivity owner,SoundtrackPlayer music){
        if(!owner.isFinishing()&&!owner.isDestroyed())new MusicPanel(owner,music);
    }

    private MusicPanel(MainActivity owner,SoundtrackPlayer music){
        this.owner=owner;this.music=music;
        Dialog player=new Dialog(owner);
        LinearLayout body=page(player,"Music","Close");

        LinearLayout record=row();
        GradientDrawable sky=new GradientDrawable(GradientDrawable.Orientation.TL_BR,
            new int[]{0xff246565,0xff194454,0xff1c364e});
        sky.setCornerRadius(dp(16));record.setBackground(sky);
        record.setPadding(dp(10),dp(10),dp(10),dp(10));
        art=new Sleeve(owner);
        record.addView(art,new LinearLayout.LayoutParams(dp(72),dp(72)));
        LinearLayout info=new LinearLayout(owner);info.setOrientation(LinearLayout.VERTICAL);
        info.setPadding(dp(11),0,0,0);
        status=text("",12,MINT,true);info.addView(status);
        title=text("",17,INK,true);title.setPadding(0,dp(3),0,dp(2));info.addView(title);
        artist=text("",13,MUTED,false);info.addView(artist);
        record.addView(info,share(0));
        body.addView(record,block(8));

        LinearLayout controls=row();
        previous=button("Previous",CARD,()->music.skip(-1));
        play=button("Pause",GOLD,()->music.setEnabled(!music.enabled()));
        next=button("Next",CARD,()->music.skip(1));
        symbol(previous,Symbol.PREVIOUS);symbol(next,Symbol.NEXT);
        controls.addView(previous,share(0));controls.addView(play,share(6));controls.addView(next,share(6));
        body.addView(controls,block(8));

        LinearLayout volume=row();
        volume.addView(text("Volume",14,INK,true));
        slider=new SeekBar(owner);slider.setContentDescription("Music volume");
        slider.setMax(100);slider.setProgress(music.volume());
        slider.setMinimumHeight(dp(48));
        slider.setProgressTintList(ColorStateList.valueOf(MINT));
        slider.setThumbTintList(ColorStateList.valueOf(MINT));
        slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            @Override public void onProgressChanged(SeekBar bar,int value,boolean user){
                if(user)music.setVolume(value);
            }
            @Override public void onStartTrackingTouch(SeekBar bar){}
            @Override public void onStopTrackingTouch(SeekBar bar){}
        });
        volume.addView(slider,share(0));
        level=text("",14,MINT,true);level.setGravity(Gravity.END);level.setMinWidth(dp(43));
        volume.addView(level);
        body.addView(volume,block(3));

        LinearLayout sound=row();
        sound.addView(button("Sound mode",CARD,this::chooseMode));
        output=text("",13,MINT,true);
        output.setGravity(Gravity.END);sound.addView(output,share(10));
        body.addView(sound,block(2));

        View rule=new View(owner);rule.setBackgroundColor(CARD);
        LinearLayout.LayoutParams line=block(12);line.height=dp(1);body.addView(rule,line);
        LinearLayout sets=row();
        toukebox=button("Toukebox",CARD,()->music.setArchive(false));
        archive=button("Music archive",CARD,()->music.setArchive(true));
        sets.addView(toukebox,share(0));sets.addView(archive,share(6));
        body.addView(sets,block(12));
        browse=button("Choose track",TEAL,this::chooseTrack);
        body.addView(browse,block(6));

        player.setOnDismissListener(d->music.onChanged(null));
        music.onChanged(this::refresh);
        refresh();
        open(player,body,true);
    }

    private void refresh(){
        SequencedMusic.Catalog catalog=music.catalog();
        boolean ready=catalog!=null;
        int id=ready?music.track():-1;
        if(shownTrack!=id||title.length()==0){
            shownTrack=id;
            title.setText(ready?catalog.name(id):"BORE 2 soundtrack");
            artist.setText(ready?catalog.artist(id):"");
            art.setTrack(ready?id:0);
            previous.setEnabled(ready);next.setEnabled(ready);
            play.setEnabled(ready);browse.setEnabled(ready);
            tab(toukebox,ready,!music.archive());
            tab(archive,ready,music.archive());
        }
        String action=music.enabled()?"Pause":"Play";
        if(!action.equals(shownAction)){
            shownAction=action;
            play.setText(action);
            symbol(play,music.enabled()?Symbol.PAUSE:Symbol.PLAY);
        }
        String state=music.status();
        if(ready){
            int index=MusicLibrary.position(catalog.count(),music.archive(),id);
            state+="  ·  "+(index+1)+" / "+MusicLibrary.size(catalog.count(),music.archive());
        }
        update(status,state);
        update(output,music.outputLabel());
        update(level,music.volume()+"%");
        if(slider.getProgress()!=music.volume())slider.setProgress(music.volume());
    }

    private static void update(TextView field,String value){
        if(!value.contentEquals(field.getText()))field.setText(value);
    }

    private void tab(Button button,boolean ready,boolean selected){
        button.setEnabled(ready&&!selected);button.setSelected(selected);
        if(selected){
            button.setBackground(round(MINT,dp(12)));button.setTextColor(NIGHT);
        }else style(button,CARD);
    }

    private void chooseMode(){
        Dialog chooser=new Dialog(owner);
        LinearLayout choices=page(chooser,"Sound mode","Back");
        mode(chooser,choices,StudioMixer.STEREO,"Studio stereo",
            "Balanced stereo tuned for each track.");
        mode(chooser,choices,StudioMixer.HEADPHONES,"Headphones",
            "Adds room sound and crossfeed. Turn off phone effects first.");
        mode(chooser,choices,StudioMixer.DEVICE,"Device spatial",
            "Try this on Dolby phones. Android uses 5.1 when available, otherwise stereo.");
        mode(chooser,choices,StudioMixer.CLASSIC,"Classic",
            "Hear the original stereo mix.");
        open(chooser,choices,true);
    }

    private void mode(Dialog chooser,LinearLayout choices,int value,String name,String detail){
        boolean active=music.mode()==value;
        LinearLayout option=new LinearLayout(owner);option.setOrientation(LinearLayout.VERTICAL);
        option.setBackground(round(active?0xff175357:CARD,dp(14)));
        option.setPadding(dp(6),dp(4),dp(10),dp(10));
        RadioButton label=new RadioButton(owner);
        label.setText(name);label.setAllCaps(false);label.setChecked(active);
        label.setTextColor(active?MINT:INK);label.setTextSize(16);label.setTypeface(Typeface.DEFAULT_BOLD);
        label.setButtonTintList(ColorStateList.valueOf(active?MINT:MUTED));
        label.setMinHeight(dp(42));
        option.addView(label,block(0));
        TextView note=text(detail,13,active?INK:MUTED,false);
        note.setPadding(dp(36),0,0,0);option.addView(note,block(0));
        View.OnClickListener pick=v->{music.setMode(value);chooser.dismiss();refresh();};
        label.setOnClickListener(pick);
        option.setOnClickListener(pick);
        option.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        choices.addView(option,block(8));
    }

    private void chooseTrack(){
        SequencedMusic.Catalog catalog=music.catalog();
        if(catalog==null)return;
        boolean past=music.archive();
        int count=MusicLibrary.size(catalog.count(),past);
        Dialog chooser=new Dialog(owner);
        LinearLayout body=page(chooser,past?"Music archive":"Toukebox","Back");
        EditText search=new EditText(owner);
        search.setHint("Search tracks or artists");search.setHintTextColor(MUTED);
        search.setSingleLine();search.setTextColor(INK);search.setTextSize(15);
        search.setImeOptions(EditorInfo.IME_ACTION_DONE|EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        search.setMinimumHeight(dp(48));body.addView(search,block(2));
        ListView list=new ListView(owner);
        list.setChoiceMode(ListView.CHOICE_MODE_SINGLE);
        list.setDivider(new ColorDrawable(CARD));list.setDividerHeight(dp(1));
        body.addView(list,block(4));
        TextView empty=text("No tracks match your search.",15,MUTED,false);
        body.addView(empty,block(12));list.setEmptyView(empty);

        ArrayAdapter<Integer> tracks=new ArrayAdapter<Integer>(owner,android.R.layout.simple_list_item_single_choice){
            @Override public View getView(int position,View recycled,ViewGroup parent){
                CheckedTextView item=(CheckedTextView)super.getView(position,recycled,parent);
                int id=getItem(position);
                String name=catalog.name(id);
                SpannableString caption=new SpannableString(name+"\n"+catalog.artist(id));
                caption.setSpan(new RelativeSizeSpan(.86f),name.length(),caption.length(),0);
                caption.setSpan(new ForegroundColorSpan(MUTED),name.length(),caption.length(),0);
                // Some device themes give the platform radio row a fixed one-line height.
                if(item.getLayoutParams()!=null)item.getLayoutParams().height=ViewGroup.LayoutParams.WRAP_CONTENT;
                item.setSingleLine(false);item.setTextSize(15);item.setTextColor(id==music.track()?MINT:INK);
                item.setPadding(dp(6),dp(10),dp(4),dp(10));item.setMinHeight(dp(60));
                item.setText(caption);
                return item;
            }
        };
        list.setAdapter(tracks);
        list.setOnItemClickListener((parent,row,pos,id)->{music.select(tracks.getItem(pos));chooser.dismiss();});
        Runnable filter=()->{
            String query=search.getText().toString().trim().toLowerCase(Locale.ROOT);
            list.clearChoices();tracks.setNotifyOnChange(false);tracks.clear();
            for(int i=0;i<count;i++){
                int id=MusicLibrary.index(catalog.count(),past,i);
                String value=catalog.name(id)+" "+catalog.artist(id);
                if(value.toLowerCase(Locale.ROOT).contains(query))tracks.add(id);
            }
            tracks.notifyDataSetChanged();
            int selected=tracks.getPosition(music.track());
            if(selected>=0)list.setItemChecked(selected,true);
            list.setSelection(query.isEmpty()?Math.max(0,selected-1):0);
        };
        search.addTextChangedListener(new TextWatcher(){
            @Override public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            @Override public void onTextChanged(CharSequence s,int start,int before,int count){}
            @Override public void afterTextChanged(Editable text){filter.run();}
        });
        filter.run();
        chooser.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN
            |WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        open(chooser,body,false);
    }

    private LinearLayout page(Dialog dialog,String title,String action){
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);dialog.setTitle(title);
        LinearLayout body=new LinearLayout(owner);body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(12),dp(10),dp(12),dp(12));
        LinearLayout top=row();top.addView(text(title,22,INK,true),share(0));
        Button back=button(action,CARD,dialog::dismiss);back.setMinWidth(dp(76));top.addView(back);
        body.addView(top,block(0));return body;
    }

    private void open(Dialog dialog,LinearLayout body,boolean scrollable){
        FrameLayout margin=new FrameLayout(owner);
        margin.setPadding(dp(10),dp(10),dp(10),dp(10));
        FrameLayout card=new FrameLayout(owner){
            @Override protected void onMeasure(int w,int h){
                int width=Math.min(MeasureSpec.getSize(w),dp(412));
                super.onMeasure(MeasureSpec.makeMeasureSpec(width,MeasureSpec.EXACTLY),h);
            }
        };
        card.setBackground(round(NIGHT,dp(22)));card.setClipToOutline(true);
        margin.addView(card,new FrameLayout.LayoutParams(-1,-2,Gravity.CENTER));
        if(scrollable){
            ScrollView scroll=new ScrollView(owner);
            scroll.setOverScrollMode(View.OVER_SCROLL_IF_CONTENT_SCROLLS);
            scroll.addView(body,new ScrollView.LayoutParams(-1,-2));
            card.addView(scroll,new FrameLayout.LayoutParams(-1,-2));
        }else card.addView(body,new FrameLayout.LayoutParams(-1,-2));
        dialog.setContentView(margin);
        Window window=dialog.getWindow();
        window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));window.setDimAmount(.64f);
        dialog.show();window.setLayout(-1,-2);
    }

    private int dp(int n){return Math.round(n*owner.getResources().getDisplayMetrics().density);}
    private LinearLayout row(){
        LinearLayout r=new LinearLayout(owner);r.setGravity(Gravity.CENTER_VERTICAL);
        r.setBaselineAligned(false);return r;
    }
    private LinearLayout.LayoutParams share(int gap){
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,-2,1);
        p.setMarginStart(dp(gap));return p;
    }
    private LinearLayout.LayoutParams block(int gap){
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);p.topMargin=dp(gap);return p;
    }
    private TextView text(String value,int size,int color,boolean bold){
        TextView label=new TextView(owner);label.setText(value);label.setTextSize(size);label.setTextColor(color);
        if(bold)label.setTypeface(Typeface.DEFAULT_BOLD);
        return label;
    }
    private void style(Button button,int bg){
        skin(button,bg,bg==GOLD?NIGHT:INK);
        button.setTextSize(14);button.setLetterSpacing(0);button.setTypeface(Typeface.DEFAULT_BOLD);
        button.setMinHeight(dp(48));button.setPadding(dp(6),dp(6),dp(6),dp(6));
    }
    private Button button(String name,int bg,Runnable action){
        Button b=new Button(owner);style(b,bg);b.setText(name);
        b.setOnClickListener(v->action.run());return b;
    }
    private void symbol(Button b,int shape){
        Symbol s=new Symbol(shape,b==play?NIGHT:MINT);
        s.setBounds(0,0,dp(21),dp(21));b.setCompoundDrawables(null,s,null,null);
        b.setCompoundDrawablePadding(dp(2));
    }

    /** A vinyl sunrise over San Boreas. Each score has its own skyline and sleeve. */
    private static final class Sleeve extends View {
        private static final int[] SKY={0xffc45f59,0xff356a9b,0xff62538c,0xff167a82};
        private static final int[] HAZE={0xffffce83,0xffffaf8a,0xffeb9ca1,0xffaffece};
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        private int track;
        Sleeve(Context context){super(context);setClipToOutline(true);}
        void setTrack(int id){
            track=id;
            int hue=id%SKY.length;
            GradientDrawable backdrop=new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{SKY[hue],HAZE[hue]});
            backdrop.setCornerRadius(getResources().getDisplayMetrics().density*10);
            setBackground(backdrop);invalidate();
        }
        @Override protected void onDraw(Canvas c){
            c.save();c.scale(getWidth()/72f,getHeight()/72f);
            float cx=27+(track*11)%18;
            p.setColor(NIGHT);c.drawCircle(cx,31,24,p);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(.8f);p.setColor(0xff456078);
            for(int r=13;r<24;r+=3)c.drawCircle(cx,31,r,p);
            p.setStyle(Paint.Style.FILL);p.setColor(GOLD);c.drawCircle(cx,31,10,p);
            p.setColor(NIGHT);c.drawCircle(cx,31,2,p);
            for(int i=0;i<10;i++){
                float x=i*8-3,roof=30+(i*13+track*(i+3))%17;
                p.setColor(i%2==0?0xff19394e:0xff285568);c.drawRect(x,roof,x+9,51,p);
                p.setColor(GOLD);
                for(float y=roof+3;y<49;y+=5)c.drawRect(x+3,y,x+6,y+2,p);
            }
            p.setColor(TEAL);c.drawRect(0,50,72,72,p);
            p.setColor(MINT);c.drawRect(2,55,19,56,p);c.drawRect(49,64,72,65,p);
            p.setColor(GOLD);
            for(int i=0;i<4;i++)c.drawRect(cx-13+i*3,52+i*4,cx+13-i*3,54+i*4,p);
            c.restore();
        }
    }

    private static final class Symbol extends Drawable {
        static final int PREVIOUS=0,PLAY=1,PAUSE=2,NEXT=3;
        private final int shape;
        private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path triangle=new Path();
        Symbol(int shape,int color){
            this.shape=shape;paint.setColor(color);
            triangle.moveTo(5,3);triangle.lineTo(19,12);triangle.lineTo(5,21);triangle.close();
        }
        @Override public void draw(Canvas c){
            c.save();c.translate(getBounds().left,getBounds().top);
            float scale=getBounds().width()/24f;c.scale(scale,scale);
            if(shape==PAUSE){
                c.drawRoundRect(5,3,10,21,1,1,paint);c.drawRoundRect(14,3,19,21,1,1,paint);
            }else{
                if(shape==PREVIOUS)c.scale(-1,1,12,12);
                if(shape==PLAY)c.translate(2,0);
                else c.drawRoundRect(18,3,21,21,1,1,paint);
                c.drawPath(triangle,paint);
            }
            c.restore();
        }
        @Override public void setAlpha(int alpha){paint.setAlpha(alpha);}
        @Override public void setColorFilter(ColorFilter filter){paint.setColorFilter(filter);}
        @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
    }
}
