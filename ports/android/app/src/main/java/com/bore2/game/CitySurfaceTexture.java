package com.bore2.game;

import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.opengl.GLES20;
import android.opengl.GLUtils;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;

/** One mipmapped, repeating image. Its independent channels hold slate,
 * standing-seam metal, brick and lap siding, in that order. */
final class CitySurfaceTexture {
    static int load(AssetManager assets){
        BitmapFactory.Options options=new BitmapFactory.Options();
        options.inPreferredConfig=Bitmap.Config.ARGB_8888;
        options.inScaled=false;
        options.inPremultiplied=false; // alpha stores siding, not transparency
        try(InputStream in=assets.open("city_surfaces.png")){
            Bitmap image=BitmapFactory.decodeStream(in,null,options);
            if(image==null)throw new IllegalStateException("City materials could not be decoded");
            int[] id=new int[1];
            try{
                GLES20.glGenTextures(1,id,0);
                GLES20.glBindTexture(GLES20.GL_TEXTURE_2D,id[0]);
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_WRAP_S,GLES20.GL_REPEAT);
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_WRAP_T,GLES20.GL_REPEAT);
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_MAG_FILTER,GLES20.GL_LINEAR);
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_MIN_FILTER,GLES20.GL_LINEAR_MIPMAP_LINEAR);
                GLUtils.texImage2D(GLES20.GL_TEXTURE_2D,0,image,0);
                GLES20.glGenerateMipmap(GLES20.GL_TEXTURE_2D);
                if(id[0]==0||GLES20.glGetError()!=GLES20.GL_NO_ERROR)
                    throw new IllegalStateException("City material upload failed");
                return id[0];
            }catch(RuntimeException|OutOfMemoryError error){
                GLES20.glDeleteTextures(1,id,0);throw error;
            }finally{image.recycle();}
        }catch(IOException error){throw new IllegalStateException("City material asset unavailable",error);}
    }

    // Four independent, tileable channels. In world space the repeat covers
    // six tiles: three full repeats per block, even across a streamed rebase.
    static ByteBuffer groundPixels(){
        int size=128;
        ByteBuffer pixels=ByteBuffer.allocateDirect(size*size*4);
        int seed=73;
        for(int y=0;y<size;y++)for(int x=0;x<size;x++){
            seed=1664525*seed+1013904223;
            int grain=(seed>>>24)-128;
            double a=x*(Math.PI*2/size),b=y*(Math.PI*2/size);
            double tuft=Math.sin(3*a+b)*Math.sin(2*b-a)+.6*Math.sin(6*b+5*a);
            int lawn=128+(int)(27*tuft)+grain/3;
            int road=128+grain/5+(int)(7*Math.sin(b*4-a)*Math.cos(a*2));
            int u=x%16,v=y%16;
            int paving=128+grain/12+((u==0||v==0)?-51:(u==1||v==1)?19:0);
            double wave=Math.sin(9*b+1.5*Math.sin(a*3))+.5*Math.sin(15*b-2*a+Math.sin(a*4));
            int water=112+(int)(22*wave+76*Math.max(0.,wave-.65));
            pixels.put((byte)lawn).put((byte)road).put((byte)paving).put((byte)water);
        }
        pixels.flip();
        return pixels;
    }
    static int loadGround(){
        ByteBuffer pixels=groundPixels();
        int[] id=new int[1];
        GLES20.glGenTextures(1,id,0);
        GLES20.glBindTexture(GLES20.GL_TEXTURE_2D,id[0]);
        GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_MAG_FILTER,GLES20.GL_LINEAR);
        GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D,GLES20.GL_TEXTURE_MIN_FILTER,GLES20.GL_LINEAR_MIPMAP_LINEAR);
        GLES20.glTexImage2D(GLES20.GL_TEXTURE_2D,0,GLES20.GL_RGBA,128,128,0,GLES20.GL_RGBA,GLES20.GL_UNSIGNED_BYTE,pixels);
        GLES20.glGenerateMipmap(GLES20.GL_TEXTURE_2D);
        if(id[0]==0||GLES20.glGetError()!=GLES20.GL_NO_ERROR){
            GLES20.glDeleteTextures(1,id,0);
            throw new IllegalStateException("Ground material upload failed");
        }
        return id[0];
    }
}
