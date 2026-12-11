package com.bore2.game;

/** A complete three-in-a-row game with seeded, skill-scaled opposition. */
final class HomeTabletop {
    static final int EMPTY=0,PLAYER=1,OPPONENT=2,WIN=1,DRAW=0,LOSS=-1;
    private static final int ALL=511;
    private static final int[] LINES={7,56,448,73,146,292,273,84};
    private static final int[] ORDER={4,0,2,6,8,1,3,5,7};
    private final java.util.Random random;
    private final int difficulty;
    private int player,opponent,last=-1;
    private boolean claimed;
    HomeTabletop(long seed,int skill){
        random=new java.util.Random(seed);
        difficulty=Math.min(2,Math.max(0,skill/1600));
    }
    static boolean line(int mask){for(int bits:LINES)if((mask&bits)==bits)return true;return false;}
    int cell(int i){if(i<0||i>=9)return EMPTY;int b=1<<i;return (player&b)!=0?PLAYER:(opponent&b)!=0?OPPONENT:EMPTY;}
    int lastOpponent(){return last;}
    boolean finished(){return line(player)||line(opponent)||(player|opponent)==ALL;}
    private static int winningMove(int own,int other){
        for(int i:ORDER){int bit=1<<i;if(((own|other)&bit)==0&&line(own|bit))return i;}
        return -1;
    }
    private static int evaluate(int player,int opponent,boolean ai){
        if(line(opponent))return 1;
        if(line(player))return -1;
        int empty=ALL^(player|opponent);if(empty==0)return 0;
        int best=ai?-2:2;
        for(int i:ORDER)if((empty&(1<<i))!=0){
            int value=ai?evaluate(player,opponent|(1<<i),false):evaluate(player|(1<<i),opponent,true);
            best=ai?Math.max(best,value):Math.min(best,value);
            if(best==(ai?1:-1))break;
        }
        return best;
    }
    private int choose(){
        int win=winningMove(opponent,player);if(win>=0)return win;
        int block=winningMove(player,opponent);
        if(block>=0&&(difficulty>0||random.nextInt(4)!=0))return block;
        int empty=ALL^(player|opponent);
        if(difficulty==2){
            int best=-2,choice=-1;
            for(int i:ORDER)if((empty&(1<<i))!=0){
                int value=evaluate(player,opponent|(1<<i),false);
                if(value>best){best=value;choice=i;if(best==1)break;}
            }
            return choice;
        }
        if(difficulty==1)for(int i:ORDER)if((empty&(1<<i))!=0)return i;
        int pick=random.nextInt(Integer.bitCount(empty));
        for(int i=0;i<9;i++)if((empty&(1<<i))!=0&&pick--==0)return i;
        throw new IllegalStateException("no legal move");
    }
    boolean play(int i){
        if(i<0||i>=9||finished()||cell(i)!=EMPTY)return false;
        player|=1<<i;last=-1;
        if(!finished()){last=choose();opponent|=1<<last;}
        return true;
    }
    int result(){return line(player)?WIN:line(opponent)?LOSS:DRAW;}
    record Outcome(int result){
        int skillBonus(){return result==WIN?10:result==DRAW?6:0;}
        int funBonus(){return result==WIN?6:result==DRAW?3:0;}
    }
    Outcome claim(){if(!finished()||claimed)return null;claimed=true;return new Outcome(result());}
}
