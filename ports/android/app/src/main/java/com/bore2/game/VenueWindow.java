package com.bore2.game;

import java.util.function.IntPredicate;
import java.util.function.IntUnaryOperator;

/** Inclusive same-day availability for a whole shared activity. */
final class VenueWindow {
    static boolean covers(int start,int finish,IntPredicate available,IntUnaryOperator stableUntil){
        if(start<0||finish<start||finish>=1440||available==null||stableUntil==null)return false;
        for(int t=start;t<=finish;){
            if(!available.test(t))return false;
            int until=stableUntil.applyAsInt(t);
            t=until>t&&until<=1440?until:t+1;
        }
        return true;
    }
    private VenueWindow(){}
}
