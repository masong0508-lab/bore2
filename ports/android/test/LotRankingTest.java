package com.bore2.game;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.Random;

/** Compare primitive ordering against a separate boxed reference search. */
public final class LotRankingTest {
    private static final int[] WORK={6,7,8,9,14,20,21,25,27,29,30,31};
    private static final int[] FOOD={6,7,10,15,21,25,30,31};
    private static final int[] VENUE={8,10,11,12,13,15,16,20,21,23,27,28,29,33,34};
    private static boolean matches(int code,int kind){
        if((code&7)==0)return false;
        int lot=(code>>>3)&63;
        return switch(kind){
            case 0 -> lot>=1&&lot<=5;
            case 1 -> Arrays.binarySearch(WORK,lot)>=0;
            case 2 -> Arrays.binarySearch(FOOD,lot)>=0;
            case 3,6 -> Arrays.binarySearch(VENUE,lot)>=0;
            case 4 -> (lot==14||lot==15)&&((code>>>17)&7)>1;
            case 5 -> (code&7)==5&&lot==0;
            default -> false;
        };
    }
    private static int[] ordered(ArrayList<Integer> entries,int px,int py,int max){
        entries.sort(Comparator.comparingLong((Integer p)->Math.abs((long)LifeRules.x(p)-px)+Math.abs((long)LifeRules.y(p)-py)).thenComparingInt(p->p));
        return entries.stream().limit(max).mapToInt(Integer::intValue).toArray();
    }
    private static int[] nearby(int[] tiles,int cx,int cy,int radius,int px,int py,int kind,int max){
        ArrayList<Integer> entries=new ArrayList<>();int side=2*radius+1;
        for(int i=0;i<tiles.length;i++){
            int x=cx+i%side-radius,y=cy+i/side-radius;
            if(LifeRules.inside(x,y)&&matches(tiles[i],kind))entries.add(LifeRules.pack(x,y));
        }
        return ordered(entries,px,py,max);
    }
    private static int[] starter(int[] tiles,int cx,int cy,int radius,int max){
        ArrayList<Integer> connected=new ArrayList<>(),quiet=new ArrayList<>();int side=2*radius+1;
        int city=(tiles[tiles.length/2]>>>20)&255;
        for(int i=0;i<tiles.length;i++){
            int code=tiles[i],x=cx+i%side-radius,y=cy+i/side-radius;
            if(!LifeRules.inside(x,y)||!matches(code,0)||((code>>>9)&255)==0||((code>>>20)&255)!=city)continue;
            int neighbors=0;
            for(int j=0;j<tiles.length;j++){
                int nx=cx+j%side-radius,ny=cy+j/side-radius;
                if(Math.abs(nx-x)<=2&&Math.abs(ny-y)<=2&&LifeRules.inside(nx,ny)&&matches(tiles[j],0))neighbors++;
            }
            (neighbors>=3?connected:quiet).add(LifeRules.pack(x,y));
        }
        return ordered(connected.isEmpty()?quiet:connected,cx,cy,max);
    }
    public static void main(String[] args){
        Random rng=new Random(20261210L);int checks=0;
        for(int trial=0;trial<512;trial++){
            int radius=1+rng.nextInt(16),side=2*radius+1;
            int cx=trial%4==0?0:trial%4==1?1023:rng.nextInt(1024);
            int cy=trial%4==2?0:trial%4==3?1023:rng.nextInt(1024);
            int px=trial%32==0?Integer.MIN_VALUE:rng.nextInt(1024),py=trial%32==0?Integer.MAX_VALUE:rng.nextInt(1024);
            int max=trial%8==0?Integer.MAX_VALUE:1+rng.nextInt(20);
            int[] tiles=new int[side*side];
            for(int i=0;i<tiles.length;i++)tiles[i]=rng.nextInt(8)|(rng.nextInt(36)<<3)|(rng.nextInt(4)<<9)|(rng.nextInt(8)<<17)|(rng.nextInt(3)<<20);
            for(int kind=0;kind<=6;kind++){
                if(!Arrays.equals(nearby(tiles,cx,cy,radius,px,py,kind,max),LifeRules.nearby(tiles,cx,cy,radius,px,py,kind,max)))throw new AssertionError("nearby "+trial+" kind "+kind);
                checks++;
            }
            if(!Arrays.equals(starter(tiles,cx,cy,radius,max),LifeRules.starterLots(tiles,cx,cy,radius,cx,cy,max)))throw new AssertionError("starter "+trial);
            checks++;
        }
        int[] edge=new int[9];Arrays.fill(edge,2|(1<<3)|(1<<9));
        int[] valid=LifeRules.starterLots(edge,0,0,1,0,0,9);
        if(valid.length!=4)throw new AssertionError("off-map homes must not appear");
        for(int p:valid)if(!LifeRules.inside(LifeRules.x(p),LifeRules.y(p)))throw new AssertionError("off-map listing");
        System.out.println("Lot ranking: "+checks+" reference comparisons, extreme distances, bounded world edges PASS");
    }
}
