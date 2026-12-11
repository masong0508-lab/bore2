// Small shared rules for optional neighbor activities. Rest is 0..100.
#pragma once
enum { SA_SHARE, SA_HELP, SA_STORY, SA_GAME };
enum { SA_OK, SA_NO_MONEY, SA_TIRED };
#define SA_SNACK_PRICE 5
#define SA_SNACK_FOOD 15
#define SA_HELP_REST 12
#define SA_STORY_FUN 12
#define SA_GAME_REST 6
#define SA_GAME_SOCIAL 12
#define SA_GAME_SKILL 12
enum { SA_GAME_LOSS, SA_GAME_DRAW, SA_GAME_WIN };
static inline int social_activity_check(int activity, long money, int rest) {
    if (activity == SA_SHARE && money < SA_SNACK_PRICE) return SA_NO_MONEY;
    if ((activity == SA_HELP && rest < SA_HELP_REST + 5) ||
        (activity == SA_GAME && rest < SA_GAME_REST + 5)) return SA_TIRED;
    return SA_OK;
}
/* A rested player has a modest advantage; every friendly round is fun,
 * and a loss never damages the relationship or takes cash. */
static inline int social_game_result(int rest, unsigned roll) {
    if (rest < 0) rest = 0;
    if (rest > 100) rest = 100;
    int score = (int)(roll % 100u) + (rest - 50) / 5;
    return score < 34 ? SA_GAME_LOSS : score < 67 ? SA_GAME_DRAW : SA_GAME_WIN;
}
static inline int social_game_fun(int result) {
    return result == SA_GAME_WIN ? 22 : result == SA_GAME_DRAW ? 19 : 16;
}
