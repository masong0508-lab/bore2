package com.bore2.game;

import android.graphics.Canvas;
import java.lang.reflect.Field;

/** Test-only normalization. Keep the actual rendered coordinates and
 * map them back to resident IDs rather than assuming a fixed paint order. */
final class RecordedActors {
    private static Object read(InteriorView view,String name){
        try{Field field=InteriorView.class.getDeclaredField(name);field.setAccessible(true);return field.get(view);}
        catch(ReflectiveOperationException e){throw new AssertionError(e);}
    }
    static Canvas rosterOrder(InteriorView view,Canvas canvas){
        int actors=canvas.actors,player=canvas.playerActor;
        if(actors<1||player<0||player>=actors)throw new AssertionError("player selection ring not drawn");
        int count=(Integer)read(view,"paintedResidentCount");
        if(count!=actors-1)throw new AssertionError("drawn actor count differs from painted roster");
        for(int i=1;i<actors;i++)if(canvas.actorY[i]+.01f<canvas.actorY[i-1])
            throw new AssertionError("actors rendered out of ground-depth order");
        float[] x=canvas.actorX.clone(),y=canvas.actorY.clone();
        int[] ids=(int[])read(view,"paintedResidentIds");
        IndoorCrowd crowd=(IndoorCrowd)read(view,"crowd");
        boolean[] used=new boolean[count];
        int resident=0;
        for(int i=0;i<actors;i++){
            int slot;
            if(i==player)slot=actors-1;
            else{
                if(crowd==null)throw new AssertionError("resident drawn without crowd");
                slot=crowd.index(ids[resident++]);
                if(slot<0||slot>=count||used[slot])throw new AssertionError("painted actor lost or duplicated its identity");
                used[slot]=true;
            }
            canvas.actorX[slot]=x[i];canvas.actorY[slot]=y[i];
        }
        return canvas;
    }
    private RecordedActors(){}
}
