/* Exercise the production generator, old single-total API, new total API,
 * and scheduler. Compiler instrumentation counts actual pop_where entries. */
#include <stdio.h>
#include <string.h>
#include "people_population_support.h"

extern void pop_counts_where(int counts[5]) __attribute__((weak));

static unsigned late_shift_checks;
static int at_local(int p,int day,int minute,int *place){
    clock_min=minute-pop_offset(p);clock_day=day;
    if(clock_min<0){clock_min+=1440;clock_day=(day+6)%7;}
    if(clock_min>=1440){clock_min-=1440;clock_day=(day+1)%7;}
    return pop_where(p,place);
}
static int check_late_shifts(void){
    for(int p=0;p<pop_nper;p++){
        const Per *q=&pop_per[p];
        if(q->job==0xFFFF||pop_place[q->job].lot!=LOT_BAR||q->stage<AG_ADULT)continue;
        for(int day=0;day<7;day++){
            int place;
            if(at_local(p,day,1200,&place)!=AT_WORK)continue;
            for(int m=1350;m<1440;m+=29){
                if(at_local(p,day,m,&place)!=AT_WORK||place!=q->job){
                    fprintf(stderr,"FAIL: late shift ended early, pid=%d day=%d minute=%d\n",p,day,m);return 0;
                }
                late_shift_checks++;
            }
        }
    }
    return 1;
}
int main(void) {
    static const u32 seeds[] = {1u, 0x12345678u, 0x9e3779b9u};
    static const int minutes[] = {0, 389, 420, 479, 540, 720, 899, 1020, 1199, 1320, 1439};
    unsigned cases = 0, prior_evaluations = 0, new_evaluations = 0;
    if (!pop_counts_where) {
        fputs("FAIL: production pop_counts_where API is missing\n", stderr);
        return 1;
    }
    for (unsigned seed = 0; seed < sizeof seeds / sizeof *seeds; seed++) {
        for (int dial = 0; dial <= 5; dial += 5) for (int size = 0; size <= 3; size += 3) {
            people_generate(seeds[seed], dial, size);
            if (!pop_nper) { fputs("FAIL: production generator made no people\n", stderr); return 1; }
            if(!check_late_shifts())return 1;
            for (int dead = 0; dead < 2; dead++) {
                if (dead) for (int p = 0; p < pop_nper; p += 7) {
                    pop_per[p].flags |= PF_GONE;
                    pop_per[p].hp = p & 1 ? 0 : 100; /* departed and dead */
                }
                int live = 0;
                for (int p = 0; p < pop_nper; p++) live += !(pop_per[p].flags & PF_GONE);
                for (clock_day = 0; clock_day < 7; clock_day++) {
                    for (unsigned m = 0; m < sizeof minutes / sizeof *minutes; m++) {
                        int prior[5], current[5] = {-1, -1, -1, -1, -1}, total = 0;
                        clock_min = minutes[m]; where_calls = 0;
                        for (int at = 0; at < 5; at++) prior[at] = pop_count_where(at);
                        if (where_calls != (unsigned)live * 5) {
                            fprintf(stderr, "FAIL: old API schedule count %u != 5 * %d\n", where_calls, live); return 1;
                        }
                        prior_evaluations += where_calls; where_calls = 0;
                        pop_counts_where(current);
                        if (memcmp(prior, current, sizeof prior) || where_calls != (unsigned)live) {
                            fprintf(stderr, "FAIL: seed=%u dial=%d size=%d gone=%d day=%d minute=%d schedules=%u live=%d\n",
                                    seeds[seed], dial, size, dead, clock_day, clock_min, where_calls, live);
                            for (int at = 0; at < 5; at++) fprintf(stderr, "  at %d: %d != %d\n", at, current[at], prior[at]);
                            return 1;
                        }
                        for (int at = 0; at < 5; at++) total += current[at];
                        if (total != live) { fputs("FAIL: totals omit a live person\n", stderr); return 1; }
                        new_evaluations += where_calls; cases++;
                    }
                }
            }
        }
    }
    if(!late_shift_checks){fputs("FAIL: no late-shift fixtures exercised\n",stderr);return 1;}
    printf("Late shifts: %u checks across bedtime and midnight PASS\n",late_shift_checks);
    pop_nper = 0; where_calls = 0;
    int empty[5] = {1, 2, 3, 4, 5}; pop_counts_where(empty);
    for (int at = 0; at < 5; at++) if (empty[at]) { fputs("FAIL: empty totals not reset\n", stderr); return 1; }
    if (where_calls) { fputs("FAIL: empty population evaluated a schedule\n", stderr); return 1; }
    printf("Population totals PASS: %u generated/time/day/gone cases, all five totals exact; schedules %u -> %u (five -> one per live person); empty population resets all totals\n",
           cases, prior_evaluations, new_evaluations);
    return 0;
}
