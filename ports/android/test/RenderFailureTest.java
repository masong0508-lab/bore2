package com.bore2.game;

import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.CountDownLatch;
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

        // The framework waits for this callback even if EGL initialization
        // terminates the GL thread before its first frame can be drawn.
        ConcurrentLinkedQueue<Runnable> drawUi=new ConcurrentLinkedQueue<>();
        AtomicInteger finished=new AtomicInteger(),drawFallback=new AtomicInteger();
        RenderFailure draws=new RenderFailure(drawUi::add,()->{
            check(finished.get()==1,"pending window draw finishes before map fallback");
            drawFallback.incrementAndGet();
        },error->{});
        Runnable pendingDraw=draws.trackDraw(()->{
            check(!Thread.holdsLock(draws),"framework completion runs outside failure lock");
            finished.incrementAndGet();
        });
        draws.fail(new IllegalArgumentException("EGL config failed before first draw"));
        check(finished.get()==0,"failed draw waits for UI dispatch");
        drawUi.remove().run();
        check(finished.get()==1&&drawFallback.get()==1,"failed EGL releases first-draw barrier");
        pendingDraw.run();pendingDraw.run();
        check(finished.get()==1,"late framework completion is not delivered twice");
        Runnable lateDraw=draws.trackDraw(finished::incrementAndGet);
        check(finished.get()==2,"draw registered after failure finishes immediately");
        lateDraw.run();
        check(finished.get()==2&&drawUi.isEmpty(),"already-failed draw is completed only once");

        AtomicInteger healthyFinished=new AtomicInteger();
        RenderFailure healthy=new RenderFailure(Runnable::run,()->{},error->{});
        Runnable healthyDraw=healthy.trackDraw(healthyFinished::incrementAndGet);
        healthyDraw.run();healthyDraw.run();
        check(healthyFinished.get()==1&&healthy.available(),"normal framework completion is one-shot");
        healthy.trackDraw(healthyFinished::incrementAndGet);
        healthy.trackDraw(healthyFinished::incrementAndGet);
        healthy.fail(new IllegalStateException("later renderer failure"));
        check(healthyFinished.get()==3,"all pending draws finish without repeating completed draws");

        AtomicInteger surfaceReports=new AtomicInteger(),surfaceFallbacks=new AtomicInteger(),surfaceDraws=new AtomicInteger();
        RenderFailure surfaces=new RenderFailure(Runnable::run,surfaceFallbacks::incrementAndGet,error->surfaceReports.incrementAndGet());
        RenderFailure.FrameDeadline paused=surfaces.awaitFrame(640,480);
        surfaces.cancelFrameDeadline();
        paused.expire(true);
        check(surfaces.available(),"a paused or destroyed surface cannot time out");
        RenderFailure.FrameDeadline hidden=surfaces.awaitFrame(640,480);
        hidden.expire(false);
        hidden.expire(true);
        check(surfaces.available(),"a hidden surface retires its deadline without failing");
        RenderFailure.FrameDeadline readySurface=surfaces.awaitFrame(640,480);
        RenderFailure.FrameDeadline firstDraw=surfaces.frameAtDrawStart(640,480);
        check(firstDraw==readySurface,"the first draw sees its deadline without another GL event");
        firstDraw.completed();
        // Think of the renderer as busy uploading the mesh after the clear:
        // the deadline must be satisfied without another GL event or frame.
        readySurface.expire(true);
        check(surfaces.available(),"the first clear satisfies the deadline even when mesh upload stalls");
        RenderFailure.FrameDeadline oldSurface=surfaces.awaitFrame(640,480);
        RenderFailure.FrameDeadline oldDraw=surfaces.frameAtDrawStart(640,480);
        RenderFailure.FrameDeadline newSurface=surfaces.awaitFrame(480,640);
        check(surfaces.frameAtDrawStart(640,480)==null,"an old viewport cannot consume a resized surface's deadline");
        oldDraw.completed();
        oldSurface.expire(true);
        check(surfaces.available(),"stale surface callbacks cannot fail the current surface");
        // The platform can acknowledge a redraw even when EGL never drew.
        surfaces.trackDraw(surfaceDraws::incrementAndGet).run();
        surfaces.trackDraw(surfaceDraws::incrementAndGet);
        newSurface.expire(true);
        newSurface.expire(true);
        check(!surfaces.available()&&surfaceReports.get()==1&&surfaceFallbacks.get()==1&&surfaceDraws.get()==2,
            "only the current actual frame prevents fallback, and fallback completes pending redraws once");

        // A completed frame may race the UI's failure dispatch. Neither side
        // can claim the same window callback twice or call it under the lock.
        for(int i=0;i<32;i++){
            AtomicInteger raceFinished=new AtomicInteger(),raceFallback=new AtomicInteger();
            AtomicReference<Throwable> raceError=new AtomicReference<>();
            RenderFailure racing=new RenderFailure(Runnable::run,raceFallback::incrementAndGet,error->{});
            Runnable frame=racing.trackDraw(()->{
                check(!Thread.holdsLock(racing),"racing completion is outside failure lock");
                raceFinished.incrementAndGet();
            });
            CountDownLatch start=new CountDownLatch(1);
            Thread renderer=new Thread(()->{try{start.await();frame.run();}catch(Throwable error){raceError.set(error);}});
            Thread failing=new Thread(()->{try{start.await();racing.fail(new IllegalStateException("EGL exit"));frame.run();}catch(Throwable error){raceError.set(error);}});
            renderer.setDaemon(true);failing.setDaemon(true);
            renderer.start();failing.start();start.countDown();renderer.join(2000);failing.join(2000);
            check(!renderer.isAlive()&&!failing.isAlive(),"draw failure race does not deadlock");
            check(raceError.get()==null&&raceFinished.get()==1&&raceFallback.get()==1,"racing draw/failure completes exactly once");
        }

        Thread.UncaughtExceptionHandler processHandler=Thread.getDefaultUncaughtExceptionHandler();
        for(boolean allocation:new boolean[]{false,true}){
            ConcurrentLinkedQueue<Runnable> pending=new ConcurrentLinkedQueue<>();
            AtomicInteger restored=new AtomicInteger(),previous=new AtomicInteger(),windowDraw=new AtomicInteger();
            AtomicReference<Throwable> cause=new AtomicReference<>();
            RenderFailure boundary=new RenderFailure(pending::add,restored::incrementAndGet,cause::set);
            Thread worker=new Thread(()->{
                boundary.protectCurrentThread();boundary.protectCurrentThread();
                boundary.trackDraw(windowDraw::incrementAndGet);
                if(allocation)throw new OutOfMemoryError("GL staging allocation");
                throw new IllegalArgumentException("No GLES2 depth config");
            });
            worker.setUncaughtExceptionHandler((thread,error)->previous.incrementAndGet());
            worker.start();worker.join();
            check(!boundary.available()&&cause.get()!=null,"GL setup exception captured");
            check(previous.get()==0&&restored.get()==0,"only GL thread is handled; fallback waits for UI");
            check(pending.size()==1,"one UI callback after thread exits");pending.remove().run();
            check(restored.get()==1,"map fallback delivered after GL thread failure");
            check(windowDraw.get()==1,"terminated GL thread does not strand window completion");
        }
        AtomicInteger unexpected=new AtomicInteger();
        RenderFailure strict=new RenderFailure(Runnable::run,()->{throw new AssertionError("unexpected fallback");},error->{});
        Thread fatal=new Thread(()->{strict.protectCurrentThread();throw new AssertionError("not a renderer setup exception");});
        fatal.setUncaughtExceptionHandler((thread,error)->unexpected.incrementAndGet());
        fatal.start();fatal.join();
        check(unexpected.get()==1&&strict.available(),"unrelated fatal errors retain their existing handler");
        check(Thread.getDefaultUncaughtExceptionHandler()==processHandler,"process handler remains unchanged");
        System.out.println("Renderer failure: one UI fallback, completed window draws, current first-frame deadlines and GL-thread isolation PASS");
    }
}
