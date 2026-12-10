package com.bore2.game;

import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;

/** Pure-Java checks for the pixels that the Android Canvas view displays. */
public final class DogPortraitTest {
    private static void check(boolean ok,String message){
        if(!ok)throw new AssertionError(message);
    }

    private static int silhouette(int[] pixels){
        int hash=1;
        for(int color:pixels)hash=31*hash+(color==0?0:1);
        return hash;
    }

    private static void bounds(int[] pixels){
        int width=DogPortrait.WIDTH,height=DogPortrait.HEIGHT;
        int painted=0;
        for(int i=0;i<pixels.length;i++){
            if(pixels[i]==0)continue;
            painted++;
            check((pixels[i]>>>24)==255,"non-transparent pixels must be opaque");
            check(i%width>0&&i%width<width-1&&i>=width&&i<width*(height-1),"clipped artwork");
        }
        check(painted>400,"incomplete portrait");
    }

    public static void main(String[] args){
        DogPortrait art=new DogPortrait();
        int[] buffer=art.pixels;
        Set<Integer> portraits=new HashSet<>(),shapes=new HashSet<>();
        for(int breed=0;breed<6;breed++){
            art.render(breed,0,0,0,100,80,0);
            int shape=silhouette(buffer);
            check(shapes.add(shape),"breeds need distinct silhouettes");
            for(int coat=0;coat<6;coat++)for(int collar=0;collar<5;collar++){
                art.render(breed,coat,collar,0,100,80,0);
                check(silhouette(buffer)==shape,"color selection changed shape");
                check(portraits.add(Arrays.hashCode(buffer)),"duplicate breed, coat or collar");
                int[] first=buffer.clone();
                for(int trait=0;trait<4;trait++){
                    boolean moved=false;
                    for(long ms=0;ms<3600;ms+=90){
                        art.render(breed,coat,collar,trait,100,80,ms);
                        check(art.pixels==buffer,"frame allocated a replacement buffer");
                        bounds(buffer);
                        if(!Arrays.equals(first,buffer))moved=true;
                    }
                    check(moved,"trait never animates");
                }
                art.render(breed,coat,collar,0,20,80,0);
                bounds(buffer);
                check(!Arrays.equals(first,buffer),"hunger has no effect");
                art.render(breed,coat,collar,0,100,10,0);
                check(!Arrays.equals(first,buffer),"low happiness has no effect");
                art.render(breed,coat,collar,0,100,80,0);
                check(Arrays.equals(first,buffer),"stale pixels after changing needs or appearance");
            }
        }
        System.out.println("Android dog art passed for "+shapes.size()+" silhouettes, "+
                portraits.size()+" appearances and 28,800 animation frames");
    }
}
