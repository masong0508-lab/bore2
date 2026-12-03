package com.bore2.game;

/** Bounded, conservative broad phase for exact picking of the native mesh. */
final class RayIndex {
    private static final int CHUNK = 96*18, MAX_CHUNKS = 16384;
    private static final float NO_HIT = 1.00001f;
    private static final double PAD = .125;
    private final float[] mesh, bounds;
    private RayIndex(float[] mesh,float[] bounds){this.mesh=mesh;this.bounds=bounds;}
    static RayIndex build(float[] mesh){
        if(mesh==null||mesh.length==0||mesh.length%18!=0)return null;
        int chunks=(mesh.length-1)/CHUNK+1;
        if(chunks>MAX_CHUNKS)return null;
        try{
            float[] bounds=new float[chunks*6];
            for(int c=0;c<chunks;c++){
                int k=c*6,start=c*CHUNK,end=Math.min(mesh.length,start+CHUNK);
                for(int a=0;a<3;a++){bounds[k+a]=Float.POSITIVE_INFINITY;bounds[k+3+a]=Float.NEGATIVE_INFINITY;}
                for(int i=start;i<end;i+=6)for(int a=0;a<3;a++){
                    float v=mesh[i+a];if(!Float.isFinite(v)||Math.abs(v)>4096)return null;
                    bounds[k+a]=Math.min(bounds[k+a],v);bounds[k+3+a]=Math.max(bounds[k+3+a],v);
                }
            }
            return new RayIndex(mesh,bounds);
        }catch(OutOfMemoryError ex){return null;}
    }
    private static boolean indexable(float[] a,float[] b){
        for(int k=0;k<3;k++)if(!Float.isFinite(a[k])||!Float.isFinite(b[k])||Math.abs(a[k])>4096||Math.abs(b[k])>4096)return false;
        return true;
    }
    private boolean intersects(int k,float[] a,float[] b){
        // Pad the bounds to account for single-precision edge intersections.
        // Never truncate traversal at the current best hit: preserve scan order.
        double lo=0,hi=NO_HIT;
        for(int axis=0;axis<3;axis++){
            double p=a[axis],d=b[axis]-a[axis];
            double min=bounds[k+axis]-PAD,max=bounds[k+3+axis]+PAD;
            if(d==0){if(p<min||p>max)return false;continue;}
            double t=(min-p)/d,u=(max-p)/d;
            lo=Math.max(lo,Math.min(t,u));hi=Math.min(hi,Math.max(t,u));
            if(lo>hi)return false;
        }
        return true;
    }
    static float hit(float[] mesh,RayIndex index,float[] a,float[] b){
        float dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2],best=NO_HIT;
        if(index==null||index.mesh!=mesh||!indexable(a,b))return scan(mesh,0,mesh.length,a,dx,dy,dz,best);
        for(int c=0;c<index.bounds.length/6;c++)if(index.intersects(c*6,a,b)){
            int start=c*CHUNK;
            best=scan(mesh,start,Math.min(mesh.length,start+CHUNK),a,dx,dy,dz,best);
        }
        return best;
    }
    int candidateTriangles(float[] a,float[] b){
        if(!indexable(a,b))return mesh.length/18;
        int n=0;for(int c=0;c<bounds.length/6;c++)if(intersects(c*6,a,b))n+=Math.min(CHUNK,mesh.length-c*CHUNK)/18;
        return n;
    }
    private static float scan(float[] mesh,int start,int end,float[] a,float dx,float dy,float dz,float best){
        for(int i=start;i<end;i+=18){
            float x=mesh[i],y=mesh[i+1],z=mesh[i+2];
            float ux=mesh[i+6]-x,uy=mesh[i+7]-y,uz=mesh[i+8]-z;
            float vx=mesh[i+12]-x,vy=mesh[i+13]-y,vz=mesh[i+14]-z;
            float px=dy*vz-dz*vy,py=dz*vx-dx*vz,pz=dx*vy-dy*vx;
            float det=ux*px+uy*py+uz*pz;
            if(Math.abs(det)<1e-7f)continue;
            float inv=1/det,tx=a[0]-x,ty=a[1]-y,tz=a[2]-z;
            float u=(tx*px+ty*py+tz*pz)*inv;if(u<0||u>1)continue;
            float qx=ty*uz-tz*uy,qy=tz*ux-tx*uz,qz=tx*uy-ty*ux;
            float v=(dx*qx+dy*qy+dz*qz)*inv;if(v<0||u+v>1)continue;
            float t=(vx*qx+vy*qy+vz*qz)*inv;if(t>=0&&t<best)best=t;
        }
        return best;
    }
}
