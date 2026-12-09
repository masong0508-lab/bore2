package com.bore2.game;
public final class IndoorCrowdTest {
    static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    static int c(int x,int y){return y*18+x;}
    static void seats(IndoorCrowd crowd,int... pairs){
        check(crowd.size()*2==pairs.length,"incorrect admitted count "+crowd.size());
        for(int i=0;i<crowd.size();i++)check(crowd.id(i)==pairs[2*i]&&crowd.cell(i)==pairs[2*i+1],
            "unexpected resident at index "+i+": "+crowd.id(i)+":"+crowd.cell(i));
    }
    static void access(IndoorCrowd crowd,boolean[] floor,int player,int entry,int stairs,int[][] stations){
        check(crowd.route(player,entry)!=null&&(stairs<0||crowd.route(player,stairs)!=null),"door or stairs obstructed");
        for(int[] station:stations)check(crowd.routeToAny(player,station)!=null,"inaccessible station");
        for(int at=0;at<floor.length;at++){
            int id=crowd.personAt(at);
            check(crowd.clear(at)==(floor[at]&&id<0),"ghost blocker or unblocked resident at "+at);
            if(crowd.clear(at))check(crowd.route(player,at)!=null,"isolated floor "+at);
        }
        for(int i=0;i<crowd.size();i++){
            check(crowd.personAt(crowd.cell(i))==crowd.id(i),"two residents share a seat");
            int[] path=crowd.routeToPerson(player,crowd.id(i));
            check(path!=null&&crowd.adjacent(path.length==0?player:path[path.length-1],crowd.id(i)),"no talking tile");
        }
    }
    static void stableRoster(boolean[] floor,int[] walls,int player,int entry,int stairs,int[][] use){
        int[] original={21,32,43,54};int preferred=c(10,7);
        IndoorCrowd crowd=IndoorCrowd.create(floor,walls,use,entry,stairs,player,original,preferred);
        int a=crowd.cell(0),b=crowd.cell(1),d=crowd.cell(2),e=crowd.cell(3);
        int[] overflow={65,54,32,21,43};
        crowd.reconcile(player,entry,stairs,use,overflow,c(3,3),-1,null);
        seats(crowd,21,a,32,b,43,d,54,e);access(crowd,floor,player,entry,stairs,use);
        crowd.reconcile(player,entry,stairs,use,new int[]{-3,54,54,65,21,65},preferred,-1,null);
        int newcomer=crowd.cell(2);
        seats(crowd,21,a,54,e,65,newcomer);access(crowd,floor,player,entry,stairs,use);
        crowd.reconcile(player,entry,stairs,use,new int[]{65},a,99,null);
        seats(crowd,65,newcomer);access(crowd,floor,player,entry,stairs,use);
        crowd.reconcile(player,entry,stairs,use,null,a,-1,null);
        seats(crowd);access(crowd,floor,player,entry,stairs,use);
    }
    static void priority(boolean[] floor,int[] walls,int player,int entry,int stairs,int[][] use){
        int[] all={1,2,3,4,5};int preferred=c(10,7);
        IndoorCrowd crowd=IndoorCrowd.create(floor,walls,use,entry,stairs,player,all,preferred);
        int a=crowd.cell(0),b=crowd.cell(1),d=crowd.cell(2),e=crowd.cell(3);
        // New station constraints require two incumbent cells clear. No one eviction can satisfy both.
        crowd.reconcile(player,entry,stairs,new int[][]{{a},{b}},all,preferred,5,null);
        seats(crowd,1,a,2,b,3,d,4,e);access(crowd,floor,player,entry,stairs,use);
        // A single required standing tile makes the last victim fail, and the next eligible.
        crowd.reconcile(player,entry,stairs,new int[][]{{d}},all,preferred,5,null);
        seats(crowd,1,a,2,b,4,e,5,crowd.cell(3));access(crowd,floor,player,entry,stairs,new int[][]{{d}});
        crowd=IndoorCrowd.create(floor,walls,use,entry,stairs,player,all,preferred);
        IndoorCrowd.Step step=crowd.advance(player,entry,stairs,use,3);
        check(step!=null&&step.index==3,"last incumbent must be walking");
        IndoorCrowd.Step kept=crowd.reconcile(player,entry,stairs,use,all,preferred,5,step);
        seats(crowd,1,a,2,b,4,step.to,5,crowd.cell(3));
        check(kept!=null&&kept.index==2&&kept.from==step.from&&kept.to==step.to,"priority displaced mover or lost path");
        access(crowd,floor,player,entry,stairs,use);
    }
    static void inFlightSeats(){
        boolean[] floor=new boolean[324];for(int at:new int[]{57,73,74,75,76,77})floor[at]=true;
        int[][] stations={{75}};int[] all={1,2};
        IndoorCrowd crowd=IndoorCrowd.create(floor,new int[324],stations,57,-1,57,new int[]{1},73);
        IndoorCrowd.Step step=crowd.advanceTowardWithTransit(57,57,-1,stations,new int[][]{{77}},0);
        check(step!=null&&step.hops()==4,"four-edge crossing missing");
        for(int at=73;at<=77;at++){
            IndoorCrowd.Step kept=crowd.reconcile(57,57,-1,stations,all,at,-1,step);
            check(kept!=null&&kept.index==0,"lost crossing");
            for(int k=0;k<=4;k++)check(kept.cellAt(k)==73+k,"changed waypoint");
            seats(crowd,1,77);access(crowd,floor,57,57,-1,stations);
        }
        crowd.reconcile(57,57,-1,stations,all,73,-1,null);
        seats(crowd,1,77,2,73);access(crowd,floor,57,57,-1,stations);
    }
    static void releasedIntermediate(){
        // After the two nonmovers depart, 111 is safe again but is still on the live 112→111→129 path.
        boolean[] floor=new boolean[324];
        for(int at:new int[]{57,75,76,77,93,95,111,112,113,129,130,131,148})floor[at]=true;
        int[][] stations={{76,57},{148,131},{77},{148,129},{95,112,93,76}};
        for(boolean landed:new boolean[]{false,true}){
            IndoorCrowd crowd=IndoorCrowd.create(floor,new int[324],stations,57,-1,57,new int[]{1,2,3},94);
            IndoorCrowd.Step step=crowd.advanceTowardWithTransit(57,57,-1,stations,
                new int[][]{stations[3],stations[3],stations[3]},0);
            check(step!=null&&crowd.id(step.index)==2&&step.from==112&&step.to==129&&step.cellAt(1)==111,
                  "expected second resident's two-edge crossing");
            crowd.reconcile(57,57,-1,stations,new int[]{2,99},111,-1,landed?null:step);
            check(crowd.size()==2&&crowd.id(1)==99,"newcomer should find a safe seat");
            check((crowd.cell(1)==111)==landed,"intermediate must be reserved exactly until landing");
            access(crowd,floor,57,57,-1,stations);
        }
    }
    public static void main(String[] args){
        boolean[] floor=new boolean[324];int[] walls=new int[324];
        for(int y=3;y<=9;y++)for(int x=3;x<=11;x++)if(x!=7||y==6)floor[c(x,y)]=true;
        int entry=c(3,6),stairs=c(11,6),player=c(4,6),passage=c(7,6);
        int[][] use={{c(3,4),c(4,3)},{c(10,8),c(11,9)}};
        stableRoster(floor,walls,player,entry,stairs,use);priority(floor,walls,player,entry,stairs,use);inFlightSeats();releasedIntermediate();
        int[] ids={21,32,43,54,65,21};
        IndoorCrowd crowd=IndoorCrowd.create(floor,walls,use,entry,stairs,player,ids,c(10,7));
        check(crowd.size()==4,"bounded crowd fills valid room");
        for(int i=0;i<crowd.size();i++){
            int at=crowd.cell(i);check(floor[at]&&at!=entry&&at!=stairs&&at!=player&&at!=passage,"never occupy doors, stairs, player or chokepoint");
            for(int j=0;j<i;j++)check(at!=crowd.cell(j)&&crowd.id(i)!=crowd.id(j),"distinct identity and tile");
            int[] route=crowd.routeToPerson(player,crowd.id(i));check(route!=null,"resident can be reached");
            int end=route.length==0?player:route[route.length-1];check(crowd.adjacent(end,crowd.id(i)),"talk from a clear adjacent tile");
            check(crowd.route(player,at)==null,"cannot walk through a resident");
        }
        check(crowd.route(player,entry)!=null&&crowd.route(player,stairs)!=null,"exit and stairs always accessible");
        for(int[] station:use)check(crowd.routeToAny(player,station)!=null,"every station reachable");
        IndoorCrowd same=IndoorCrowd.create(floor,walls,use,entry,stairs,player,ids,c(10,7));
        for(int i=0;i<crowd.size();i++)check(crowd.cell(i)==same.cell(i),"stable layout");
        boolean[] corridor=new boolean[324];for(int x=1;x<10;x++)corridor[c(x,5)]=true;
        IndoorCrowd narrow=IndoorCrowd.create(corridor,new int[324],new int[][]{{c(9,5)}},c(1,5),c(9,5),c(2,5),ids,c(5,5));
        check(narrow.size()==0&&narrow.route(c(2,5),c(9,5))!=null,"no unsafe crowd in narrow corridor");
        boolean[] square=new boolean[324];for(int y=1;y<=3;y++)for(int x=1;x<=3;x++)square[c(x,y)]=true;
        int[] barrier=new int[324];barrier[c(1,2)]=1;barrier[c(2,2)]=4;
        IndoorCrowd open=IndoorCrowd.create(square,barrier,new int[0][],c(1,1),-1,c(1,2),new int[0],-1);
        check(!open.canStep(c(1,2),c(2,2)),"wall edges respected");
        check(open.route(c(1,2),c(2,2)).length==3,"route around wall");
        check(open.routeToPerson(c(1,2),999)==null,"absent resident cannot be targeted");
        System.out.println("IndoorCrowd: stable roster, priority admission and rollback, reserved waypoints, protected routes and adjacency PASS");
    }
}
