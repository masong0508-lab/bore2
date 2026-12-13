#include <assert.h>
#include <stdio.h>
#include "native_life.h"
static inline BoreArm reference_arm(int task, unsigned phase, int side) {
    int p = (int)(phase & 1u), r = side != 0;
    switch (task) {
    case BT_EAT:
        return r ? (BoreArm){-420-280*p,-500-450*p,22+64*p,45+70*p} : (BoreArm){-260,-500,15,36};
    case BT_COOK: {
        int n=p^r; return (BoreArm){-350-160*n,-550-170*n,25+22*n,55+35*n}; }
    case BT_WORK: {
        int n=p^r; return (BoreArm){-260-160*n,-520-90*n,20+18*n,35+40*n}; }
    case BT_READ: return (BoreArm){-440,-700,48+5*p,65};
    case BT_WASH: return (BoreArm){-320-100*p,-460-200*(p^r),25+18*p,42+26*(p^r)};
    case BT_TALK:
        return r ? (BoreArm){-440-260*p,-600-200*p,25+35*p,40+42*p} : (BoreArm){-150,-300,6,15};
    case BT_EXERCISE: {
        int n=p^r; return (BoreArm){-370-780*n,-300-460*n,18+70*n,28+68*n}; }
    case BT_GAME: return (BoreArm){-360,-740-70*(p^r),40+14*(p^r),70};
    case BT_CRAFT: return r ? (BoreArm){-500-140*p,-690-130*p,40+18*p,80+20*p} : (BoreArm){-390,-660,36,63};
    case BT_RELAX: return (BoreArm){-60,-160,4,8};
    default: return (BoreArm){0,0,0,0};
    }
}
int main(void){
    int checks=0;
    for (unsigned clock=0;clock<65536;clock++) {
        int a=bore_chat_gesture(clock,CHAT_FIRST), b=bore_chat_gesture(clock,CHAT_SECOND);
        int next=bore_chat_gesture((clock+1)&65535u,CHAT_FIRST);
        assert(a>=0 && a<=32 && b>=0 && b<=32 && !(a && b));
        assert(a==bore_chat_gesture(clock+64,CHAT_SECOND));
        assert(a-next>=-2 && a-next<=2);
        assert(bore_chat_swing(a)>=-700 && bore_chat_swing(a)<=-150);
    }
    assert(bore_chat_gesture(32,CHAT_FIRST)==32 && bore_chat_gesture(96,CHAT_SECOND)==32);
    for(int task=-2;task<=BT_N+2;task++)for(unsigned phase=0;phase<256;phase++)for(int side=-2;side<=2;side++){
        BoreArm a=bore_task_arm(task,phase,side),b=reference_arm(task,phase,side);
        assert(a.swing==b.swing&&a.elbow==b.elbow&&a.lift==b.lift&&a.reach==b.reach);
        checks++;
    }
    printf("%d exact pose parity comparisons PASS\n",checks);return 0;
}
