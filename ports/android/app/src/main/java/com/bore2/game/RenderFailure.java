package com.bore2.game;

import java.util.function.Consumer;
import java.util.ArrayList;

/** A permanent renderer failure is dispatched once, without changing process handlers. */
final class RenderFailure {
    private final Consumer<Runnable> dispatch;
    private final Runnable fallback;
    private final Consumer<Throwable> report;
    private volatile boolean failed;
    private Thread protectedThread;
    private final ArrayList<DrawCompletion> pendingDraws=new ArrayList<>();

    private final class DrawCompletion implements Runnable {
        private final Runnable callback;
        private boolean complete;
        DrawCompletion(Runnable callback){this.callback=callback;}
        @Override public void run(){
            synchronized(RenderFailure.this){
                if(complete)return;
                complete=true;pendingDraws.remove(this);
            }
            callback.run();
        }
    }

    RenderFailure(Consumer<Runnable> dispatch,Runnable fallback,Consumer<Throwable> report){
        this.dispatch=dispatch;this.fallback=fallback;this.report=report;
    }
    boolean available(){return !failed;}
    /** SurfaceView must finish its window draw even when EGL exits before a frame. */
    Runnable trackDraw(Runnable callback){
        DrawCompletion completion=new DrawCompletion(callback);
        boolean finishNow;
        synchronized(this){finishNow=failed;if(!finishNow)pendingDraws.add(completion);}
        if(finishNow)completion.run();
        return completion;
    }
    private void finishDraws(){
        while(true){
            DrawCompletion draw;
            synchronized(this){if(pendingDraws.isEmpty())return;draw=pendingDraws.get(0);}
            draw.run();
        }
    }
    void fail(Throwable error){
        synchronized(this){if(failed)return;failed=true;}
        try{report.accept(error);}finally{dispatch.accept(()->{
            try{finishDraws();}finally{fallback.run();}
        });}
    }
    void ready(Runnable callback){
        if(callback!=null&&available())dispatch.accept(()->{if(available())callback.run();});
    }
    synchronized void protectCurrentThread(){
        Thread thread=Thread.currentThread();
        if(thread==protectedThread)return;
        protectedThread=thread;
        Thread.UncaughtExceptionHandler previous=thread.getUncaughtExceptionHandler();
        thread.setUncaughtExceptionHandler((failedThread,error)->{
            if(error instanceof RuntimeException||error instanceof OutOfMemoryError)fail(error);
            else if(previous!=null)previous.uncaughtException(failedThread,error);
        });
    }
}
