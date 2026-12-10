package com.bore2.game;

public final class MusicLibraryTest {
    private static void check(boolean value,String message){if(!value)throw new AssertionError(message);}
    public static void main(String[] args){
        check(MusicLibrary.size(127,false)==53,"public import retained");
        check(MusicLibrary.size(127,true)==74,"entire archive retained");
        check(MusicLibrary.index(127,false,52)==126,"first import keeps ID126");
        check(MusicLibrary.index(127,true,0)==52,"archive starts at52");
        check(MusicLibrary.index(127,true,73)==125,"archive ends at125");
        check(MusicLibrary.skip(127,false,51,1)==126,"public skip reaches import");
        check(MusicLibrary.skip(127,false,126,1)==0,"public skip wraps");
        check(MusicLibrary.skip(127,true,52,-1)==125,"archive previous wraps");
        check(MusicLibrary.skip(127,false,72,1)==0,"wrong-library current resets");
        check(MusicLibrary.index(128,false,52)==126,"Duck & Cover retained");
        check(MusicLibrary.index(128,false,53)==127,"Winner in full catalog");
        check(MusicLibrary.skip(128,false,0,-1)==127,"wrap to Winner");
        check(MusicLibrary.skip(128,false,127,1)==0,"Winner wraps");
        check(MusicLibrary.restore(128,126,false)==126,"old candidate retains Duck");
        check(!MusicLibrary.isWinner(128,126),"Duck clears Winner marker");
        check(MusicLibrary.restore(128,126,MusicLibrary.isWinner(127,126))==127,"normal to candidate");
        check(MusicLibrary.restore(127,127,MusicLibrary.isWinner(128,127))==126,"candidate to normal");
        check(MusicLibrary.restore(127,127,false)==1,"out of range without marker");
        for(int id=0;id<126;id++)check(MusicLibrary.restore(128,id,false)==id,"legacy preference");
        for(int bank=0;bank<=128;bank++)for(boolean archive:new boolean[]{false,true}){
            int size=MusicLibrary.size(bank,archive);
            boolean[] used=new boolean[128];
            for(int i=0;i<size;i++){
                int id=MusicLibrary.index(bank,archive,i);
                check(id>=0&&id<bank&&!used[id],"unique bounded ID");used[id]=true;
                check(MusicLibrary.position(bank,archive,id)==i,"round trip");
            }
            check(MusicLibrary.index(bank,archive,-1)==-1,"negative index");
            check(MusicLibrary.index(bank,archive,size)==-1,"end index");
        }
        check(MusicLibrary.size(-1,false)==0,"empty bank");
        check(MusicLibrary.size(999,false)==54,"bank capacity bound");
        System.out.println("Music library: original IDs, public import, all74 archive tracks and wraparound PASS");
    }
}
