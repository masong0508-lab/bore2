package com.bore2.game;

import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.opengl.GLES20;
import android.opengl.GLUtils;
import java.io.IOException;
import java.io.InputStream;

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
}
