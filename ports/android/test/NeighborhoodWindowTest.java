package com.bore2.game;

import java.io.BufferedInputStream;
import java.io.DataInputStream;
import java.nio.file.Files;
import java.nio.file.Path;

public final class NeighborhoodWindowTest {
    private static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    private static void policy(){
        // Literal world-edge and interior fixtures. Map zoom must not move
        // the 3x3 walking window or its matching 3D origin.
        int[][] fixtures={{0,1},{1,1},{2,2},{3,3},{4,4},{7,7},{8,8},{15,15},{16,16},
            {512,512},{1007,1007},{1008,1008},{1015,1015},{1016,1016},{1019,1019},
            {1020,1020},{1021,1021},{1022,1022},{1023,1022}};
        for(int radius:new int[]{4,6,8,10,12,14,16})for(int[] f:fixtures){
            int view=NeighborhoodWindow.mapCenter(f[0],radius);
            int center=NeighborhoodWindow.sceneCenter(view,f[0],true);
            check(center==f[1],"walking scene follows map-radius clamp: block="+f[0]+" radius="+radius+" origin="+center+" expected="+f[1]);
            check(NeighborhoodWindow.walkCenter(f[0])==f[1],"path and scene centers disagree");
            check(NeighborhoodWindow.sceneCenter(view,f[0],false)==view,"overview must retain its map center");
            for(int tile=(f[1]-1)*18;tile<(f[1]+2)*18;tile++){
                float local=tile-center*18-8.5f;
                check(SceneCoverage.canFollow(local,local),"accepted walking tile leaves stable follow envelope");
            }
        }
        check(NeighborhoodWindow.mapCenter(0,16)==16&&NeighborhoodWindow.mapCenter(1023,16)==1007,
            "the existing 33x33 map remains inside world bounds");
    }
    private static void nativeFixtures(Path path)throws Exception{
        int routes=0,steps=0;
        try(DataInputStream in=new DataInputStream(new BufferedInputStream(Files.newInputStream(path)))){
            check(in.readInt()==0x42454447,"native fixture header");
            int cases=in.readInt();check(cases==16,"all four edges and corners in both world generations");
            for(int c=0;c<cases;c++){
                int generation=in.readInt(),lifeX=in.readInt(),lifeY=in.readInt(),cx=in.readInt(),cy=in.readInt();
                check(generation==8||generation==9,"fixture generation");
                int[] mask=new int[OutdoorPath.N],heights=new int[OutdoorPath.N];
                for(int i=0;i<mask.length;i++)mask[i]=in.readInt();
                for(int i=0;i<heights.length;i++)heights[i]=in.readInt();
                int n=in.readInt();check(n>0&&n<=400000*6&&n%18==0,"bounded native triangle data");
                float[] mesh=new float[n];for(int i=0;i<n;i++)mesh[i]=in.readFloat();
                GroundIndex ground=GroundIndex.build(mesh);check(ground!=null,"native scene ground index");
                OutdoorPath walking=OutdoorPath.create((cx-1)*18,(cy-1)*18,mask,heights);
                check(walking!=null,"native boundary walking grid");
                int start=OutdoorPath.pack(lifeX*18+2,lifeY*18+2);
                check(walking.open(start),"actual saved tile remains usable without relocating life coordinates");
                for(int radius:new int[]{4,8,16}){
                    int sx=NeighborhoodWindow.sceneCenter(NeighborhoodWindow.mapCenter(lifeX,radius),lifeX,true);
                    int sy=NeighborhoodWindow.sceneCenter(NeighborhoodWindow.mapCenter(lifeY,radius),lifeY,true);
                    check(sx==cx&&sy==cy,"application scene origin must match native fixture origin");
                }
                for(int y:new int[]{0,53})for(int x:new int[]{0,53}){
                    int goal=OutdoorPath.pack((cx-1)*18+x,(cy-1)*18+y);
                    int[] route=walking.route(start,goal);check(route!=null,"native ground must retain full boundary route");
                    int previous=start;routes++;
                    for(int next:route){
                        check(walking.canStep(previous,next),"native route step remains valid");
                        int tx=OutdoorPath.x(next),ty=OutdoorPath.y(next),at=(ty-(cy-1)*18)*54+tx-(cx-1)*18;
                        float px=tx-cx*18-8.5f,pz=ty-cy*18-8.5f;
                        check(SceneCoverage.canFollow(px,pz),"native route leaves fixed follow envelope");
                        check(Math.abs(ground.height(px,pz)-heights[at]/256f)<.003f,"renderer ground differs from native walking height");
                        check(OutdoorPath.valid(tx,ty),"route leaves finite world");
                        previous=next;steps++;
                    }
                    check(previous==goal,"route reaches exact world tile");
                }
            }
            check(in.read()==-1,"complete native fixture consumed");
        }
        System.out.println("Neighborhood boundaries: "+routes+" native routes / "+steps+" steps retain world tiles, terrain heights and stable follow coverage PASS");
    }
    public static void main(String[] args)throws Exception{
        policy();
        check(args.length==1,"provide the production native boundary fixture");
        nativeFixtures(Path.of(args[0]));
        System.out.println("Map radius, walking origin and overview separation PASS");
    }
}
