package com.bore2.game;

import java.util.Arrays;
import java.util.Random;

public final class StudioMixerTest {
    private static int checks;
    private static void check(boolean ok,String message){
        checks++;
        if(!ok)throw new AssertionError(message);
    }
    private static short[] render(int id,int count,int mode,boolean surround,short[] input,int block,int volume){
        int ch=surround?6:2;
        StudioMixer mixer=new StudioMixer(id,count,mode,surround);
        short[] src=new short[2*block],dst=new short[ch*block],out=new short[ch*input.length/2];
        for(int start=0;start<input.length/2;start+=block){
            int n=Math.min(block,input.length/2-start);
            System.arraycopy(input,2*start,src,0,n*2);
            mixer.process(src,dst,n,volume);
            System.arraycopy(dst,0,out,ch*start,n*ch);
        }
        return out;
    }
    private static long power(short[] samples,int channels,int channel){
        long sum=0;
        for(int i=channel;i<samples.length;i+=channels)sum+=(long)samples[i]*samples[i];
        return sum;
    }
    private static short[] tone(int hz,boolean antiPhase){
        short[] x=new short[2*48000];
        for(int i=0;i<48000;i++){
            x[i*2]=(short)(1200*Math.sin(2*Math.PI*hz*i/48000));
            x[i*2+1]=(short)(antiPhase?-x[i*2]:x[i*2]);
        }
        return x;
    }
    public static void main(String[] args){
        short[] stress=new short[8192];
        Random rng=new Random(433);
        for(int i=0;i<stress.length;i++)stress[i]=(short)rng.nextInt();
        for(int i=0;i<128;i++){
            check(StudioProfiles.index(i,128)==i,"profile order");
            if(i<126)check(StudioProfiles.index(i,127)==i,"normal profile order");
            for(int mode=0;mode<3;mode++){
                boolean surround=mode==2;
                short[] a=render(i,128,mode,surround,stress,1024,100);
                short[] b=render(i,128,mode,surround,stress,113,100);
                check(Arrays.equals(a,b),"block continuity");
                int peak=0;
                for(short s:a)peak=Math.max(peak,Math.abs((int)s));
                check(peak>1000&&peak<=24600,"linked peak protection "+i+" "+peak);
            }
        }
        short[] source=tone(1000,false);
        short[] studio=render(127,128,0,false,source,512,100);
        check(Arrays.equals(studio,render(126,127,0,false,source,1024,100)),"V9 identity");
        check(!Arrays.equals(studio,render(126,128,0,false,source,1024,100)),"Duck distinct");
        check(Arrays.equals(studio,render(127,128,2,false,source,512,100)),"stereo fallback");
        short[] hp=render(127,128,1,false,source,512,100);
        check(!Arrays.equals(studio,hp),"headphone path");
        check(power(hp,2,0)>0&&power(hp,2,1)>0,"both ears");
        short[] silent=render(127,128,1,false,source,512,0);
        check(Arrays.equals(silent,new short[silent.length]),"mute");
        short[] side=render(32,128,2,true,tone(440,true),1024,100);
        check(power(side,6,2)==0&&power(side,6,3)==0,"side leaking to center or sub");
        short[] high=render(32,128,2,true,tone(2200,false),1024,100);
        short[] low=render(32,128,2,true,tone(60,false),1024,100);
        check(power(low,6,3)>1000*power(high,6,3),"sub crossover");
        check(power(high,6,2)>power(low,6,2),"center bass rejection");
        for(int c=0;c<6;c++)check(power(low,6,c)>0,"missing output "+c);
        check(power(high,6,0)==power(high,6,1),"unbalanced mono source");
        for(int i=0;i<128*6;i++)check(high[i]==0,"lookahead");
        for(int i=0;i<540;i++)check(high[6*i+4]==0&&high[6*i+5]==0,"early rear signal");
        check(!Arrays.equals(render(2,128,0,false,stress,91,100),
                render(2,128,1,false,stress,91,100)),"wide recording");
        StudioMixer live=new StudioMixer(5,128,2,true);
        short[] out=new short[6*4096];
        live.process(stress,out,4096,100);
        live.process(stress,out,4096,0);
        check(Arrays.equals(out,new short[out.length]),"instant mute");
        try{new StudioMixer(127,127,0,false);throw new AssertionError("bad bank");}
        catch(IllegalArgumentException expected){checks++;}
        System.out.println("Studio mixer PASS "+checks+" checks");
    }
}
