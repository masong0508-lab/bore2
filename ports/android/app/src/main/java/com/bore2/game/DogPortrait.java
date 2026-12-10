package com.bore2.game;

import java.util.Arrays;

/** Pixel artwork shared by the shelter, the creator and the small dog view.
 * The source portrait is the handheld version's 32-pixel drawing. Head,
 * ears, eyelids and tail move independently, with both paws planted. */
final class DogPortrait {
    static final int WIDTH=46, HEIGHT=40;
    private static final int X=6, Y=5;
    private static final int INK=0xff1e1726, IVORY=0xffffefd1;
    // Main color, sunlit edge, shadow, ears and ear highlights.
    private static final int[][] FUR={
        {0xffe59b4b,0xffffca73,0xffc06b30,0xff864222,0xffbf692d},
        {0xff879ab3,0xffb9cde1,0xff566882,0xff38445b,0xff53657f},
        {0xfff3d9a0,0xffffedbc,0xffdfb774,0xffa67745,0xffd79f5d},
        {0xffa36733,0xffd98f4f,0xff844726,0xff552c21,0xff844525},
        {0xff444655,0xff686b7c,0xff333241,0xff292633,0xff474757},
        {0xfff2f5f7,0xffffffff,0xffcbd6e5,0xff94a1b4,0xffc9d4dd}
    };
    private static final int[] COLLAR={0xffff464c,0xff358cff,0xff1aca87,0xffffb121,0xffb679ff};
    private static final String[] FACE={
        "................................",
        "................................",
        "................................",
        "................KK..............",
        ".............KKKHHK.............",
        "..........KKKHHHHHKKKK..........",
        "........KKHHHFHHHHHXXXKK........",
        ".......KHHHFFFFFFFFXXXXYK.......",
        "......KHHFFFFFFFFFXXXXXXYK......",
        ".....KHHFFFFFFFFFXXXXXXXXYK.....",
        ".....KHFFFFFFFFFFXXXXXXXXXK.....",
        "....KHHFFHHHFFFFFXXXHHHXXXYK....",
        "....KHFFFFFFFFFFFXXXXXXXXXYK....",
        "....KFFFFKKKFFFFFXXXKKKXXXYK....",
        "....KFFFKWWKKFFFFFXKWWKKXXYK....",
        "....KFFFKWWKKFFMMFXKWWKKXXYK....",
        "....KFFFKKKKKFMMMMXKKKKKXXYK....",
        "...KSFFFKGGKMMMMMMMMKGGKXXYYK...",
        "...KSFFPPMMMMKGGKKMMMMMPPYYSK...",
        "....KSFFMMMMMMKKKKMMMMMMFFSK....",
        ".....KSSMMMMMMMKKMMMMMMMSSK.....",
        "....KSSSMMMKMMKKKKMMKMMMSSSK....",
        ".....KKSSNMMKKTTTTKKMMNSSKK.....",
        ".......KKSSNMMKTTKMMNSSKK.......",
        ".......KDKKSSNKLLKNSSKKDK.......",
        ".......KDCCKKKKKKKKKKCCDK.......",
        "......KFSKDCCCKAAKCCCDKSFK......",
        ".....KHFFFKKKKAOAAKKKKFFFSK.....",
        ".....KHFFSFFNKAAAAKNFFSFFSK.....",
        "....KMMMNKSFFMKKKKMFFSKNMMMK....",
        "....KNMNNKNSSMMMMMMSSNKNNMNK....",
        ".....KKKKKKKKKKKKKKKKKKKKKK....."
    };
    // Left ear, mirrored for the right. A dot leaves the face visible.
    private static final String[][] EARS={
        { // Corgi
            "", "", ".KKKK", "KEEEEK", "KDIDDEK", "KDIIPDEK",
            "KDIIPPEEK", "KDIIIPDDDK", ".KDIIIDDK", ".KDIIDDK",
            "..KDIDK", "..KDDK", "...KK"
        },{ // Husky
            "", ".....KK", "....KEEK", "...KEDEK", "...KDIIDEK", "...KDIIPDEK",
            "...KDIIMPDEK", "...KDIIMMMDK", "...KDIIMMDK", "...KDIMDDK",
            "....KDDK", "....KK"
        },{ // Bulldog
            "", "", "", "", "", "", "", "....KKKKK", "..KKEEEEEK",
            ".KEEEDDDDDK", "KEDDDDIIDK", "KDDDDIIDK", ".KDDDDDK",
            "..KDDDK", "...KKK"
        },{ // Shepherd
            "...KK", "...KEK", "..KDEEK", "..KDIEK", "..KDIPEK", "..KDIPEK",
            "..KDIIPDK", "..KDIIPDK", "..KDIIDDK", "..KDIIDK", "...KDDK", "...KK"
        },{ // Dachshund
            "", "", "", "", "", "", "", "", ".....KKKK", "....KEEEDK",
            "...KEEDDDK", "..KEEDDDK", ".KEEDDDKS", ".KEDDDDK", "KEDDDDK",
            "KEDDDDK", "KEDDDDK", "KEDDDDK", "KEDDDDK", "KDDDDDK",
            "KDDDDDK", ".KDDDDK", ".KDDDK", "..KKK"
        },{ // Terrier
            "", "", "", "", ".....KKKK", "....KEEEEK", "..KKEEEDDDK",
            ".KDEEEEDDK", ".KDEEDDDK", "..KDDDDK", "..KDDDK", "...KDK", "....K"
        }
    };
    private static final int[] WAG={0,2,3,2,0,-2,-3,-2};
    private static final int[] TEMPO={90,145,225,115};
    final int[] pixels=new int[WIDTH*HEIGHT];

    /** Rendering does not consume game time, change needs or allocate a frame. */
    void render(int breed,int coat,int collar,int trait,int food,int happiness,long millis){
        Arrays.fill(pixels,0);
        int[] fur=FUR[coat];
        boolean sad=food<=20||happiness<25;
        int step=(int)(millis/(sad?245:TEMPO[trait])%8);
        boolean blink=(millis+600)%3500<(trait==2?410:155);
        int lift=!sad&&(step==1||step==2)?1:0;
        tail(fur,sad?0:WAG[step],sad);
        for(int y=24;y<32;y++)for(int x=0;x<32;x++){
            char ch=FACE[y].charAt(x);
            if(ch!='.')dot(X+x,Y+y,paint(ch,fur,breed,collar));
        }
        for(int y=3;y<25;y++)for(int x=0;x<32;x++){
            char ch=FACE[y].charAt(x);
            int edge=Math.min(x,31-x);
            if(ch=='.')continue;
            if(ch=='X')ch=breed==5?'E':'F';
            if(ch=='Y')ch=breed==5?'D':'S';
            if(breed==0&&edge>=14&&y>=6&&y<=16)ch='M'; // blaze
            if(breed==1&&y>=10&&y<=18&&edge>=7&&edge<=16-Math.max(0,14-y)
                    &&(ch=='F'||ch=='H'))ch='M'; // pale mask
            if(breed==2&&y==9&&edge>=12)ch='S';
            if(breed==3&&y>=16&&y<=23&&ch=='M')ch='U'; // dark muzzle
            if((breed==3||breed==4)&&y==11&&ch=='H')ch='B';
            if(breed==4&&y>=17&&ch=='M')ch='B';
            if(blink&&edge>=8&&edge<=12&&y>=13&&y<=17){
                if(y==(edge==8||edge==12?15:16))ch='K';
                else if(ch=='W'||ch=='K'||ch=='G')ch=breed==1?'M':breed==5&&x>16?'E':'F';
            }
            if(sad&&y>=21&&edge>=11){
                ch=y==21&&edge>=13?'K':y==22&&edge==12?'K':y==24?'K':'M';
            }
            if(!sad&&breed==2&&y==22&&edge==12)ch='W';
            dot(X+x,Y+y-lift,paint(ch,fur,breed,collar));
        }
        if(breed==2||breed==5){
            // Broader jowls on the bulldog, small tufts on the terrier.
            for(int side=-1;side<=1;side+=2){
                int cheek=X+(side<0?4:27);
                for(int y=19;y<23;y++){
                    int w=breed==2?2:(y%2);
                    for(int k=0;k<=w;k++)dot(cheek+side*k,Y+y-lift,k==w?INK:fur[2]);
                }
            }
        }
        for(int side=0;side<2;side++){
            String[] ear=EARS[breed==5&&side==1?3:breed];
            int twitch=!sad&&step==6&&side==0?1:0;
            for(int row=0;row<ear.length;row++)for(int col=0;col<ear[row].length();col++){
                char ch=ear[row].charAt(col);
                if(ch!='.')dot(X+(side==0?col:31-col),Y+row-2-lift-twitch,paint(ch,fur,breed,collar));
            }
        }
    }

    private static int paint(char ch,int[] fur,int breed,int collar){
        switch(ch){
            case 'F': return fur[0];
            case 'H': return fur[1];
            case 'S': return fur[2];
            case 'D': return fur[3];
            case 'E': return fur[4];
            case 'I': return 0xffcd6465;
            case 'P': return 0xffff9b88;
            case 'M': return IVORY;
            case 'B': return 0xffefa856;
            case 'U': return 0xff534450;
            case 'N': return 0xffdbaf82;
            case 'W': return 0xffffffff;
            case 'G': return breed==1?0xff69c8ec:0xff625972;
            case 'T': return 0xffde3152;
            case 'L': return 0xffff7e86;
            case 'C': return COLLAR[collar];
            case 'A': return 0xffffc642;
            case 'O': return 0xffffffe2;
            default: return INK;
        }
    }

    private void dot(int x,int y,int color){pixels[y*WIDTH+x]=color;}

    private void tail(int[] fur,int wag,boolean sad){
        // Trace the same curve twice, first its outline and then the fur.
        for(int radius=3;radius>=2;radius--)for(int i=0;i<=10;i++){
            int x=X+22+i+wag*i*i/100;
            int y=Y+29-(sad?0:i*i/12);
            int color=radius==3?INK:i>7?IVORY:fur[2];
            for(int dy=-radius;dy<=radius;dy++)for(int dx=-radius;dx<=radius;dx++){
                if(dx*dx+dy*dy<=radius*radius)dot(x+dx,y+dy,color);
            }
        }
    }
}
