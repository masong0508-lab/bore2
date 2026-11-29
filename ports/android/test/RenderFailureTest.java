package com.bore2.game;

import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

/** The real GL-thread failure boundary, without an Android runtime. */
public final class RenderFailureTest {
    static void check(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    public static void main(String[] args)throws InterruptedException {
        ConcurrentLinkedQueue<Runnable> ui=new ConcurrentLinkedQueue<>();
        AtomicInteger fallback=new AtomicInteger(),ready=new AtomicInteger(),reports=new AtomicInteger();
        RenderFailure state=new RenderFailure(ui::add,fallback::incrementAndGet,error->reports.incrementAndGet());
        check(state.available(),"new renderer can load");
        state.ready(ready::incrementAndGet);
        ui.remove().run();
        check(ready.get()==1&&fallback.get()==0,"successful readiness delivered on dispatcher");
        state.ready(ready::incrementAndGet);
        state.fail(new IllegalStateException("shader compile failed"));
        check(!state.available()&&fallback.get()==0,"failure disables renderer before UI dispatch");
        state.fail(new IllegalStateException("link failed too"));
        while(!ui.isEmpty())ui.remove().run();
        check(ready.get()==1,"queued success cannot revive failed renderer");
        check(fallback.get()==1&&reports.get()==1,"one fallback and one report for repeated failure");
        state.ready(ready::incrementAndGet);
        check(ui.isEmpty(),"failed renderer does not queue more success work");

        Thread.UncaughtExceptionHandler processHandler=Thread.getDefaultUncaughtExceptionHandler();
        for(boolean allocation:new boolean[]{false,true}){
            ConcurrentLinkedQueue<Runnable> pending=new ConcurrentLinkedQueue<>();
            AtomicInteger restored=new AtomicInteger(),previous=new AtomicInteger();
            AtomicReference<Throwable> cause=new AtomicReference<>();
            RenderFailure boundary=new RenderFailure(pending::add,restored::incrementAndGet,cause::set);
            Thread worker=new Thread(()->{
                boundary.protectCurrentThread();boundary.protectCurrentThread();
                if(allocation)throw new OutOfMemoryError("GL staging allocation");
                throw new IllegalArgumentException("No GLES2 depth config");
            });
            worker.setUncaughtExceptionHandler((thread,error)->previous.incrementAndGet());
            worker.start();worker.join();
            check(!boundary.available()&&cause.get()!=null,"GL setup exception captured");
            check(previous.get()==0&&restored.get()==0,"only GL thread is handled; fallback waits for UI");
            check(pending.size()==1,"one UI callback after thread exits");pending.remove().run();
            check(restored.get()==1,"map fallback delivered after GL thread failure");
        }
        AtomicInteger unexpected=new AtomicInteger();
        RenderFailure strict=new RenderFailure(Runnable::run,()->{throw new AssertionError("unexpected fallback");},error->{});
        Thread fatal=new Thread(()->{strict.protectCurrentThread();throw new AssertionError("not a renderer setup exception");});
        fatal.setUncaughtExceptionHandler((thread,error)->unexpected.incrementAndGet());
        fatal.start();fatal.join();
        check(unexpected.get()==1&&strict.available(),"unrelated fatal errors retain their existing handler");
        check(Thread.getDefaultUncaughtExceptionHandler()==processHandler,"process handler remains unchanged");
        System.out.println("Renderer failure: one UI fallback, stale-ready suppression, GL-thread isolation and errors PASS");
    }
}
