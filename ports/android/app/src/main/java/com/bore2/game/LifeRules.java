package com.bore2.game;

import java.util.Arrays;

/** Platform-neutral mobile life rules; lot IDs match src/bigmap.h. */
final class LifeRules {
    static final int HOMES=0, WORK=1, FOOD=2, VENUES=3, TALL=4, HIGHLANDS=5, CALENDAR=6;
    static final int LEASE=75, DAILY_RENT=12, LIMIT=1_000_000;
    static final int FUN_DECAY_MINUTES=180,SOCIAL_DECAY_MINUTES=240;
    static boolean isHome(int lot){return lot>=1&&lot<=5;}
    static int starterPrice(int lot){return switch(lot){
        case 2 -> 75; case 1 -> 100; case 3 -> 125; case 4 -> 150; case 5 -> 175; default -> 0;
    };}
    static boolean isWork(int lot){switch(lot){case 6:case 7:case 8:case 9:case 14:case 20:case 21:case 25:case 27:case 29:case 30:case 31:return true;default:return false;}}
    static boolean isFood(int lot){switch(lot){case 6:case 7:case 10:case 15:case 21:case 25:case 30:case 31:return true;default:return false;}}
    static boolean isVenue(int lot){switch(lot){case 8:case 10:case 11:case 12:case 13:case 15:case 16:case 20:case 21:case 23:case 27:case 28:case 29:case 33:case 34:return true;default:return false;}}
    /** Exact native outing groups, not all general-purpose social venues. */
    static boolean isCalendarVenue(int lot){
        switch(lot){case 8:case 10:case 11:case 12:case 13:case 15:case 16:case 20:case 21:case 23:case 27:case 28:case 29:case 33:case 34:return true;default:return false;}
    }
    static boolean inside(int x,int y){return x>=0&&x<1024&&y>=0&&y<1024;}
    static int pack(int x,int y){return x|(y<<16);}
    static int x(int pos){return pos&65535;}
    static int y(int pos){return pos>>>16;}
    static int distance(int x,int y,int X,int Y){return Math.abs(x-X)+Math.abs(y-Y);}
    static boolean validRoute(int x,int y,int X,int Y,int[] path){
        if(path==null||path.length>1089||!inside(x,y)||!inside(X,Y))return false;
        for(int p:path){int nx=x(p),ny=y(p);if(!inside(nx,ny)||distance(x,y,nx,ny)!=1)return false;x=nx;y=ny;}
        return x==X&&y==Y;
    }
    static int travelMinutes(int n){return Math.max(0,Math.min(1089,n))*3;}
    static int travelEnergy(int n){return (Math.max(0,Math.min(1089,n))+3)/4;}
    static int credit(int funds,int amount){return (int)Math.max(0,Math.min(LIMIT,(long)funds+amount));}
    static int[] rent(int funds,int debt,int days,boolean leased){
        long bill=Math.max(0,Math.min(LIMIT,(long)debt+(leased?(long)Math.max(0,days)*DAILY_RENT:0)));
        int cash=Math.max(0,Math.min(LIMIT,funds)),paid=(int)Math.min(bill,cash);
        return new int[]{cash-paid,(int)bill-paid};
    }
    // Retain sub-minute travel time across separate short walks and saves.
    static final int WALK_CLOCK_MS=1200;
    static final int WALK_PACE_COUNT=4, DEFAULT_WALK_PACE=1;
    static int walkPace(int pace){return pace>=0&&pace<WALK_PACE_COUNT?pace:DEFAULT_WALK_PACE;}
    static int walkClockMs(int pace){
        return WALK_CLOCK_MS*(switch(walkPace(pace)){case 1 -> 2;case 2 -> 4;case 3 -> 10;default -> 1;});
    }
    // A completed tile earns canonical 1/1200-minute ticks, regardless of
    // route length. Round once per tile, not per route or save. Keep the
    // legacy remainder representation so changing pace never revalues it.
    static int walkClockUnits(int elapsedMs,int pace){
        int divisor=walkClockMs(pace)/WALK_CLOCK_MS;
        return (int)(((long)Math.max(0,elapsedMs)+divisor/2)/divisor);
    }
    static int[] walkClock(int remainder,int elapsed){
        long total=(long)Math.max(0,Math.min(WALK_CLOCK_MS-1,remainder))+Math.max(0,elapsed);
        return new int[]{(int)(total/WALK_CLOCK_MS),(int)(total%WALK_CLOCK_MS)};
    }
    static int elapsedBuckets(int minute,int elapsed,int interval){return (minute+elapsed)/interval-minute/interval;}
    static int needAfterTime(int value,int minute,int elapsed,int interval){
        return Math.max(0,Math.min(100,value)-elapsedBuckets(minute,elapsed,interval));
    }
    /** Resulting energy/food for a short wait; null rejects an invalid request. */
    static int[] waitNeeds(int minute,int elapsed,int energy,int food){
        if(minute<0||minute>=1440||elapsed<1||elapsed>60)return null;
        return new int[]{needAfterTime(energy,minute,elapsed,60),needAfterTime(food,minute,elapsed,30)};
    }
    static int payBonus(int shifts){return Math.min(5,Math.max(0,shifts)/4)*10;}
    private static boolean matches(int lot,int kind){
        switch(kind){case HOMES:return isHome(lot);case WORK:return isWork(lot);case FOOD:return isFood(lot);case VENUES:return isVenue(lot);case CALENDAR:return isCalendarVenue(lot);default:return false;}
    }
    // Encode distance once per candidate, with the original y/x tie order.
    // Ten bits per coordinate suffice for the 1024-square native world.
    private static long rank(int x,int y,int px,int py){
        return ((Math.abs((long)x-px)+Math.abs((long)y-py))<<20)|((long)y<<10)|x;
    }
    private static int[] rankedLots(long[] ranks,int count,int max){
        Arrays.sort(ranks,0,count);
        int[] out=new int[Math.min(max,count)];
        for(int i=0;i<out.length;i++)out[i]=pack((int)(ranks[i]&1023),(int)((ranks[i]>>>10)&1023));
        return out;
    }
    static int[] nearby(int[] tiles,int cx,int cy,int radius,int px,int py,int kind,int max){
        if(radius<0||radius>16||max<=0||tiles==null||!inside(cx,cy))return new int[0];
        int side=2*radius+1;if(tiles.length!=side*side)return new int[0];
        long[] ranks=new long[tiles.length];int count=0;
        for(int row=0;row<side;row++)for(int col=0;col<side;col++){
            int code=tiles[row*side+col],x=cx-radius+col,y=cy-radius+row;
            if(inside(x,y)&&(code&7)!=0&&(kind==TALL?(((code>>>3)&63)==14||((code>>>3)&63)==15)&&((code>>>17)&7)>1:kind==HIGHLANDS?((code&7)==5&&((code>>>3)&63)==0):matches((code>>>3)&63,kind)))ranks[count++]=rank(x,y,px,py);
        }
        return rankedLots(ranks,count,max);
    }
    /** Keep the move-in listings in the capital and on blocks with residential neighbors. */
    static int[] starterLots(int[] tiles,int cx,int cy,int radius,int capitalX,int capitalY,int max){
        if(tiles==null||radius<1||radius>16||max<=0||!inside(cx,cy)||!inside(capitalX,capitalY))return new int[0];
        int side=2*radius+1,c=capitalX-cx+radius,r=capitalY-cy+radius;
        if(tiles.length!=side*side||c<0||r<0||c>=side||r>=side)return new int[0];
        int city=(tiles[r*side+c]>>>20)&255;
        long[] ranks=new long[tiles.length];int count=0,preferred=0;
        for(int i=0;i<tiles.length;i++){
            int code=tiles[i],column=i%side,row=i/side,x0=cx+column-radius,y0=cy+row-radius;
            if(!inside(x0,y0)||(code&7)==0||((code>>>20)&255)!=city||((code>>>9)&255)==0||!isHome((code>>>3)&63))continue;
            int neighbors=0;
            for(int y=Math.max(0,row-2);y<=Math.min(side-1,row+2)&&neighbors<3;y++)
                for(int x=Math.max(0,column-2);x<=Math.min(side-1,column+2)&&neighbors<3;x++){
                    int cell=tiles[y*side+x];
                    if(inside(cx+x-radius,cy+y-radius)&&(cell&7)!=0&&isHome((cell>>>3)&63))neighbors++;
                }
            // Isolated lots are fallback only, never ahead of a neighborhood.
            long key=rank(x0,y0,capitalX,capitalY);
            if(neighbors>=3)preferred++;else key|=1L<<60;
            ranks[count++]=key;
        }
        return rankedLots(ranks,count,preferred>0?Math.min(max,preferred):max);
    }
    private LifeRules(){}
}
