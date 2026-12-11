package com.bore2.game;

import java.util.Arrays;
import java.util.Random;

public final class VenueWindowTest {
    static int checks;
    static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
    public static void main(String[] args){
        boolean[] available=new boolean[1440];Arrays.fill(available,true);
        int[] reads={0};
        check(VenueWindow.covers(600,660,t->{reads[0]++;return available[t];},t->1440)&&reads[0]==1,"certified interval needs one check");
        available[630]=false;
        check(!VenueWindow.covers(600,660,t->available[t],t->t+1),"guest who leaves and returns cannot earn shared credit");
        check(!VenueWindow.covers(630,630,t->available[t],t->t+1),"inclusive endpoint");
        check(VenueWindow.covers(1439,1439,t->available[t],t->1440),"final minute is valid");
        check(!VenueWindow.covers(1439,1440,t->true,t->1440),"no midnight claim");
        check(!VenueWindow.covers(-1,10,t->true,t->1440)&&!VenueWindow.covers(10,9,t->true,t->1440),"invalid range");
        check(!VenueWindow.covers(10,10,null,t->1440)&&!VenueWindow.covers(10,10,t->true,null),"missing schedule");
        Random rng=new Random(20261211L);
        int[] ends=new int[1440];
        int cases=0;
        for(int trial=0;trial<256;trial++){
            for(int t=0;t<1440;){
                int end=Math.min(1440,t+1+rng.nextInt(180));boolean free=rng.nextBoolean();
                Arrays.fill(available,t,end,free);Arrays.fill(ends,t,end,end);t=end;
            }
            for(int i=0;i<32;i++){
                int start=rng.nextInt(1440),finish=Math.min(1439,start+rng.nextInt(180));
                boolean expected=true;for(int t=start;t<=finish;t++)expected&=available[t];
                for(int mode=0;mode<4;mode++){
                    final int m=mode;
                    check(VenueWindow.covers(start,finish,t->available[t],
                        t->m==0?t+1:m==1?ends[t]:m==2?t:1441)==expected,"point oracle");
                    cases++;
                }
            }
        }
        System.out.println("VenueWindow: "+cases+" schedule comparisons; "+checks+" total checks PASS");
    }
}
