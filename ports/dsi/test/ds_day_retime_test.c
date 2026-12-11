#include <assert.h>
#include <stdio.h>
#include "ds_pacing.h"

int main(void) {
    const int lengths[] = {6,12,24,48,96,192,384,768};
    unsigned comparisons=0;
    unsigned char save[DS_PACING_SAVE_SIZE];
    assert(DS_DAY_CHOICES==8 && ds_day_minutes(DS_DAY_DEFAULT)==96);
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
    assert(ds_need_interval(1,0)==2400 && ds_need_interval(3,1)==10575);
    assert(ds_day_index(8)==DS_DAY_DEFAULT);
    bad.ticks=DS_PACING_TICK_MAX;assert(ds_pacing_next(&bad)==1);
    printf("DS day pacing: %u exact phase, save/reload and next-minute cases PASS\n",comparisons);
    return 0;
}
