package com.bore2.game;
import java.util.Random;
public final class RayIndexTest {
    private static void check(boolean ok,String message){if(!ok)throw new AssertionError(message);}
    private static int tri(float[] m,int i,float ax,float ay,float az,float bx,float by,float bz,float cx,float cy,float cz){
        float[] v={ax,ay,az,1,1,1,bx,by,bz,1,1,1,cx,cy,cz,1,1,1};
        System.arraycopy(v,0,m,i,18);return i+18;
    }
    private static float[] scene(){
        // 81 coherent lots, each with a 6x6 roof and terrain cells and walls.
        float[] m=new float[81*156*18];int i=0;
        for(int z=-4;z<=4;z++)for(int x=-4;x<=4;x++){
            int X=x*18,Z=z*18;
            for(int j=0;j<6;j++)for(int k=0;k<6;k++)for(int layer=0;layer<2;layer++){
                float a=X+k,b=Z+j,h=layer==0?0:7;
                i=tri(m,i,a,h,b,a+1,h,b,a+1,h,b+1);
                i=tri(m,i,a,h,b,a+1,h,b+1,a,h,b+1);
            }
            for(int k=0;k<6;k++){
                i=tri(m,i,X+k,0,Z,X+k+1,0,Z,X+k+1,7,Z);
                i=tri(m,i,X+k,0,Z,X+k+1,7,Z,X+k,7,Z);
            }
        }
        check(i==m.length,"scene size");return m;
    }
    private static void compare(float[] m,RayIndex r,float[] a,float[] b){
        float expected=RayIndex.hit(m,null,a,b),actual=RayIndex.hit(m,r,a,b);
        check(Float.floatToIntBits(expected)==Float.floatToIntBits(actual),"exact indexed ray hit: "+expected+" / "+actual);
    }
    public static void main(String[] args){
        float[] m=scene();RayIndex r=RayIndex.build(m);check(r!=null,"index");
        Random rng=new Random(8912);long candidates=0;int samples=2200;
        for(int i=0;i<samples;i++){
            float[] a={rng.nextFloat()*200-100,30+rng.nextFloat()*60,rng.nextFloat()*200-100};
            float[] b={rng.nextFloat()*200-100,-30,rng.nextFloat()*200-100};
            compare(m,r,a,b);candidates+=r.candidateTriangles(a,b);
        }
        for(int z=-4;z<=4;z++)for(int x=-4;x<=4;x++){
            float[] a={x*18,12,z*18},b={x*18,-1,z*18};compare(m,r,a,b);
            check(Math.abs(RayIndex.hit(m,r,a,b)-5f/13f)<.00001f,"roof occludes ground");
            compare(m,r,new float[]{x*18+2,4,z*18-2},new float[]{x*18+2,4,z*18+2});
        }
        compare(m,r,new float[]{0,7,0},new float[]{0,7,0});
        compare(m,r,new float[]{9999,2,9999},new float[]{0,2,0});
        check(RayIndex.build(new float[3])==null,"invalid triangle size");
        float[] bad=m.clone();bad[0]=Float.NaN;check(RayIndex.build(bad)==null,"nonfinite mesh uses fallback");
        long baseline=(long)samples*m.length/18;
        check(candidates<baseline/3,"dense lot ray work reduced by at least two thirds");
        System.out.println("RayIndex: exact hit equivalence, roof/wall/edge/fallback; candidate triangles "+candidates+" of "+baseline);
    }
}
