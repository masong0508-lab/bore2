package com.bore2.game;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.view.View;

/** San Boreas at sundown. Keep the sun, harbor and lettering in proportion
 * while extending the sky or waterfront to fill different screen shapes. */
final class HarborArt extends View {
    private static final int NAVY=0xff102338,IVORY=0xfffff5de,GOLD=0xffffca68;
    private static final int[] WALL={0xffffcd8b,0xfff58e74,0xffffe5b4,0xff7ecdb4};
    private static final int[] SKYLINE={5,7,11,8,4,6};
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path path=new Path();
    private final Path[] logo=letters();

    HarborArt(Context context){
        super(context);
        setContentDescription("BORE 2. San Boreas harbor at sunset.");
        paint.setStrokeJoin(Paint.Join.ROUND);
        paint.setStrokeCap(Paint.Cap.ROUND);
    }

    private void gradient(float top,float bottom,int... colors){
        paint.setShader(new LinearGradient(0,top,0,bottom,colors,null,Shader.TileMode.CLAMP));
    }
    private void box(Canvas c,int color,float x,float y,float w,float h){
        paint.setColor(color);c.drawRect(x,y,x+w,y+h,paint);
    }
    private void disc(Canvas c,int color,float x,float y,float radius){
        paint.setColor(color);c.drawCircle(x,y,radius,paint);
    }
    private void line(Canvas c,int color,float x,float y,float x2,float y2,float size){
        paint.setColor(color);paint.setStrokeWidth(size);c.drawLine(x,y,x2,y2,paint);
    }
    private void shape(Canvas c,int color,float... points){
        path.rewind();path.moveTo(points[0],points[1]);
        for(int i=2;i<points.length;i+=2)path.lineTo(points[i],points[i+1]);
        path.close();paint.setColor(color);c.drawPath(path,paint);
    }
    private void star(Canvas c,float x,float y,float r){
        shape(c,GOLD,x,y-r,x+r*.24f,y-r*.23f,x+r*.8f,y,x+r*.24f,y+r*.23f,
                x,y+r,x-r*.24f,y+r*.23f,x-r*.8f,y,x-r*.24f,y-r*.23f);
    }
    private void gull(Canvas c,float x,float y,float s){
        path.rewind();path.moveTo(x-s,y-2);
        path.quadTo(x-s*.5f,y-s*.17f,x,y+3);path.quadTo(x+s*.42f,y-s*.6f,x+s,y-s*.45f);
        paint.setColor(NAVY);paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(2);
        c.drawPath(path,paint);paint.setStyle(Paint.Style.FILL);
    }
    private void cloud(Canvas c,float x,float y,float s){
        c.save();c.translate(x,y);c.scale(s,s);
        shape(c,0x70ffe4b4,-62,1,-42,-2,-27,-3,-20,-10,-11,-12,-5,-11,3,-18,14,-20,
                23,-17,29,-10,39,-9,49,-4,72,0,50,3,-12,3);
        line(c,0xa0ffedbd,-36,7,11,7,1.5f);c.restore();
    }

    private void tower(Canvas c,float x,float y,float width,int rows,int tint){
        float h=rows*8+9;
        box(c,tint,x,y-h,width,h);
        box(c,0x33233254,x+width*.72f,y-h,width*.28f,h);
        box(c,tint,x+2,y-h-4,width*.54f,4);
        box(c,0x99ffca68,x,y-h,2,h);
        for(int j=0;j<rows;j++)for(int i=0;i<3;i++){
            int color=((j*5+i*7+(int)x)&3)==0?0xffffd993:0x63345a73;
            box(c,color,x+3+width*i*.29f,y-h+5+j*8,width*.16f,4);
        }
    }

    private void pine(Canvas c,float x,float y,float h,int color){
        box(c,color,x-h*.033f,y-h*.5f,h*.066f,h*.5f);
        for(int i=0;i<3;i++){
            float top=y-h+i*h*.22f,half=h*(.14f+.032f*i);
            shape(c,color,x,top,x-half,top+h*.43f,x+half,top+h*.43f);
        }
    }

    private void cottage(Canvas c,float x,float y,float size,int index){
        c.save();c.translate(x,y);c.scale(size,size);
        int wall=WALL[index%4],roof=(index&1)==0?0xffae4b45:0xff274562;
        box(c,wall,-22,-36,32,36);
        shape(c,wall,-22,-36,-6,-54,10,-36);
        box(c,0xff985659,10,-36,22,36);
        box(c,0xff81454b,17,-56,5,17);
        shape(c,roof,-6,-56,16,-56,36,-35,10,-35);
        line(c,0xffed8c63,-6,-56,16,-56,2);
        line(c,NAVY,-25,-34,-6,-55,4);line(c,NAVY,-6,-55,12,-34,4);
        disc(c,NAVY,-6,-40,4);disc(c,GOLD,-6,-40,2.5f);
        box(c,0xff27445b,-11,-18,10,18);disc(c,GOLD,-4,-9,1);
        for(int i=0;i<4;i++){
            float wx=i<2?-19+i*20:13+(i-2)*9,wy=i<2?-30:-24;
            box(c,NAVY,wx-1,wy-1,8,11);
            box(c,0xffffe797,wx,wy,6,9);box(c,0xffbc7851,wx,wy+4,6,1);
        }
        c.restore();
    }

    private void beacon(Canvas c,float x,float y){
        c.save();c.translate(x,y);
        shape(c,0x4afff1a9,0,-90,-161,-107,-161,-70);
        shape(c,IVORY,-12,0,-7,-78,7,-78,13,0);
        shape(c,0xfff36450,-10,-37,-9,-55,9,-55,10,-37);
        shape(c,0xfff36450,-8,-69,-7,-78,7,-78,8,-69);
        shape(c,0x44233156,2,0,2,-78,7,-78,13,0);
        box(c,NAVY,-4,-16,8,16);
        box(c,NAVY,-3,-34,5,8);box(c,NAVY,-3,-66,5,7);
        box(c,NAVY,-13,-82,26,5);box(c,NAVY,-8,-98,16,17);
        box(c,0xfffff396,-6,-96,12,12);
        line(c,NAVY,-12,-101,0,-111,4);line(c,NAVY,0,-111,12,-101,4);
        shape(c,0xffdd604f,-11,-100,0,-110,11,-100);
        box(c,NAVY,-12,-101,24,3);line(c,NAVY,0,-111,0,-117,2);
        disc(c,GOLD,0,-117,2.4f);disc(c,0x55ffdc72,0,-90,15);disc(c,IVORY,0,-90,4);
        c.restore();
    }

    private void boat(Canvas c,float x,float y,float s){
        c.save();c.translate(x,y);c.scale(s,s);
        shape(c,NAVY,-22,-5,24,-5,16,3,-15,3);
        box(c,0xfff48d53,-18,-4,36,2);
        line(c,NAVY,-2,-6,-2,-48,1.6f);
        shape(c,IVORY,0,-44,0,-9,20,-9);
        shape(c,0xfff9b76d,-5,-36,-5,-9,-19,-9);
        shape(c,0xffea5247,-2,-49,-2,-42,-13,-47);
        line(c,0x8afff0cf,-30,5,16,5,1.8f);
        c.restore();
    }

    @Override protected void onDraw(Canvas c){
        if(getWidth()==0||getHeight()==0)return;
        float s=Math.min(getWidth()/480f,getHeight()/376f);
        float half=getWidth()/(2*s),height=getHeight()/s,sky=height*.72f,sea=height-sky;
        c.save();c.scale(s,s);c.translate(half,sky);
        gradient(-sky,0,0xff102338,0xff235579,0xff77b5bd,0xfff3a780,0xffffdf94);
        box(c,IVORY,-half,-sky,2*half,sky+1);paint.setShader(null);
        float sun=-sky*.26f;
        disc(c,0x2affe78e,36,sun,79);disc(c,0x5fffe790,36,sun,57);disc(c,0xfffff0a0,36,sun,42);
        cloud(c,-half*.82f,-sky*.46f,.93f);cloud(c,half*.83f,-sky*.53f,.74f);
        cloud(c,88,sun-34,.53f);cloud(c,-5,sun+5,.6f);
        gull(c,-43,sun-35,11);gull(c,-18,sun-43,7);gull(c,-69,sun-24,6);
        shape(c,0xff827d99,-half,-78,-193,-46,-155,-60,-101,-30,-79,-43,-35,-16,25,-24,
              65,-14,105,-39,126,-33,185,-72,half,-86,half,10,-half,10);
        shape(c,0xff44778a,-half,-67,-176,-22,-116,-40,-43,-5,21,-13,65,-6,171,-43,
              216,-28,half,-52,half,12,-half,12);
        // Two staggered skylines with a stepped clock tower.
        for(int i=0;i<10;i++)tower(c,-195+i*19,0,20,2+(i*13)%6,0xff62718d);
        for(int i=0;i<SKYLINE.length;i++)tower(c,-162+i*23,0,24,SKYLINE[i],0xff345475);
        line(c,0xff294763,-105,-102,-105,-124,2);
        disc(c,0xffffb273,-105,-124,2);disc(c,NAVY,-105,-91,8);disc(c,IVORY,-105,-91,6);
        line(c,NAVY,-105,-91,-105,-95,1.4f);line(c,NAVY,-105,-91,-102,-89,1.4f);
        gradient(0,sea,0xff57c6bc,0xff138782,0xff1e5f73,NAVY);
        box(c,IVORY,-half,0,half*2,sea+1);paint.setShader(null);
        for(int i=0;i<65;i++){
            float y=3+(i*37%89)*sea/100f,x=-half+((i*73)%131)*half/65f;
            line(c,i%4==0?0x70aff4db:0x46265069,x,y,x+8+(i*17%22),y,1+i%3);
        }
        for(int i=0;i<22;i++){
            float y=2+i*sea*.038f,x=36+(i*23%29-14)*(1+i*.065f),w=28+i*3%17;
            line(c,i%3==0?0xfffce29a:0x88ffc069,x-w,y,x+w,y,2+i%3);
        }
        // Breakwater and lighthouse.
        shape(c,0xff17425a,65,13,112,-11,142,-14,178,-34,half,-31,half,35,105,24);
        for(int i=0;i<7;i++)pine(c,188+i*11,-20,32+i*17%38,0xff164559);
        beacon(c,161,-17);cottage(c,126,-10,.59f,2);
        shape(c,0xff25695f,65,12,112,-12,165,-20,half,-31,half,-14,115,0);
        line(c,0xfff2d598,87,18,108,18,2);
        // Rows of houses, a timber pier and golden reflections.
        for(int i=0;i<6;i++)pine(c,-221+31*i,12,36+i*19%49,0xff174857);
        for(int i=0;i<5;i++)cottage(c,-224+44*i,6,.91f-i*.056f,i);
        shape(c,0xff1f5860,-half,-25,-167,-3,-49,3,-35,12,-81,23,-half,35);
        for(int i=0;i<3;i++)cottage(c,-222+57*i,21,1.15f-i*.075f,i+1);
        for(int i=0;i<7;i++){
            box(c,NAVY,-182+i*24,17,4,17);
            line(c,0x78ffcf79,-185+i*24,37,-174+i*24,37,2);
        }
        box(c,NAVY,-half,22,half-30,6);box(c,0xffe9aa68,-half,21,half-30,2);
        boat(c,53,sea*.50f,1.09f);boat(c,-30,sea*.42f,.54f);
        shape(c,NAVY,-half,sea*.35f,-146,sea*.68f,-95,sea*.89f,6,sea,half,sea*.58f,half,sea+2,-half,sea+2);
        for(int i=0;i<10;i++){
            int side=i%2==0?-1:1;
            float x=side*(half-i*12),y=sea*(.74f+i*.03f);
            pine(c,x,y,91-i*7,side<0?NAVY:0xff13354a);
        }
        gradient(sea*.62f,sea,0x00102338,NAVY);
        box(c,IVORY,-half,sea*.62f,2*half,sea*.38f+2);paint.setShader(null);
        title(c,-sky*.748f);
        c.restore();
    }

    private void title(Canvas c,float y){
        c.save();c.translate(0,y);c.rotate(-3);
        c.translate(-174,-39);
        for(int pass=0;pass<3;pass++){
            paint.setStyle(pass==2?Paint.Style.FILL:Paint.Style.STROKE);
            paint.setStrokeWidth(pass==0?12:8);
            c.save();if(pass==0)c.translate(0,6);
            for(int i=0;i<logo.length;i++){
                paint.setColor(pass==0?0xff0b776b:pass==1?NAVY:i==4?GOLD:IVORY);
                c.drawPath(logo[i],paint);
            }
            c.restore();
        }
        star(c,101,39,13);star(c,356,-2,9);star(c,-9,18,6);
        paint.setTextAlign(Paint.Align.CENTER);paint.setTypeface(Typeface.DEFAULT_BOLD);
        paint.setTextSize(14);paint.setColor(NAVY);
        c.drawText("S A N   B O R E A S",174,111,paint);
        line(c,NAVY,77,106,102,106,2);line(c,NAVY,246,106,271,106,2);
        c.restore();
    }

    private static Path[] letters(){
        Path[] glyphs=new Path[5];
        for(int i=0;i<glyphs.length;i++){
            glyphs[i]=new Path();
            glyphs[i].setFillType(Path.FillType.EVEN_ODD);
        }
        Path b=glyphs[0];b.moveTo(0,0);b.lineTo(34,0);b.quadTo(61,0,61,20);
        b.quadTo(61,31,51,37);b.quadTo(64,41,64,56);b.quadTo(64,78,35,78);b.lineTo(0,78);b.close();
        b.addRoundRect(21,16,40,30,5,5,Path.Direction.CW);
        b.addRoundRect(21,46,42,61,5,5,Path.Direction.CW);
        Path o=glyphs[1];o.addRoundRect(69,-2,133,80,31,31,Path.Direction.CW);
        o.addRoundRect(89,17,113,61,12,12,Path.Direction.CW);
        Path r=glyphs[2];r.moveTo(140,0);r.lineTo(174,0);r.quadTo(203,0,203,26);
        r.quadTo(203,42,190,49);r.lineTo(208,78);r.lineTo(183,78);r.lineTo(169,53);
        r.lineTo(161,53);r.lineTo(161,78);r.lineTo(140,78);r.close();
        r.addRoundRect(161,18,181,35,6,6,Path.Direction.CW);
        Path e=glyphs[3];e.moveTo(213,0);e.lineTo(266,0);e.lineTo(266,18);e.lineTo(234,18);
        e.lineTo(234,30);e.lineTo(261,30);e.lineTo(261,47);e.lineTo(234,47);e.lineTo(234,60);
        e.lineTo(267,60);e.lineTo(267,78);e.lineTo(213,78);e.close();
        Path two=glyphs[4];two.moveTo(274,15);two.quadTo(285,-10,312,-10);
        two.quadTo(345,-10,345,17);two.quadTo(345,35,324,46);two.lineTo(304,57);
        two.lineTo(346,57);two.lineTo(346,78);two.lineTo(274,78);two.lineTo(274,60);
        two.quadTo(274,48,296,36);two.quadTo(321,24,321,18);two.quadTo(321,10,312,10);
        two.quadTo(301,10,295,24);two.close();
        return glyphs;
    }
}
