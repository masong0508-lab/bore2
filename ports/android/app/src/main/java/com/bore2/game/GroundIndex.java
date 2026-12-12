package com.bore2.game;

/** Exact x/z triangle bins for terrain-height probes; bounded auxiliary RAM. */
final class GroundIndex {
    private static final int FINE_SIDE=27,COARSE_SIDE=9,MAX_REFS=1_000_000;
    private final float[] mesh;
    private final int[][] bins;
    private final int side;
    final float minY,maxY;
    private GroundIndex(float[] mesh,int[][] bins,int side,float low,float high){
        this.mesh=mesh;this.bins=bins;this.side=side;
        // sample() accepts a small tolerance at triangle edges. Include
        // that extrapolation and rounding in the movement bounds.
        float pad=.01f+.001f*(high-low);
        minY=low-pad;maxY=high+pad;
    }
    private static int bin(float x,int side){return (int)Math.floor((x+81f)/(162f/side));}
    private static int clamp(int x,int side){return Math.max(0,Math.min(side-1,x));}
    static GroundIndex build(float[] mesh){
        GroundIndex fine=build(mesh,FINE_SIDE);
        return fine!=null?fine:build(mesh,COARSE_SIDE);
    }
    static GroundIndex build(float[] mesh,int side){
        if(mesh==null||mesh.length%18!=0||(side!=FINE_SIDE&&side!=COARSE_SIDE))return null;
        try{
            int[] counts=new int[side*side],pos=new int[side*side];int[][] bins=new int[side*side][];
            long total=0;
            float low=Float.POSITIVE_INFINITY,high=Float.NEGATIVE_INFINITY;
            for(int pass=0;pass<2;pass++){
                for(int i=0;i<mesh.length;i+=18){
                    float ax=mesh[i],az=mesh[i+2],bx=mesh[i+6],bz=mesh[i+8],cx=mesh[i+12],cz=mesh[i+14];
                    float minX=Math.min(ax,Math.min(bx,cx)),maxX=Math.max(ax,Math.max(bx,cx)),minZ=Math.min(az,Math.min(bz,cz)),maxZ=Math.max(az,Math.max(bz,cz));
                    if(!Float.isFinite(minX)||!Float.isFinite(maxX)||!Float.isFinite(minZ)||!Float.isFinite(maxZ)||maxX< -81||minX>81||maxZ< -81||minZ>81)continue;
                    float det=(bx-ax)*(cz-az)-(bz-az)*(cx-ax);if(Math.abs(det)<1e-6f)continue;
                    if(pass==0){
                        low=Math.min(low,Math.min(mesh[i+1],Math.min(mesh[i+7],mesh[i+13])));
                        high=Math.max(high,Math.max(mesh[i+1],Math.max(mesh[i+7],mesh[i+13])));
                    }
                    int x0=clamp(bin(minX,side),side),x1=clamp(bin(maxX,side),side);
                    int z0=clamp(bin(minZ,side),side),z1=clamp(bin(maxZ,side),side);
                    for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
                        int k=z*side+x;if(pass==0){counts[k]++;if(++total>MAX_REFS)return null;}else bins[k][pos[k]++]=i;
                    }
                }
                if(pass==0)for(int k=0;k<bins.length;k++)bins[k]=new int[counts[k]];
            }
            return new GroundIndex(mesh,bins,side,low,high);
        }catch(OutOfMemoryError e){return null;}
    }
    private static float sample(float[] mesh,int i,float x,float z){
        float ax=mesh[i],az=mesh[i+2],bx=mesh[i+6],bz=mesh[i+8],cx=mesh[i+12],cz=mesh[i+14];
        if(x<Math.min(ax,Math.min(bx,cx))||x>Math.max(ax,Math.max(bx,cx))||z<Math.min(az,Math.min(bz,cz))||z>Math.max(az,Math.max(bz,cz)))return Float.POSITIVE_INFINITY;
        float ux=bx-ax,uz=bz-az,vx=cx-ax,vz=cz-az,det=ux*vz-uz*vx;
        if(Math.abs(det)<1e-6f)return Float.POSITIVE_INFINITY;
        float u=((x-ax)*vz-(z-az)*vx)/det,v=(ux*(z-az)-uz*(x-ax))/det;
        if(u<-.0001f||v<-.0001f||u+v>1.0001f)return Float.POSITIVE_INFINITY;
        float h=mesh[i+1]+u*(mesh[i+7]-mesh[i+1])+v*(mesh[i+13]-mesh[i+1]);return Float.isFinite(h)?h:Float.POSITIVE_INFINITY;
    }
    static float scan(float[] mesh,float x,float z){float low=Float.POSITIVE_INFINITY;for(int i=0;i+17<mesh.length;i+=18)low=Math.min(low,sample(mesh,i,x,z));return low;}
    private int[] bucket(float x,float z){return bins[clamp(bin(z,side),side)*side+clamp(bin(x,side),side)];}
    float height(float x,float z){
        if(!Float.isFinite(x)||!Float.isFinite(z))return Float.POSITIVE_INFINITY;
        if(x< -81||x>81||z< -81||z>81)return scan(mesh,x,z);
        float low=Float.POSITIVE_INFINITY;for(int i:bucket(x,z))low=Math.min(low,sample(mesh,i,x,z));return low;
    }
    int candidateTriangles(float x,float z){return x< -81||x>81||z< -81||z>81?mesh.length/18:bucket(x,z).length;}
    int maxBucket(){int max=0;for(int[] b:bins)max=Math.max(max,b.length);return max;}
}
