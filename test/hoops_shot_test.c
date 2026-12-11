#include <assert.h>
#include <stdio.h>
#include "../src/hoops_shot.h"
int main(void){
    unsigned cases=0;
    for(int t=0;t<=HOOPS_END;t++){
        int goal=hoops_center(t+HOOPS_FLIGHT);
        assert(goal>=60&&goal<=180);
        assert(hoops_abs(hoops_center(t+1)-hoops_center(t))<=4);
        for(int x=24;x<=216;x+=3){
            int ideal=hoops_ideal(x,goal),half=hoops_half(x,goal,1+t/360);
            assert(ideal>=22&&ideal<=94&&half>=5);
            for(int result=0;result<=3;result++){
                int offset=result>=2?0:result==1?10:22;
                for(int sign=-1;sign<=1;sign+=2){
                    int end=goal+offset*sign;
                    assert(hoops_flight_x(x,end,0)==x&&hoops_flight_y(0)==HOOPS_RELEASE_Y);
                    assert(hoops_flight_x(x,end,HOOPS_FLIGHT)==end);
                    assert(hoops_flight_y(HOOPS_FLIGHT)==HOOPS_RIM_Y);
                    assert(hoops_fall_x(end,result,offset*sign,0)==end&&hoops_fall_y(result,0)==HOOPS_RIM_Y);
                    cases++;
                }
            }
        }
    }
    printf("Hoops: %u launch, landing and meter cases PASS\n",cases);
    return 0;
}
