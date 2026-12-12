package com.bore2.game;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;

/** Bounded mobile resident schedule; every identity belongs to one generated home block. */
final class ResidentSchedule {
    static final int HOME=0,WORK=1,LUNCH=2,LEISURE=3,SLEEP=4,COMMUTE=5,REACH=3,MAP=1024;
    static int pack(int x,int y){return x|(y<<16);}
    static int x(int key){return key&65535;}
    static int y(int key){return key>>>16;}
    static boolean inside(int x,int y){return x>=0&&y>=0&&x<MAP&&y<MAP;}
    static int distance(int a,int b){return Math.abs(x(a)-x(b))+Math.abs(y(a)-y(b));}
    static int mix(int v){v^=v>>>16;v*=0x7feb352d;v^=v>>>15;v*=0x846ca68b;return v^(v>>>16);}
    static int trait(int seed,int home){return mix(seed^home)&15;}
    static boolean homeLot(int lot){return lot>=1&&lot<=5;}
    static boolean workLot(int lot){switch(lot){case 6:case 7:case 8:case 9:case 14:case 20:case 21:case 25:case 27:case 29:case 30:case 31:return true;default:return false;}}
    static boolean foodLot(int lot){switch(lot){case 6:case 7:case 10:case 15:case 21:case 25:case 30:case 31:return true;default:return false;}}
    static boolean leisureLot(int lot){switch(lot){case 6:case 7:case 8:case 11:case 13:case 16:case 17:case 18:case 20:case 21:case 22:case 23:case 24:case 25:case 27:case 28:case 29:case 31:case 33:case 34:return true;default:return false;}}
    static boolean openAt(int lot,int minute){
        switch(lot){
            case 27:case 29:case 20:return minute>=480&&minute<1140;
            case 7:return minute>=360&&minute<1320;
            case 25:return minute>=660&&minute<1320;
            case 24:return minute>=540&&minute<1140;
            case 11:return minute>=540&&minute<1140;
            case 22:return minute>=960&&minute<1440;
            case 13:case 23:return minute>=660&&minute<1380;
            case 8:return minute>=360&&minute<1320;
            case 21:case 6:case 28:return minute>=420&&minute<1260;
            default:return true;
        }
    }
    static int preference(int trait,int lot){
        switch(trait){
            case 0:return lot==16||lot==17||lot==13?4:0;
            case 1:return lot==27||lot==7?4:0;
            case 2:return lot==21||lot==23||lot==28?4:0;
            case 3:return lot==8||lot==11||lot==18?5:0;
            case 4:return lot==29||lot==27||lot==23?5:0;
            case 5:return lot==13||lot==34||lot==33?5:0;
            case 6:return lot==16||lot==25||lot==21?4:0;
            case 7:return lot==7||lot==21||lot==25?5:0;
            case 8:return lot==27||lot==16||lot==20?5:0;
            case 9:return lot==17||lot==22||lot==21?5:0;
            case 10:return lot==6||lot==28||lot==29?4:0;
            case 11:return lot==13||lot==7||lot==31?4:0;
            case 12:return lot==13||lot==18||lot==17?5:0;
            case 13:return lot==27||lot==29?6:0;
            case 14:return lot==22||lot==21||lot==23?4:0;
            case 15:return lot==16||lot==11||lot==17?5:0;
            default:return lot==16||lot==21?2:0;
        }
    }
    // All cutoffs coincide with NeighborhoodMotion boundaries so the
    // bounded schedule cache and commute forecasts remain exact.
    static boolean leisureAt(int trait,int seed,int home,int day,int minute){
        int start=day>=5?(trait==3||trait==15?540:600):1020;
        if(minute<start||minute>=1260)return false;
        int roll=mix(seed^home^day);
        if(trait==8&&(roll&3)!=0)return false;
        if(minute<1140)return true;
        if(trait==9||trait==12||trait==14)return true;
        if(trait==1||trait==2||trait==8)return (roll&3)==0;
        return (roll&1)==0;
    }
    // Existing cohabiting residents keep their established home-care
    // schedule; new autonomous outings apply to independent townies.
    static boolean householdLeisureAt(int trait,int seed,int home,int day,int minute){
        return minute>=(day>=5?600:1020)&&minute<1260&&(trait!=8||(mix(seed^home^day)&3)==0);
    }
    static boolean householdLeisureLot(int lot){
        return leisureLot(lot)&&lot!=6&&lot!=7&&lot!=24&&lot!=28&&lot!=31;
    }
    static int establishedPreference(int trait,int lot){
        switch(trait){
            case 0:case 1:case 2:case 10:case 11:case 12:return lot==16||lot==21?2:0;
            default:return preference(trait,lot);
        }
    }
    static boolean establishedOpenAt(int lot,int minute){
        return lot==7||lot==24||lot==25||lot==28||openAt(lot,minute);
    }
    static final class Entry {
        final int home,location,phase;
        Entry(int home,int location,int phase){this.home=home;this.location=location;this.phase=phase;}
    }
    static final class Grid {
        // Owned by MainActivity's UI thread. The terrain is immutable; lazy
        // decision caches are private to this grid and are not thread-safe.
        final int cx,cy,radius,side;
        private final int[] cells;
        // One lazy slot per bounded terrain cell, owned by this immutable grid.
        // Entries are immutable; callers never receive search scratch storage.
        private final Plan[] plans;
        private static final class Plan {
            int[] reachable;
            int seed,home,day=-1,firstBoundary,secondBoundary;
            Entry first,second;
            int routeFrom=-1,routeTo=-1;
            Entry[] commute;
            void identify(int nextSeed,int nextHome,int nextDay){
                if(seed==nextSeed&&home==nextHome&&day==nextDay)return;
                seed=nextSeed;home=nextHome;day=nextDay;first=second=null;
                routeFrom=routeTo=-1;commute=null;
            }
            Entry cached(int boundary){
                if(first!=null&&firstBoundary==boundary)return first;
                if(second==null||secondBoundary!=boundary)return null;
                Entry old=first;first=second;second=old;
                int oldBoundary=firstBoundary;firstBoundary=secondBoundary;secondBoundary=oldBoundary;
                return first;
            }
            Entry remember(int boundary,Entry entry){
                second=first;secondBoundary=firstBoundary;first=entry;firstBoundary=boundary;
                return entry;
            }
        }
        private Grid(int cx,int cy,int radius,int[] cells){
            this.cx=cx;this.cy=cy;this.radius=radius;side=2*radius+1;this.cells=cells.clone();
            plans=new Plan[cells.length];
        }
        static Grid create(int cx,int cy,int radius,int[] cells){
            if(radius<REACH||radius>16||cx<radius||cy<radius||cx>=MAP-radius||cy>=MAP-radius||cells==null||cells.length!=(2*radius+1)*(2*radius+1))return null;
            return new Grid(cx,cy,radius,cells);
        }
        boolean covers(int X,int Y,int r){return inside(X,Y)&&Math.max(0,X-r)>=cx-radius&&Math.min(MAP-1,X+r)<=cx+radius&&Math.max(0,Y-r)>=cy-radius&&Math.min(MAP-1,Y+r)<=cy+radius;}
        int lot(int X,int Y){
            if(!covers(X,Y,0))return -1;
            int code=cells[(Y-cy+radius)*side+X-cx+radius],lot=(code>>>3)&63;
            return (code&7)==0||lot==32?-1:lot;
        }
        private Plan plan(int residence){
            int index=(y(residence)-cy+radius)*side+x(residence)-cx+radius;
            Plan p=plans[index];if(p==null)plans[index]=p=new Plan();return p;
        }
        private int[] reachable(int residence){
            int hx=x(residence),hy=y(residence);
            int[] queue=new int[49],dist=new int[49];Arrays.fill(dist,-1);
            int head=0,tail=1;queue[0]=24;dist[24]=0;
            while(head<tail){
                int at=queue[head++],u=at%7,v=at/7,d=dist[at];
                if(d>=REACH)continue;
                for(int k=0;k<4;k++){
                    int U=u+(k==0?1:k==2?-1:0),V=v+(k==1?1:k==3?-1:0);
                    if(U<0||V<0||U>=7||V>=7)continue;
                    int i=V*7+U;if(dist[i]>=0||lot(hx+U-3,hy+V-3)<0)continue;
                    dist[i]=d+1;queue[tail++]=i;
                }
            }
            // At most 25 reachable cells in the original radius-three diamond.
            int[] out=new int[tail];
            for(int i=0;i<tail;i++)out[i]=queue[i]|(dist[queue[i]]<<6);
            return out;
        }
        Entry where(int seed,int home,int day,int minute){return whereAt(seed,home,home,day,minute);}
        Entry whereAt(int seed,int home,int residence,int day,int minute){
            int hx=x(residence),hy=y(residence);
            if(!covers(hx,hy,REACH)||!homeLot(lot(hx,hy)))return null;
            if(day<0||day>6||minute<0||minute>=1440)return new Entry(home,residence,SLEEP);
            Plan p=plan(residence);p.identify(seed,home,day);
            // Commutes already share this table with schedule and venue hours.
            // Keep both neighboring segments: locatedAt queries now and before.
            int boundary=NeighborhoodMotion.boundary(minute);Entry cached=p.cached(boundary);
            if(cached!=null)return cached;
            int t=trait(seed,home),phase=HOME;
            boolean household=home!=residence;
            if(minute<420||minute>=1320)phase=SLEEP;
            else if(day<5&&minute>=480&&minute<1020)phase=minute>=720&&minute<780?LUNCH:WORK;
            else if(household?householdLeisureAt(t,seed,home,day,minute):leisureAt(t,seed,home,day,minute))phase=LEISURE;
            if(phase==HOME||phase==SLEEP)return p.remember(boundary,new Entry(home,residence,phase));
            if(p.reachable==null)p.reachable=reachable(residence);
            int best=residence,score=Integer.MIN_VALUE;
            for(int cell:p.reachable){
                int at=cell&63,u=at%7,v=at/7,d=cell>>>6,X=hx+u-3,Y=hy+v-3,lot=lot(X,Y);
                boolean independentLeisure=phase==LEISURE&&!household;
                boolean match=phase==WORK?workLot(lot):phase==LUNCH?foodLot(lot)&&establishedOpenAt(lot,minute):
                    independentLeisure?leisureLot(lot)&&openAt(lot,minute):householdLeisureLot(lot)&&establishedOpenAt(lot,minute);
                if(d>0&&match){int key=pack(X,Y);// Free-time destinations may vary with the weekday, but work and lunch
                    // stay familiar; the cache is already keyed by day.
                    int salt=independentLeisure?day*0x9e3779b9:0;
                    int interest=independentLeisure?preference(t,lot):establishedPreference(t,lot);
                    int s=5*interest-2*d+(mix(seed^home^key^salt)&7);if(s>score||(s==score&&key<best)){score=s;best=key;}}
            }
            return p.remember(boundary,new Entry(home,best,best==residence?HOME:phase));
        }
        Entry located(int seed,int home,int day,int minute){return locatedAt(seed,home,home,day,minute);}
        Entry locatedAt(int seed,int home,int residence,int day,int minute){
            Entry now=whereAt(seed,home,residence,day,minute);
            if(now==null||minute<0||minute>=1440)return now;
            int boundary=NeighborhoodMotion.boundary(minute),elapsed=minute-boundary;
            if(boundary==0||elapsed>=2*REACH*NeighborhoodMotion.MINUTES_PER_BLOCK)return now;
            Entry before=whereAt(seed,home,residence,day,boundary-1);
            if(before==null||before.location==now.location)return now;
            Plan p=plan(residence);
            if(p.routeFrom!=before.location||p.routeTo!=now.location){
                int[] path=NeighborhoodMotion.route(this::lot,residence,before.location,now.location);
                p.routeFrom=before.location;p.routeTo=now.location;
                p.commute=path==null?null:new Entry[path.length-1];
                if(path!=null)for(int i=0;i<p.commute.length;i++)p.commute[i]=new Entry(home,path[i],COMMUTE);
            }
            if(p.commute==null||elapsed>=p.commute.length*NeighborhoodMotion.MINUTES_PER_BLOCK)return now;
            return p.commute[elapsed/NeighborhoodMotion.MINUTES_PER_BLOCK];
        }
        /** Exclusive end for an entry returned by this grid's locatedAt at minute. */
        int stableUntil(int minute,Entry entry){
            if(minute<0||minute>=1440||entry==null||entry.phase<HOME||entry.phase>COMMUTE)return -1;
            int until=NeighborhoodMotion.nextBoundary(minute);
            if(entry.phase!=COMMUTE)return until;
            int elapsed=minute-NeighborhoodMotion.boundary(minute),step=NeighborhoodMotion.MINUTES_PER_BLOCK;
            return Math.min(until,minute+step-elapsed%step);
        }
        ArrayList<Entry> snapshot(int seed,int X,int Y,int radius,int day,int minute,int excluded){return snapshot(seed,X,Y,radius,day,minute,excluded,-1);}
        ArrayList<Entry> snapshot(int seed,int X,int Y,int radius,int day,int minute,int excluded,int roommate){
            ArrayList<Entry> out=new ArrayList<>();
            boolean shared=Household.local(roommate,excluded);
            if(radius<0||radius>4||!covers(X,Y,radius+2*REACH))return out;
            // Destinations and commute waypoints stay within Manhattan REACH
            // of home. The square's outer corners cannot contribute residents.
            for(int y=Math.max(0,Y-radius-REACH);y<=Math.min(MAP-1,Y+radius+REACH);y++){
                int reach=radius+REACH-Math.max(0,Math.abs(y-Y)-radius);
                for(int x=Math.max(0,X-reach);x<=Math.min(MAP-1,X+reach);x++){
                    int key=pack(x,y);if(key==excluded||(shared&&key==roommate)||!homeLot(lot(x,y)))continue;
                    Entry e=located(seed,key,day,minute);
                    if(e!=null&&Math.abs(x(e.location)-X)<=radius&&Math.abs(y(e.location)-Y)<=radius)out.add(e);
                }
            }
            if(shared){
                Entry e=locatedAt(seed,roommate,excluded,day,minute);
                if(e!=null&&Math.abs(x(e.location)-X)<=radius&&Math.abs(y(e.location)-Y)<=radius)out.add(e);
            }
            return out;
        }
        int[] streetActors(int seed,int X,int Y,int radius,int day,int minute,int excluded,int limit){return streetActors(seed,X,Y,radius,day,minute,excluded,-1,limit);}
        int[] streetActors(int seed,int X,int Y,int radius,int day,int minute,int excluded,int roommate,int limit){
            if(limit<=0)return new int[0];limit=Math.min(16,limit);
            ArrayList<Entry> list=snapshot(seed,X,Y,radius,day,minute,excluded,roommate);
            list.sort(Comparator.comparingInt((Entry e)->distance(e.location,pack(X,Y))).thenComparingInt(e->e.home));
            HashMap<Integer,Integer> slots=new HashMap<>();int[] out=new int[limit*3];int n=0;
            for(Entry e:list){
                if(e.phase==HOME||e.phase==SLEEP)continue;
                int slot=slots.getOrDefault(e.location,0);if(slot>=4)continue;
                slots.put(e.location,slot+1);out[n++]=x(e.location)*18+slot+1;out[n++]=y(e.location)*18+3;out[n++]=e.home;
                if(n>=out.length)break;
            }
            return Arrays.copyOf(out,n);
        }
    }
    private ResidentSchedule(){}
}
