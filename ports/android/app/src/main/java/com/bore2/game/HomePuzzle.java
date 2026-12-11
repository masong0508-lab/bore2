package com.bore2.game;

/** A self-contained nine-tile puzzle; only a finished round can be claimed. */
final class HomePuzzle {
    static final int SIDE=3,CELLS=9,MOVE_LIMIT=7;
    private static final int ALL=(1<<CELLS)-1;
    private int mask,moves;
    private boolean hinted,claimed;

    HomePuzzle(long seed,int logic){
        java.util.Random random=new java.util.Random(seed);
        int count=3+Math.max(0,Math.min(2,logic/1600));
        int pressed=0;
        while(Integer.bitCount(pressed)<count)pressed|=1<<random.nextInt(CELLS);
        mask=apply(0,pressed);
        if(mask==0)mask=flip(4);
    }
    static int flip(int cell){
        if(cell<0||cell>=CELLS)return 0;
        int x=cell%SIDE,y=cell/SIDE,mask=1<<cell;
        if(x>0)mask|=1<<(cell-1);
        if(x<SIDE-1)mask|=1<<(cell+1);
        if(y>0)mask|=1<<(cell-SIDE);
        if(y<SIDE-1)mask|=1<<(cell+SIDE);
        return mask;
    }
    static int apply(int board,int pressed){
        for(int i=0;i<CELLS;i++)if((pressed&(1<<i))!=0)board^=flip(i);
        return board&ALL;
    }
    static int solution(int board){
        if(board<0||board>ALL)return -1;
        int best=-1,count=CELLS+1;
        for(int i=0;i<=ALL;i++)if(Integer.bitCount(i)<count&&apply(board,i)==0){
            best=i;count=Integer.bitCount(i);
        }
        return best;
    }
    int board(){return mask;}
    int moves(){return moves;}
    boolean solved(){return mask==0;}
    boolean finished(){return solved()||moves>=MOVE_LIMIT;}
    boolean press(int cell){
        if(finished()||cell<0||cell>=CELLS)return false;
        mask^=flip(cell);moves++;return true;
    }
    int hint(){
        if(finished()||hinted)return -1;
        int answer=solution(mask);
        if(answer<=0)return -1;
        hinted=true;return Integer.numberOfTrailingZeros(answer);
    }
    boolean canHint(){return !finished()&&!hinted;}
    record Outcome(boolean solved,int moves,boolean hinted){
        int skillBonus(){return solved?(hinted?8:12):0;}
        int funBonus(){return solved?6:0;}
    }
    Outcome claim(){
        if(!finished()||claimed)return null;
        claimed=true;return new Outcome(solved(),moves,hinted);
    }
}
