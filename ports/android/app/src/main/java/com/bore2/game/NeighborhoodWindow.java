package com.bore2.game;

/** World-block origins for the map, local route and its rendered scene. */
final class NeighborhoodWindow {
    static int mapCenter(int block,int radius){return Math.max(radius,Math.min(1023-radius,block));}
    static int walkCenter(int block){return mapCenter(block,1);}
    static int sceneCenter(int viewed,int player,boolean walking){return walking?walkCenter(player):viewed;}
    private NeighborhoodWindow(){}
}
