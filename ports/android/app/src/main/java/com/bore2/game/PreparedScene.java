package com.bore2.game;

import java.util.function.BooleanSupplier;

/** CPU-only scene preparation. The mesh and its indexes share one identity. */
final class PreparedScene {
    final float[] mesh;
    final GroundIndex ground;
    final RayIndex ray;
    private PreparedScene(float[] mesh,GroundIndex ground,RayIndex ray){
        this.mesh=mesh;this.ground=ground;this.ray=ray;
    }
    static PreparedScene build(float[] mesh,BooleanSupplier current){
        if(mesh==null||mesh.length==0||mesh.length%18!=0||!current.getAsBoolean())return null;
        GroundIndex ground=GroundIndex.build(mesh);
        if(!current.getAsBoolean())return null;
        RayIndex ray=RayIndex.build(mesh);
        if(!current.getAsBoolean())return null;
        // A bounded index allocation can fail independently. Keep the original
        // mesh and use the exact scan for whichever index is unavailable.
        return new PreparedScene(mesh,ground,ray);
    }
}
