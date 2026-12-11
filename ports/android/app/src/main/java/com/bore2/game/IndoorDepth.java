package com.bore2.game;

/** Small reusable painter queue. Sort by the ground contact, not sprite top. */
final class IndoorDepth {
    private final int[] ids;
    private final float[] x,y,front;
    private int count;
    IndoorDepth(int capacity){ids=new int[capacity];x=new float[capacity];y=new float[capacity];front=new float[capacity];}
    void clear(){count=0;}
    int size(){return count;}
    int id(int i){return ids[i];}
    float x(int i){return x[i];}
    float y(int i){return y[i];}
    void add(int id,float centerX,float centerY,float contactY){
        if(count==ids.length)throw new IllegalStateException("indoor draw queue full");
        int i=count++;
        while(i>0&&(contactY<front[i-1]||(contactY==front[i-1]&&
                (centerX<x[i-1]||(centerX==x[i-1]&&id<ids[i-1]))))){
            ids[i]=ids[i-1];x[i]=x[i-1];y[i]=y[i-1];front[i]=front[i-1];i--;
        }
        ids[i]=id;x[i]=centerX;y[i]=centerY;front[i]=contactY;
    }
}
