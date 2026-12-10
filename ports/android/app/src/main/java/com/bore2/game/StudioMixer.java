package com.bore2.game;

/**
 * Stereo score to 48 kHz PCM. All scratch space and filter design are per song.
 * Android 5.1 order is FL, FR, FC, LFE, BL, BR. Only the stereo headphones
 * preset synthesizes interaural cues. Device surround leaves that to Android.
 */
final class StudioMixer {
    static final int STEREO=0, HEADPHONES=1, DEVICE=2, CLASSIC=3;
    private static final int MASK=2047, LOOK=128;
    private static final float LIMIT=24500f;
    private final int channels;
    private final boolean headphones;
    private final Pair[] eq;
    private final float gain,width;
    private final float[] roomL,roomR,delay;
    private int pos,head,hold;
    private float bassSide,centerHigh,sub1,sub2,shadowL,shadowR,roomLowL,roomLowR;
    private float envelope=1f,goal=1f,level=-1f;

    StudioMixer(int id,int count,int mode,boolean surround){
        this(mode,surround,StudioProfiles.index(id,count));
    }

    private StudioMixer(int mode,boolean surround,int index){
        this(mode,surround,StudioProfiles.at(index,0),StudioProfiles.at(index,1),
            StudioProfiles.at(index,2),StudioProfiles.at(index,3),StudioProfiles.at(index,4),
            StudioProfiles.at(index,5));
    }

    // Also used for calibration and rendering full-band reference sources.
    StudioMixer(int mode,boolean surround,float trim,float low,float body,
                float presence,float air,float side){
        if(mode<STEREO||mode>DEVICE||(surround&&mode!=DEVICE))
            throw new IllegalArgumentException("Invalid output layout");
        channels=surround?6:2;
        headphones=mode==HEADPHONES;
        gain=db(trim);
        width=db(side)*(headphones?1.12f:1f);
        eq=new Pair[]{
            new Pair(Pair.CUT,24,0,.707),
            new Pair(Pair.LOW,105,low+(headphones?.45f:0f),1),
            new Pair(Pair.BELL,340,body-(headphones?.65f:0f),.82),
            new Pair(Pair.BELL,1850,presence+(headphones?.55f:0f),.81),
            new Pair(Pair.HIGH,5100,air+(headphones?.35f:0f),1)
        };
        delay=new float[LOOK*channels];
        roomL=surround||headphones?new float[MASK+1]:null;
        roomR=surround||headphones?new float[MASK+1]:null;
    }

    private static float db(float value){return (float)Math.pow(10.,value/20.);}

    void process(short[] raw,short[] out,int frames,int volume){
        if(frames<0||frames>raw.length/2||frames>out.length/channels)
            throw new IllegalArgumentException("Incomplete PCM buffer");
        float target=Math.max(0,Math.min(100,volume))*.01f;
        if(level<0||target==0)level=target;
        int dest=0;
        for(int i=0;i<2*frames;i+=2){
            float l=raw[i]*gain,r=raw[i+1]*gain;
            for(Pair f:eq){l=f.left(l);r=f.right(r);}
            float mid=.5f*(l+r),side=.5f*(l-r);
            // Narrow only the low end. Leave the full sum signal intact.
            bassSide+=.0156f*(side-bassSide);
            side=width*(side-bassSide)+.56f*bassSide;
            l=mid+side;r=mid-side;
            float center=0,sub=0,backL=0,backR=0;
            if(roomL!=null){
                // Short, spectrally damped, decorrelated first reflections.
                roomLowL+=.53f*(.33f*mid+side-roomLowL);
                roomLowR+=.53f*(.33f*mid-side-roomLowR);
                roomL[pos]=roomLowL;roomR[pos]=roomLowR;
                float diffuseL=roomL[(pos-541)&MASK]-.48f*roomR[(pos-1103)&MASK];
                float diffuseR=roomR[(pos-727)&MASK]-.48f*roomL[(pos-1291)&MASK];
                if(headphones){
                    // Head shadow and a short opposite-ear path. Preserve vocal focus.
                    shadowL+=.105f*(roomL[(pos-13)&MASK]-shadowL);
                    shadowR+=.105f*(roomR[(pos-13)&MASK]-shadowR);
                    l=.96f*l+.15f*shadowR+.125f*diffuseL;
                    r=.96f*r+.15f*shadowL+.125f*diffuseR;
                }else{
                    centerHigh+=.0194f*(mid-centerHigh);
                    center=.58f*(mid-centerHigh);
                    // Retain bass in the fronts for systems that discard LFE.
                    sub1+=.012f*(mid-sub1);
                    sub2+=.012f*(sub1-sub2);
                    sub=.18f*sub2;
                    l-=.36f*center;r-=.36f*center;
                    backL=.42f*diffuseL;backR=.42f*diffuseR;
                }
                pos=(pos+1)&MASK;
            }
            float peak=Math.max(Math.abs(l),Math.abs(r));
            if(channels==6){
                peak=Math.max(peak,Math.max(Math.abs(center),Math.abs(sub)));
                peak=Math.max(peak,Math.max(Math.abs(backL),Math.abs(backR)));
            }
            // Linked look-ahead keeps the image fixed. The 128-frame delay gives
            // the gain time to settle before the loudest transient reaches output.
            // Guard against up to LOOK frames of release before this frame plays.
            if(peak*(goal+.025f)>LIMIT){goal=Math.min(goal,LIMIT/peak);hold=LOOK+16;}
            if(hold>0)hold--;else goal+=.00019f*(1-goal);
            envelope+=.064f*(goal-envelope);
            level+=.004f*(target-level);
            float scale=level*envelope;
            int d=head;
            out[dest++]=pcm(delay[d]*scale);delay[d++]=l;
            out[dest++]=pcm(delay[d]*scale);delay[d++]=r;
            if(channels==6){
                out[dest++]=pcm(delay[d]*scale);delay[d++]=center;
                out[dest++]=pcm(delay[d]*scale);delay[d++]=sub;
                out[dest++]=pcm(delay[d]*scale);delay[d++]=backL;
                out[dest++]=pcm(delay[d]*scale);delay[d++]=backR;
            }
            head=d==delay.length?0:d;
        }
    }

    private static short pcm(float s){
        return (short)Math.max(-25000,Math.min(25000,s<0?s-.5f:s+.5f));
    }

    /** Cookbook biquads, transposed direct form II. */
    private static final class Pair {
        static final int CUT=0, BELL=1, LOW=2, HIGH=3;
        final float b0,b1,b2,a1,a2;
        float l1,l2,r1,r2;
        Pair(int type,double hz,double db,double q){
            double w=2*Math.PI*hz/48000,c=Math.cos(w),a=Math.pow(10,db/40);
            double alpha=Math.sin(w)/(2*q),z0,z1,z2,y0,y1,y2;
            if(type==CUT){
                z0=z2=(1+c)*.5;z1=-1-c;
                y0=1+alpha;y1=-2*c;y2=1-alpha;
            }else if(type==BELL){
                z0=1+alpha*a;z1=-2*c;z2=1-alpha*a;
                y0=1+alpha/a;y1=-2*c;y2=1-alpha/a;
            }else{
                double t=Math.sqrt(2*a)*Math.sin(w),p=a+1,m=a-1;
                if(type==LOW){
                    z0=a*(p-m*c+t);z1=2*a*(m-p*c);z2=a*(p-m*c-t);
                    y0=p+m*c+t;y1=-2*(m+p*c);y2=p+m*c-t;
                }else{
                    z0=a*(p+m*c+t);z1=-2*a*(m+p*c);z2=a*(p+m*c-t);
                    y0=p-m*c+t;y1=2*(m-p*c);y2=p-m*c-t;
                }
            }
            b0=(float)(z0/y0);b1=(float)(z1/y0);b2=(float)(z2/y0);
            a1=(float)(y1/y0);a2=(float)(y2/y0);
        }
        float left(float x){float y=b0*x+l1;l1=b1*x-a1*y+l2;l2=b2*x-a2*y;return y;}
        float right(float x){float y=b0*x+r1;r1=b1*x-a1*y+r2;r2=b2*x-a2*y;return y;}
    }
}
