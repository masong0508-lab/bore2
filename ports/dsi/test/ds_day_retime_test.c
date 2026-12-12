#include <assert.h>
#include <stdio.h>
#include "ds_pacing.h"

#include "ds_presentation.h"

static void check_presentation(void) {
    DsStride still = ds_stride(17, 32, 1, 0);
    assert(!still.pose && !still.lift && !still.swing);
    for (int k = 0; k < 32; k++) {
        DsStride s = ds_stride(32 + k, 32, 1, 1);
        DsStride other = ds_stride(32 + k + 16, 32, 1, 1);
        assert(s.pose == k / 4 + 1 && s.swing == -other.swing && s.lift == -other.lift);
        assert(s.pose == ds_stride(32, 32 + k, 0, 1).pose);
        assert(s.pose == ds_stride(32, 32 - k, 2, 1).pose);
        assert(s.pose == ds_stride(32 - k, 32, 3, 1).pose);
        DsStride next = ds_stride(33 + k, 32, 1, 1);
        assert(k < 16 ? next.swing <= s.swing : next.swing >= s.swing);
        assert(k % 16 < 4 ? !s.lift : k < 16 ? s.lift < 0 : s.lift > 0);
    }
    const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
    for(int dir=0;dir<4;dir++)for(int t=-64;t<64;t++){
        int x=t*dx[dir],y=t*dy[dir];
        DsStride a=ds_street_stride(x,y,dir,0);
        DsStride rest=ds_street_stride(x,y,dir,1);
        DsStride next=ds_street_stride(x+dx[dir],y+dy[dir],dir,0);
        DsStride other=ds_street_stride(x+16*dx[dir],y+16*dy[dir],dir,0);
        assert(!rest.pose&&!rest.swing&&!rest.lift);
        assert(a.swing==-other.swing&&a.lift==-other.lift);
        assert(a.swing>=-56&&a.swing<=56&&a.lift>=-42&&a.lift<=42);
        assert(next.swing-a.swing<=10&&next.swing-a.swing>=-10);
        assert(!a.lift||a.lift*(next.swing-a.swing)>0);
        if(t%16==0)assert(!a.lift&&(a.swing==56||a.swing==-56));
    }
    int last = 2 * 256;
    for (int minute = 0; minute <= 1440; minute++) {
        DsSky s = ds_sky(minute, 4, 0), rtc = ds_sky(minute, 0, 1);
        assert(s.from == rtc.from && s.to == rtc.to && s.weight == rtc.weight);
        assert(s.weight >= 0 && s.weight <= 256);
        int level = s.from * (256 - s.weight) + s.to * s.weight;
        assert(level - last >= -5 && level - last <= 5);
        assert(minute < 720 ? level <= last : level >= last);
        if (minute == 720) assert(level == 0);
        if (minute == 1440) assert(level == 512);
        last = level;
        for (int p = 0; p < 4; p++) {
            DsSky fixed = ds_sky(minute, p, 0);
            assert(fixed.from == p && fixed.to == p && !fixed.weight);
        }
    }
}

int main(void) {
    check_presentation();
    const int lengths[] = {6,12,24,48,144,192,384,768};
    unsigned comparisons=0;
    unsigned char save[DS_PACING_SAVE_SIZE];
    assert(DS_DAY_CHOICES==8 && ds_day_minutes(DS_DAY_DEFAULT)==144);
    // Old saves store 240 active ticks per minute on the default setting.
    for(unsigned tick=0;tick<=240;tick++){
        DsPacing loaded;
        unsigned char old_save[12]={'P','C',8,0,1,0,(unsigned char)tick,0,123,0,0,0};
        int size=ds_pacing_restore(&loaded,old_save,sizeof old_save,DS_DAY_DEFAULT);
        if(tick==240) assert(!size && !loaded.ticks && !loaded.minute_ticks);
        else assert(size==12 && loaded.ticks==123 && loaded.minute_ticks==tick*3/2);
        assert(ds_pacing_restore(&loaded,old_save,sizeof old_save,5)==12 && loaded.minute_ticks==tick);
    }
    for(int from=0;from<8;from++){
        unsigned old=(unsigned)ds_day_ticks(from);
        assert(ds_day_minutes(from)==lengths[from]);
        assert(old*1440u==60u*60u*(unsigned)lengths[from]);
        for(int to=0;to<8;to++){
            unsigned per=(unsigned)ds_day_ticks(to);
            for(unsigned elapsed=0;elapsed<old;elapsed++){
                DsPacing p={123456u,elapsed},restored={0,0};
                ds_pacing_retime(&p,from,to);
                assert(p.ticks==123456u && p.minute_ticks<per);
                assert(p.minute_ticks*old<=elapsed*per);
                assert(elapsed*per-p.minute_ticks*old<old);
                assert(ds_pacing_pack(&p,save,sizeof save)==DS_PACING_SAVE_SIZE);
                assert(ds_pacing_restore(&restored,save,sizeof save,to)==DS_PACING_SAVE_SIZE);
                assert(restored.ticks==p.ticks && restored.minute_ticks==p.minute_ticks);
                // The next minute is issued exactly at the new threshold.
                unsigned remaining=per-p.minute_ticks;
                for(unsigned tick=1;tick<=remaining;tick++)
                    assert(ds_pacing_minute(&restored,to)==(tick==remaining));
                assert(restored.minute_ticks==0);
                comparisons++;
            }
        }
    }
    DsPacing bad={DS_PACING_TICK_MAX+1u,9999};
    ds_pacing_retime(&bad,-1,7);assert(bad.ticks==0 && bad.minute_ticks==0);
    assert(ds_need_interval(1,0)==12000 && ds_need_interval(3,1)==10575);
    assert(ds_day_index(8)==DS_DAY_DEFAULT);
    bad.ticks=DS_PACING_TICK_MAX;assert(ds_pacing_next(&bad)==1);
    printf("DS day pacing: %u exact phase, save/reload and next-minute cases PASS\n",comparisons);
    return 0;
}
