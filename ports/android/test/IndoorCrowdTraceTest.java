package com.bore2.game;

/** Deterministic production-navigation trace recorded against main 38e18ac. */
public final class IndoorCrowdTraceTest {
    private static long trace=0xcbf29ce484222325L;
    private static int moves,checks;
    private static int c(int x,int y){return y*18+x;}
    private static void check(boolean value,String reason){checks++;if(!value)throw new AssertionError(reason);}
    private static void record(int value){trace=(trace^value)*0x100000001b3L;}
    private static void record(int[] route){record(route==null?-1:route.length);if(route!=null)for(int cell:route)record(cell);}
    static final class Room {
        final IndoorCrowd crowd;
        final int entry=c(2,2),stairs=c(11,2);
        int player=c(3,3);
        final int[][] stations={{c(10,5),c(11,5)},{c(4,5),c(4,6)}};
        final int[][][] goals;
        Room(){this(4);}
        Room(int residents){
            int[][][] choices={
                {{c(10,5)},{c(4,5)},{c(3,7)},{c(10,7)}},
                {{c(4,5)},{c(10,5)},{c(10,7)},{c(3,7)}},
                {{c(10,5),c(11,5)},{c(4,5),c(4,6)},{c(10,7)},{c(3,7)}},
                {{c(2,2),-1,324},{c(10,7)},{c(4,5)},{c(11,2)}}
            };
            residents=Math.max(1,Math.min(4,residents));goals=new int[choices.length][][];
            for(int i=0;i<choices.length;i++)goals[i]=java.util.Arrays.copyOf(choices[i],residents);
            boolean[] floor=new boolean[324];int[] walls=new int[324];
            for(int y=2;y<=8;y++)for(int x=2;x<=11;x++)floor[c(x,y)]=true;
            for(int y=3;y<=7;y++){walls[c(6,y)]|=1;walls[c(7,y)]|=4;}
            crowd=IndoorCrowd.create(floor,walls,stations,entry,stairs,player,java.util.Arrays.copyOf(new int[]{1,2,3,4},residents),c(5,4));
        }
        IndoorCrowd.Step step(int tick){return crowd.advanceToward(player,entry,stairs,stations,goals[(tick/40)%goals.length],tick);}
    }
    public static void main(String[] args){
        Room room=new Room();IndoorCrowd crowd=room.crowd;
        check(crowd.size()==4,"four bounded residents");
        int[] retained=crowd.route(room.player,room.stairs),copy=retained.clone();
        for(int tick=0;tick<2400;tick++){
            IndoorCrowd.Step step=room.step(tick);
            if(step!=null){moves++;record(step.index);record(step.from);record(step.to);}else record(-1);
            record(room.player);
            for(int i=0;i<crowd.size();i++){
                record(crowd.id(i));record(crowd.cell(i));
                check(crowd.cell(i)!=room.entry&&crowd.cell(i)!=room.stairs&&crowd.cell(i)!=room.player,"reserved cells remain clear");
                int[] approach=crowd.routeToPerson(room.player,crowd.id(i));
                check(approach!=null,"every resident remains approachable");record(approach);
            }
            for(int[] goals:room.stations){int[] route=crowd.routeToAny(room.player,goals);check(route!=null,"every furnishing accessible");record(route);}
            int[] exit=crowd.route(room.player,room.entry),up=crowd.route(room.player,room.stairs);
            check(exit!=null&&up!=null,"entry and stairs remain accessible");record(exit);record(up);
            if(tick%11==0){int[] route=tick%22==0?exit:up;if(route.length>0)room.player=route[0];}
            check(java.util.Arrays.equals(retained,copy),"later search never changes a caller-owned route");
            check(crowd.route(-1,room.entry)==null&&crowd.route(324,room.entry)==null,"invalid start does not reuse earlier search");
        }
        int[] same=crowd.routeToAny(room.player,new int[]{-1,room.player,324,room.stairs});
        check(same!=null&&same.length==0,"current tile is the shortest valid goal");record(same);
        check(crowd.routeToAny(room.player,new int[]{-1,324})==null,"invalid goals produce no route");
        // A single usable standing tile must remain available to the player;
        // repeated failed safety searches must not corrupt later goal searches.
        boolean[] floor=new boolean[324];for(int y=2;y<=8;y++)for(int x=2;x<=11;x++)floor[c(x,y)]=true;
        int player=c(3,3),entry=c(2,2),stairs=c(11,2),target=c(10,5);
        int[][] stations={{target}};
        IndoorCrowd scarce=IndoorCrowd.create(floor,new int[324],stations,entry,stairs,player,new int[]{42,55},c(10,4));
        for(int tick=0;tick<160;tick++){
            IndoorCrowd.Step step=scarce.advanceToward(player,entry,stairs,stations,new int[][]{{target},{c(3,7)}},tick);
            if(step!=null){moves++;record(step.index);record(step.from);record(step.to);}else record(-1);
            for(int i=0;i<scarce.size();i++)record(scarce.cell(i));
            check(scarce.clear(target)&&scarce.route(player,target)!=null,"last station tile is never consumed");
        }
        Room single=new Room(1);int singleMoves=0;
        for(int tick=0;tick<800;tick++){
            IndoorCrowd.Step step=single.step(tick);
            if(step!=null){moves++;singleMoves++;record(step.index);record(step.from);record(step.to);}else record(-1);
            record(single.crowd.cell(0));
            check(single.crowd.route(single.player,single.entry)!=null&&single.crowd.route(single.player,single.stairs)!=null,"single roommate keeps every exit accessible");
        }
        check(singleMoves>100,"single roommate repeatedly reaches changing goals");
        String checksum=Long.toHexString(trace);
        check(moves==171,"exact baseline count of committed moves");
        check(trace==0x94d26858ac9d5209L,"exact baseline routes, positions and move sequence");
        System.out.println("IndoorCrowdTrace: moves="+moves+" checks="+checks+" checksum="+checksum);
    }
}
