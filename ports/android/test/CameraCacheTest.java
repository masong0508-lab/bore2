package com.bore2.game;
public final class CameraCacheTest {
    private static void check(boolean b,String m){if(!b)throw new AssertionError(m);}
    public static void main(String[] args){
        CameraCache c=new CameraCache();
        check(c.update(320,379,12,22,33,0,1,0),"first frame");
        int rebuilt=1;
        for(int i=0;i<600;i++)if(c.update(320,379,12,22,33,0,1,0))rebuilt++;
        check(rebuilt==1,"stationary resident animation must not recalculate camera");
        check(c.update(320,379,13,22,33,0,1,0),"orbit invalidates");
        check(c.update(320,379,13,22,33,0,1,1),"moving target invalidates");
        check(c.update(640,300,13,22,33,0,1,1),"rotation invalidates");
        c.invalidate();check(c.update(640,300,13,22,33,0,1,1),"context or mesh replacement");
        check(!c.update(640,300,13,22,33,0,1,1),"stable after replacement");
        check(c.update(640,300,13,22,33,0,1,-0f),"bit-distinct input invalidates");
        check(c.update(640,300,13,22,33,0,1,0f),"signed zero change");
        float[] identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        c.frustum(identity);
        check(c.avatarVisible(0,-1,0),"central actor");
        check(!c.avatarVisible(8,-1,0),"offscreen actor rejected");
        check(c.avatarVisible(2,-1,0),"boundary sphere retained");
        check(c.laneVisible(0,5,-1,-1),"lane enters frame at near end");
        check(!c.laneVisible(0,6,-1,-1),"entire lane outside");
        check(c.laneVisible(0,0,-100,10),"hill crosses view");
        check(c.laneVisible(0,50,Float.NaN,0),"unknown heights fail open");
        c.invalidate();check(c.avatarVisible(8,-1,0),"invalid camera fails open");
        c.frustum(new float[16]);check(c.avatarVisible(8,-1,0),"degenerate projection fails open");
        java.util.Random rng=new java.util.Random(4321);
        int retained=0,rejected=0;
        // Generate clip-space transforms and sample points inside the
        // actor's conservative sphere. Any in-volume point must survive.
        for(int i=0;i<60000;i++){
            float[] matrix=new float[16];
            for(int k=0;k<16;k++)matrix[k]=(rng.nextFloat()-.5f)*4;
            float x=(rng.nextFloat()-.5f)*40,y=(rng.nextFloat()-.5f)*20,z=(rng.nextFloat()-.5f)*40;
            c.frustum(matrix);
            boolean visible=c.avatarVisible(x,y,z);
            boolean lane=c.laneVisible(x,z,y-1,y+2);
            for(int step=0;step<=12;step++){
                float h=y-1+step*.25f,p=z-2+step*.25f;
                check(lane||!c.avatarVisible(x,h+.035f,p),"visible stride inside rejected lane");
            }
            if(!visible)rejected++;
            for(int j=0;j<8;j++){
                float dx=rng.nextFloat()*4-2,dy=rng.nextFloat()*4-2,dz=rng.nextFloat()*4-2;
                if(dx*dx+dy*dy+dz*dz>4)continue;
                float px=x+dx,py=y+1+dy,pz=z+dz;
                float X=matrix[0]*px+matrix[4]*py+matrix[8]*pz+matrix[12];
                float Y=matrix[1]*px+matrix[5]*py+matrix[9]*pz+matrix[13];
                float Z=matrix[2]*px+matrix[6]*py+matrix[10]*pz+matrix[14];
                float W=matrix[3]*px+matrix[7]*py+matrix[11]*pz+matrix[15];
                if(W>0&&Math.abs(X)<=W&&Math.abs(Y)<=W&&Math.abs(Z)<=W){
                    check(visible,"visible avatar sample was culled");retained++;
                }
            }
        }
        check(retained>1000&&rejected>1000,"meaningful visible and culled samples");
        System.out.println("CameraCache: 1 calculation for 601 stationary frames; "+retained+" visible sphere samples retained, "+rejected+" culled actor bounds PASS");
    }
}
