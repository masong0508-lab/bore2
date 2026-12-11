package com.bore2.game;

import java.util.Random;
public final class HomeTabletopTest {
    private static int checks,games;
    private static void check(boolean b,String reason){checks++;if(!b)throw new AssertionError(reason);}
    private static boolean win(HomeTabletop g,int mark){
        for(int i=0;i<3;i++){
            if(g.cell(i*3)==mark&&g.cell(i*3+1)==mark&&g.cell(i*3+2)==mark)return true;
            if(g.cell(i)==mark&&g.cell(i+3)==mark&&g.cell(i+6)==mark)return true;
        }
        return g.cell(4)==mark&&((g.cell(0)==mark&&g.cell(8)==mark)||(g.cell(2)==mark&&g.cell(6)==mark));
    }
    private static HomeTabletop replay(long seed,int skill,int[] path,int length){
        HomeTabletop g=new HomeTabletop(seed,skill);
        for(int i=0;i<length;i++)check(g.play(path[i]),"legal replay");
        return g;
    }
    private static void finish(HomeTabletop g,int skill){
        boolean p=win(g,HomeTabletop.PLAYER),o=win(g,HomeTabletop.OPPONENT);
        check(!(p&&o),"one winner");
        if(skill>=3200)check(!p,"optimal opponent cannot lose");
        int result=p?HomeTabletop.WIN:o?HomeTabletop.LOSS:HomeTabletop.DRAW;
        HomeTabletop.Outcome out=g.claim();
        check(out!=null&&out.result()==result,"independent result");
        check(out.skillBonus()==(p?10:o?0:6)&&out.funBonus()==(p?6:o?0:3),"bounded bonus");
        check(g.claim()==null&&!g.play(0),"completed game locked");games++;
    }
    private static void explore(long seed,int skill,int[] path,int length){
        HomeTabletop g=replay(seed,skill,path,length);
        if(g.finished()){finish(g,skill);return;}
        check(g.claim()==null,"no unfinished claim");
        for(int i=0;i<9;i++)if(g.cell(i)==HomeTabletop.EMPTY){
            path[length]=i;explore(seed,skill,path,length+1);
        }
    }
    public static void main(String[] args){
        Random r=new Random(20261211L);
        for(int skill:new int[]{0,1599,1600,3199,3200,4400})for(int seed=0;seed<128;seed++){
            HomeTabletop g=new HomeTabletop(seed,skill),same=new HomeTabletop(seed,skill);
            check(!g.play(-1)&&!g.play(9)&&g.claim()==null,"invalid moves");
            while(!g.finished()){
                int i;do{i=r.nextInt(9);}while(g.cell(i)!=0);
                int[] before=new int[9];for(int k=0;k<9;k++)before[k]=g.cell(k);
                check(g.play(i)&&same.play(i)&&g.cell(i)==1,"player mark accepted");
                int last=g.lastOpponent();
                check(last==-1||(last!=i&&before[last]==0&&g.cell(last)==2),"opponent chooses only a free square");
                for(int k=0;k<9;k++)check(g.cell(k)==same.cell(k)&&g.cell(k)==(k==i?1:k==last?2:before[k]),"stable replay and immutable marks");
                check(!g.play(i),"occupied cell cannot consume turn");
            }
            finish(g,skill);
        }
        for(int skill:new int[]{0,1600,3200})explore(77,skill,new int[5],0);
        System.out.println("HomeTabletop: "+games+" complete games; "+checks+" rules checks PASS");
    }
}
