package com.bore2.game;

import android.graphics.Canvas;
import android.graphics.Paint;

/** Reusable drawing surface for the same dog at home and in the creator. */
final class DogSprite {
    private final Paint pixels=new Paint(0);
    private final DogPortrait art=new DogPortrait();
    void draw(Canvas c,FamilyDog dog,float cx,float cy,float scale,long millis){
        art.render(dog.breed,dog.coat,dog.collar,dog.trait,dog.food,dog.happiness,
                millis);
        // Integer edges keep the sprite crisp even at fractional display densities.
        float left=cx-DogPortrait.WIDTH*scale*.5f,top=cy-DogPortrait.HEIGHT*scale*.5f;
        for(int y=0;y<DogPortrait.HEIGHT;y++){
            int row=y*DogPortrait.WIDTH;
            int y0=Math.round(top+y*scale),y1=Math.round(top+(y+1)*scale);
            for(int x=0;x<DogPortrait.WIDTH;){
                int start=x,color=art.pixels[row+x++];
                while(x<DogPortrait.WIDTH&&art.pixels[row+x]==color)x++;
                if(color==0||y0==y1)continue;
                pixels.setColor(color);
                c.drawRect(Math.round(left+start*scale),y0,Math.round(left+x*scale),y1,pixels);
            }
        }
    }
}
