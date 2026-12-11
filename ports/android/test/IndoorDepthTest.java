package com.bore2.game;

import java.util.ArrayList;
import java.util.Comparator;
import java.util.Random;
public final class IndoorDepthTest {
    private record Item(int id,float x,float y,float front){}
    private static void check(boolean b,String why){if(!b)throw new AssertionError(why);}
    public static void main(String[] args){
        IndoorDepth queue=new IndoorDepth(32);
        queue.add(0,3.5f,5.5f,5.95f); // foreground furniture
        queue.add(9,3.5f,4.9f,5.25f); // player behind furniture
        queue.add(8,3.5f,6.1f,6.45f); // resident in front
        check(queue.id(0)==9&&queue.id(1)==0&&queue.id(2)==8,"world-ground order");
        queue.clear();check(queue.size()==0,"new frame starts empty");
        Random rng=new Random(20261211L);int comparisons=0;
        for(int frame=0;frame<8192;frame++){
            queue.clear();var items=new ArrayList<Item>();
            int count=rng.nextInt(33);
            for(int i=0;i<count;i++){
                float x=rng.nextInt(18*8)/8f,y=rng.nextInt(18*8)/8f,front=y+(i%3)*.125f;
                Item item=new Item(i,x,y,front);items.add(item);queue.add(i,x,y,front);
            }
            items.sort(Comparator.comparingDouble(Item::front).thenComparingDouble(Item::x).thenComparingInt(Item::id));
            check(queue.size()==count,"all items retained");
            for(int i=0;i<count;i++){
                Item a=items.get(i);check(queue.id(i)==a.id&&queue.x(i)==a.x&&queue.y(i)==a.y,"exact painter order and interpolated position");comparisons++;
            }
        }
        System.out.println("IndoorDepth: 8192 frames, "+comparisons+" exact ordered items PASS");
    }
}
