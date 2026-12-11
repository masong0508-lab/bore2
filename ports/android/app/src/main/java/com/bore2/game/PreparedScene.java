package com.bore2.game;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.function.BooleanSupplier;

/** CPU-only scene preparation. The mesh and its indexes share one identity. */
final class PreparedScene {
    final float[] mesh;
    final ByteBuffer gpu;
    final GroundIndex ground;
    final RayIndex ray;
    private PreparedScene(float[] mesh,ByteBuffer gpu,GroundIndex ground,RayIndex ray){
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
        return current.getAsBoolean()?new PreparedScene(mesh,gpu,ground,ray):null;
    }
}
