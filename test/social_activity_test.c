#include <assert.h>
#include <stdio.h>
#include "../src/social_activity.h"
int main(void) {
    assert(social_activity_check(SA_SHARE,4,100)==SA_NO_MONEY);
    assert(social_activity_check(SA_SHARE,5,0)==SA_OK);
    assert(social_activity_check(SA_HELP,100,16)==SA_TIRED);
    assert(social_activity_check(SA_HELP,0,17)==SA_OK);
    assert(social_activity_check(SA_STORY,0,0)==SA_OK);
    assert(SA_SNACK_FOOD==15 && SA_HELP_REST==12 && SA_STORY_FUN==12);
    unsigned checks=0;
    for(int rest=0;rest<=100;rest++){
        assert(social_activity_check(SA_GAME,0,rest)==(rest<11?SA_TIRED:SA_OK));
        for(unsigned roll=0;roll<100;roll++){
            int result=social_game_result(rest,roll);
            int score=(int)roll+(rest-50)/5;
            assert(result==(score<34?SA_GAME_LOSS:score<67?SA_GAME_DRAW:SA_GAME_WIN));
            assert(social_game_fun(result)>=16&&social_game_fun(result)<=22);
            if(rest<100)assert(social_game_result(rest+1,roll)>=result);
            assert(social_game_result(rest,roll+100)==result);
            checks++;
        }
    }
    assert(social_game_fun(SA_GAME_LOSS)==16&&social_game_fun(SA_GAME_DRAW)==19&&social_game_fun(SA_GAME_WIN)==22);
    assert(social_game_result(-1,34)==social_game_result(0,34));
    assert(social_game_result(101,67)==social_game_result(100,67));
    printf("Shared social activity: %u game outcomes, stamina boundaries and original actions PASS\n",checks);
    return 0;
}
