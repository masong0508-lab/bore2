package com.bore2.game;

import java.util.Arrays;

public final class IndoorTransitTest {
    private static final int PLAYER=57;
    private static void check(boolean ok,String what){if(!ok)throw new AssertionError(what);}

    // A dead-end corridor with a player alcove at (3,3). All interior
    // corridor cells are articulation points, so only its ends are safe.
    private static final class Corridor {
        final int[] cells;
        final boolean[] floor=new boolean[324];
        final int[] walls=new int[324];
        Corridor(int... cells){
            this.cells=cells;
            for(int cell:cells)floor[cell]=true;
            floor[PLAYER]=true;
        }
        IndoorCrowd create(int... ids){
            IndoorCrowd crowd=IndoorCrowd.create(floor,walls,new int[0][],PLAYER,-1,PLAYER,ids,cells[0]);
            check(crowd.cell(0)==cells[0],"origin placement");return crowd;
        }
        IndoorCrowd.Step toward(IndoorCrowd crowd,int target,int player,int entry,int stairs,int[][] stations){
            int[][] goals=new int[crowd.size()][];
            goals[0]=new int[]{target};
            return crowd.advanceTowardWithTransit(player,entry,stairs,stations,goals,0);
        }
        void rejected(int target,int player,int entry,int stairs,int[][] stations,int... residents){
            IndoorCrowd crowd=create(residents);
            boolean[] before=new boolean[324];
            for(int i=0;i<324;i++)before[i]=crowd.clear(i);
            check(toward(crowd,target,player,entry,stairs,stations)==null,"must wait");
            for(int i=0;i<324;i++)check(before[i]==crowd.clear(i),"rollback "+i);
            check(crowd.cell(0)==cells[0],"origin restored");
        }
        IndoorCrowd.Step crossing(){
            IndoorCrowd crowd=create(1);
            int last=cells.length-1;
            IndoorCrowd.Step step=toward(crowd,cells[last],PLAYER,PLAYER,-1,new int[0][]);
            check(step!=null&&step.hops()==last&&crowd.cell(0)==cells[last],"first safe landing");
            for(int i=0;i<=last;i++){
                int cell=step.cellAt(i);
                check(cell==cells[i]&&floor[cell]&&cell!=PLAYER,"permitted waypoint");
                if(i>0)check(Math.abs(cell%18-cells[i-1]%18)+Math.abs(cell/18-cells[i-1]/18)==1,"cardinal edge");
                float t=(float)i/last;
                check(step.x(t)==cell%18&&step.y(t)==cell/18&&step.visibleCell(t)==cell,"waypoint geometry");
            }
            for(int i=0;i<324;i++)if(floor[i]&&i!=step.to)check(crowd.route(PLAYER,i)!=null,"reachable clear tile");
            check(crowd.routeToPerson(PLAYER,1)!=null,"reachable resident");
            check(toward(crowd,step.to,PLAYER,PLAYER,-1,new int[0][])==null,"settled");
            check(toward(crowd,step.from,PLAYER,PLAYER,-1,new int[0][])!=null,"return trip");
            for(int i=0;i<=last;i++)check(step.cellAt(i)==cells[i],"previous path remains immutable");
            return step;
        }
    }
    private static void occupiedIntermediate(){
        // Two parallel lanes meet only at the ends. The player stands in
        // the lower lane, leaving a resident-sized obstruction in the upper.
        boolean[] floor=new boolean[324];int[] walls=new int[324];
        for(int i=73;i<=77;i++){floor[i]=floor[i+18]=true;if(i>73&&i<77)walls[i]=2;}
        int[][] none=new int[0][];
        IndoorCrowd crowd=IndoorCrowd.create(floor,walls,none,93,-1,93,new int[]{1,2},73);
        check(crowd.cell(0)==73&&crowd.cell(1)==74,"resident on intermediate tile");
        check(crowd.advanceTowardWithTransit(93,93,-1,none,new int[][]{{77},{74}},0)==null,"cannot pass occupied intermediate");
        check(crowd.cell(0)==73&&crowd.cell(1)==74,"both residents stay put");

        // A furnishing removes an intermediate tile from walkable floor.
        floor[74]=false;
        crowd=IndoorCrowd.create(floor,walls,none,93,-1,93,new int[]{1},73);
        check(crowd.cell(0)==73,"furnished origin");
        check(crowd.advanceTowardWithTransit(93,93,-1,none,new int[][]{{77}},0)==null,"cannot pass furnishing");
    }
    private static void generatedEntry(){
        int[] raw=InteriorPlanTest.shape(3,3,14,14,false);
        raw[1]=8; // Put the generated partition gap at the footprint entrance.
        InteriorPlan plan=InteriorPlan.create(raw,0);
        int player=4*18+4;
        boolean[] floor=new boolean[324];
        for(int i=0;i<floor.length;i++)floor[i]=plan.walkable(i);
        int[][] stations=new int[plan.actionCount()][4];
        for(int slot=0;slot<stations.length;slot++)for(int d=0;d<4;d++){
            int cell=InteriorPlan.neighbor(plan.objects[slot],d);
            stations[slot][d]=plan.canUse(cell,slot)?cell:-1;
        }
        int[][] goals={stations[plan.slotFor(InteriorPlan.KITCHEN)]};
        int start=6*18+5;
        IndoorCrowd crowd=IndoorCrowd.create(floor,plan.walls,stations,plan.entry,-1,player,new int[]{1},start);
        boolean crossed=false;
        for(int tick=0;tick<64;tick++){
            IndoorCrowd.Step step=crowd.advanceTowardWithTransit(player,plan.entry,-1,stations,goals,tick);
            if(step==null)break;
            check(step.to!=plan.entry&&step.hops()<=4,"generated entry stays clear");
            for(int i=1;i<=step.hops();i++){
                check(plan.canStep(step.cellAt(i-1),step.cellAt(i))&&step.cellAt(i)!=player,"generated legal edge");
                crossed|=step.cellAt(i)==plan.entry;
            }
            for(int i=0;i<floor.length;i++)if(crowd.clear(i))check(crowd.route(player,i)!=null,"generated accessible floor");
            for(int[] station:stations)check(crowd.routeToAny(player,station)!=null,"generated accessible station");
            check(crowd.routeToPerson(player,1)!=null,"generated accessible resident");
        }
        check(crossed&&IndoorPose.atGoal(crowd.cell(0),goals[0]),"crossed generated entry and reached kitchen");
    }
    public static void main(String[] args){
        generatedEntry();
        occupiedIntermediate();
        Corridor straight=new Corridor(73,74,75,76,77);
        straight.crossing();
        IndoorCrowd.Step turn=new Corridor(73,74,75,93,111).crossing();
        check(turn.x(-1)==1&&turn.y(2)==6,"clamped endpoints");
        check(turn.facing(.375f)==1&&turn.facing(.5f)==0,"turn facing");
        check(turn.x(.625f)==3&&turn.y(.625f)==4.5f,"piecewise position");
        check(turn.visibleCell(.624f)==75&&turn.visibleCell(.626f)==93,"segment hit-testing");
        int[][] none=new int[0][];
        for(int middle:Arrays.copyOfRange(straight.cells,1,4)){
            straight.rejected(77,middle,PLAYER,-1,none,1);
            IndoorCrowd crossing=straight.create(1);
            IndoorCrowd.Step step=straight.toward(crossing,77,PLAYER,middle,-1,none);
            check(step!=null&&step.to==77&&step.cellAt(middle-73)==middle,"cross clear entry as an intermediate");
            check(crossing.route(PLAYER,middle)!=null,"entry remains reachable");
            straight.rejected(middle,PLAYER,middle,-1,none,1);
            straight.rejected(77,middle,middle,-1,none,1);
            straight.rejected(77,PLAYER,middle,middle,none,1);
            straight.rejected(77,PLAYER,PLAYER,middle,none,1);
        }
        straight.rejected(77,PLAYER,PLAYER,-1,new int[][]{{77}},1);
        straight.rejected(77,PLAYER,PLAYER,-1,none,1,2);
        new Corridor(73,74,75,76,77,78).rejected(78,PLAYER,PLAYER,-1,none,1);
        // Add a second room access via the alcove. An asymmetric wall on
        // the direct corridor edge still forbids passage through that edge.
        Corridor wall=new Corridor(73,74,75,76,77);
        wall.floor[56]=true;wall.walls[75]=1<<2;
        wall.rejected(77,PLAYER,PLAYER,-1,none,1);
        System.out.println("IndoorTransit: straight/turn, four-edge bound, blockers, rollback, path geometry and arrival PASS");
    }
}
