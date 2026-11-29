package com.bore2.game;

import java.util.function.Consumer;

/** A permanent renderer failure is dispatched once, without changing process handlers. */
final class RenderFailure {
    private final Consumer<Runnable> dispatch;
    private final Runnable fallback;
    private final Consumer<Throwable> report;
    private volatile boolean failed;
    private Thread protectedThread;

    RenderFailure(Consumer<Runnable> dispatch,Runnable fallback,Consumer<Throwable> report){
        this.dispatch=dispatch;this.fallback=fallback;this.report=report;
    }
    boolean available(){return !failed;}
    void fail(Throwable error){
        synchronized(this){if(failed)return;failed=true;}
        try{report.accept(error);}finally{dispatch.accept(fallback);}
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
