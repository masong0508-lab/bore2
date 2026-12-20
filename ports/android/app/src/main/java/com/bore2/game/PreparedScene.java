package com.bore2.game;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.function.BooleanSupplier;

/** CPU-only scene preparation. The mesh and its indexes share one identity. */
final class PreparedScene {
    final float[] mesh;
    final ByteBuffer gpu;
    final ByteBuffer sun;
    final GroundIndex ground;
    final RayIndex ray;
    private PreparedScene(float[] mesh,ByteBuffer gpu,GroundIndex ground,RayIndex ray,ByteBuffer sun){
        this.sun=sun;
        this.mesh=mesh;this.gpu=gpu;this.ground=ground;this.ray=ray;
    }
    static PreparedScene build(float[] mesh,BooleanSupplier current){
        return build(mesh,null,current);
    }
    static PreparedScene build(float[] mesh,byte[] materials,BooleanSupplier current){
        if(materials!=null&&(mesh==null||materials.length!=mesh.length/18))return null;
        if(mesh==null||mesh.length==0||mesh.length%18!=0||!current.getAsBoolean())return null;
        GroundIndex ground=GroundIndex.build(mesh);
        if(!current.getAsBoolean())return null;
        RayIndex ray=RayIndex.build(mesh);
        if(!current.getAsBoolean())return null;
        // A bounded index allocation can fail independently. Keep the original
        // mesh and use the exact scan for whichever index is unavailable.
        // Keep one context-independent upload image. CPU ground and picking
        // retain their original precision. The GPU needs only RGB8 and one tag.
        ByteBuffer gpu=ByteBuffer.allocateDirect(mesh.length/6*16).order(ByteOrder.nativeOrder());
        for(int i=0;i<mesh.length;i+=6){
            gpu.putFloat(mesh[i]).putFloat(mesh[i+1]).putFloat(mesh[i+2]);
            for(int k=3;k<6;k++)gpu.put((byte)Math.round(mesh[i+k]*255));
            gpu.put(materials==null?(byte)0:materials[i/18]);
        }
        gpu.flip();
        if(!current.getAsBoolean())return null;
        ByteBuffer sun=null;
        if(materials!=null){
            try{sun=bakeSun(mesh,materials,current);}
            catch(OutOfMemoryError ignored){/* Lighting is optional on low-memory devices. */}
        }
        return current.getAsBoolean()?new PreparedScene(mesh,gpu,ground,ray,sun):null;
    }

    // Sun space is a shear along scene_mesh.c's light direction. Each block
    // spans exactly 45 samples, so a change of origin preserves the texel grid.
    // Build on the scene worker once per streamed mesh, never on camera turns.
    static final int SUN_SIZE=512;
    private static float sunX(float[] m,int i){return SUN_SIZE*.5f+2.5f*(m[i]+.506f*m[i+1]);}
    private static float sunZ(float[] m,int i){return SUN_SIZE*.5f+2.5f*(m[i+2]+.434f*m[i+1]);}
    private static ByteBuffer bakeSun(float[] m,byte[] tags,BooleanSupplier current){
        byte[] depth=new byte[SUN_SIZE*SUN_SIZE];
        for(int t=0;t<tags.length;t++){
            if((t&1023)==0&&!current.getAsBoolean())return null;
            // Only roofs, walls and tree crowns cast. Do not turn the terrain
            // into its own occluder or cast rectangle shadows from road paint.
            int tag=tags[t]&255;
            if((tag<1||tag>8)&&tag!=13)continue;
            int a=18*t,b=a+6,c=a+12;
            float x=sunX(m,a),z=sunZ(m,a),xb=sunX(m,b),zb=sunZ(m,b),xc=sunX(m,c),zc=sunZ(m,c);
            int left=Math.max(0,(int)Math.floor(Math.min(x,Math.min(xb,xc))));
            int right=Math.min(SUN_SIZE-1,(int)Math.floor(Math.max(x,Math.max(xb,xc))));
            int top=Math.max(0,(int)Math.floor(Math.min(z,Math.min(zb,zc))));
            int bottom=Math.min(SUN_SIZE-1,(int)Math.floor(Math.max(z,Math.max(zb,zc))));
            float dx=xb-x,dz=zb-z,ex=xc-x,ez=zc-z,det=dx*ez-dz*ex;
            if(Math.abs(det)<1e-6f)continue;
            float uX=ez/det,uZ=-ex/det,vX=-dz/det,vZ=dx/det;
            float base=m[a+1],riseB=m[b+1]-base,riseC=m[c+1]-base;
            for(int row=top;row<=bottom;row++){
                float u=(left+.5f-x)*uX+(row+.5f-z)*uZ;
                float v=(left+.5f-x)*vX+(row+.5f-z)*vZ;
                int index=row*SUN_SIZE+left;
                for(int col=left;col<=right;col++,index++,u+=uX,v+=vX){
                    if(u<-.0001f||v<-.0001f||u+v>1.0001f)continue;
                    int encoded=Math.min(255,Math.round(4f*(base+u*riseB+v*riseC)));
                    if(encoded>(depth[index]&255))depth[index]=(byte)encoded;
                }
            }
        }
        ByteBuffer result=ByteBuffer.allocateDirect(depth.length);
        result.put(depth).flip();
        return result;
    }
}
