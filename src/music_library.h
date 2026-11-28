#pragma once
#define MUSIC_CLASSIC_COUNT 52
#define MUSIC_ARCHIVE_END 126
#define MUSIC_IMPORT_MAX 127
static inline int music_library_size(int bank,int archive){
    if(bank<=0)return 0;
    if(bank>MUSIC_IMPORT_MAX)bank=MUSIC_IMPORT_MAX;
    if(archive)return bank>MUSIC_CLASSIC_COUNT?(bank<MUSIC_ARCHIVE_END?bank:MUSIC_ARCHIVE_END)-MUSIC_CLASSIC_COUNT:0;
    return bank<MUSIC_CLASSIC_COUNT?bank:MUSIC_CLASSIC_COUNT+(bank>MUSIC_ARCHIVE_END?bank-MUSIC_ARCHIVE_END:0);
}
static inline int music_library_index(int bank,int archive,int index){
    if(index<0||index>=music_library_size(bank,archive))return -1;
    return archive?index+MUSIC_CLASSIC_COUNT:index<MUSIC_CLASSIC_COUNT?index:index+MUSIC_ARCHIVE_END-MUSIC_CLASSIC_COUNT;
}
static inline int music_library_position(int bank,int archive,int id){
    if(id<0||id>=bank)return -1;
    int i=archive?id-MUSIC_CLASSIC_COUNT:id<MUSIC_CLASSIC_COUNT?id:id>=MUSIC_ARCHIVE_END?id-MUSIC_ARCHIVE_END+MUSIC_CLASSIC_COUNT:-1;
    return music_library_index(bank,archive,i)==id?i:-1;
}
static inline int music_library_skip(int bank,int archive,int current,int direction){
    int n=music_library_size(bank,archive);
    if(!n)return -1;
    int i=music_library_position(bank,archive,current);
    return music_library_index(bank,archive,i<0?(direction<0?n-1:0):(i+n+(direction<0?-1:1))%n);
}
static inline int music_classic_playing(int bank,int current){
    int n=music_library_size(bank,0);
    int i=music_library_position(bank,0,current);
    return n==1?i==0:i>0;
}
static inline int music_classic_next(int bank,int current,int shuffle,unsigned entropy){
    int n=music_library_size(bank,0);
    if(n<=1)return n?0:-1;
    int i=music_library_position(bank,0,current);
    if(!shuffle)return music_library_index(bank,0,i>=1&&i<n-1?i+1:1);
    int next=1+(int)(entropy%(unsigned)(n-1));
    if(next==i&&n>2)next=next<n-1?next+1:1;
    return music_library_index(bank,0,next);
}
