package com.bore2.game;

/** Stable soundtrack IDs, matching src/music_library.h on the console ports. */
final class MusicLibrary {
    private static final int CLASSIC=52,ARCHIVE_END=126,MAX=128;
    // Winner closes both current banks. Untagged ID 126 is the old candidate's Duck & Cover.
    static boolean isWinner(int bank,int id){
        return (bank==127||bank==128)&&id==bank-1;
    }
    static int restore(int bank,int id,boolean winner){
        if(winner&&(id==126||id==127)&&isWinner(bank,bank-1))return bank-1;
        return id>=0&&id<bank?id:bank>1?1:0;
    }
    static int size(int bank,boolean archive){
        bank=Math.max(0,Math.min(MAX,bank));
        return archive?Math.max(0,Math.min(bank,ARCHIVE_END)-CLASSIC):Math.min(bank,CLASSIC)+Math.max(0,bank-ARCHIVE_END);
    }
    static int index(int bank,boolean archive,int position){
        if(position<0||position>=size(bank,archive))return -1;
        return archive?position+CLASSIC:position<CLASSIC?position:position+ARCHIVE_END-CLASSIC;
    }
    static int position(int bank,boolean archive,int id){
        if(id<0||id>=bank)return -1;
        int p=archive?id-CLASSIC:id<CLASSIC?id:id>=ARCHIVE_END?id-ARCHIVE_END+CLASSIC:-1;
        return index(bank,archive,p)==id?p:-1;
    }
    static int skip(int bank,boolean archive,int current,int direction){
        int n=size(bank,archive);if(n==0)return -1;
        int p=position(bank,archive,current);
        return index(bank,archive,p<0?(direction<0?n-1:0):(p+n+(direction<0?-1:1))%n);
    }
    private MusicLibrary(){}
}
