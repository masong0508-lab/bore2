package com.bore2.game;

public final class HomePuzzleTest {
    private static int checks;
    private static void check(boolean value,String reason){checks++;if(!value)throw new AssertionError(reason);}
    private static int independentFlip(int cell){
        int mask=0;
        for(int i=0;i<9;i++)if(Math.abs(i%3-cell%3)+Math.abs(i/3-cell/3)<=1)mask|=1<<i;
        return mask;
    }
    public static void main(String[] args){
        for(int cell=0;cell<9;cell++)check(HomePuzzle.flip(cell)==independentFlip(cell),"cardinal flips");
        check(HomePuzzle.flip(-1)==0&&HomePuzzle.flip(9)==0,"invalid tile");
        for(int mask=0;mask<512;mask++){
            int expected=0;
            for(int i=0;i<9;i++)if((mask&(1<<i))!=0)expected^=independentFlip(i);
            check(HomePuzzle.apply(0,mask)==expected,"independent board oracle");
            int solution=HomePuzzle.solution(expected);
            check(solution>=0&&HomePuzzle.apply(expected,solution)==0,"solvable board");
            check(Integer.bitCount(solution)<=Integer.bitCount(mask),"minimum moves");
        }
        for(int level:new int[]{0,1600,3200,4400})for(int seed=0;seed<256;seed++){
            HomePuzzle p=new HomePuzzle(seed,level);
            check(p.board()==new HomePuzzle(seed,level).board(),"stable seed");
            check(!p.solved()&&!p.finished()&&p.claim()==null,"no premature reward");
            check(!p.press(-1)&&!p.press(9)&&p.moves()==0,"invalid move ignored");
            int solution=HomePuzzle.solution(p.board());
            check(Integer.bitCount(solution)<=5,"generated puzzle solvable within limit");
            if((seed&1)==0){
                int board=p.board(),hint=p.hint();
                check(hint>=0&&(solution&(1<<hint))!=0&&p.board()==board&&p.moves()==0,"hint points to a valid solution without moving");
                check(!p.canHint()&&p.hint()==-1,"one hint per round");
            }
            for(int i=0;i<9;i++)if((solution&(1<<i))!=0)check(p.press(i),"solution step");
            check(p.solved()&&p.finished()&&!p.press(0),"solved board locked");
            HomePuzzle.Outcome outcome=p.claim();
            check(outcome!=null&&outcome.solved()&&outcome.moves()==Integer.bitCount(solution),"completion");
            check(outcome.skillBonus()==((seed&1)==0?8:12)&&outcome.funBonus()==6,"bounded success reward");
            check(p.claim()==null,"exactly one reward");
        }
        HomePuzzle loss=new HomePuzzle(0,0);
        int cell=0;
        while((loss.board()^HomePuzzle.flip(cell))==0)cell++;
        for(int i=0;i<HomePuzzle.MOVE_LIMIT;i++)check(loss.press(cell),"unsolved move");
        HomePuzzle.Outcome result=loss.claim();
        check(loss.finished()&&!loss.solved()&&!loss.press(cell)&&result!=null&&!result.solved(),"move limit");
        check(result.skillBonus()==0&&result.funBonus()==0&&loss.claim()==null,"failed round grants no bonus");
        System.out.println("HomePuzzle: "+checks+" checks PASS");
    }
}
