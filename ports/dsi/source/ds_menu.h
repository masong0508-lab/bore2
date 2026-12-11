#ifndef BORE_DS_MENU_H
#define BORE_DS_MENU_H

/* The visible menus and their touch geometry share one definition. Historic
 * action numbers remain stable; their old grid hit boxes are not retained. */
enum { DM_FURNISH=0, DM_BUILD=1, DM_MAP=2, DM_SAVE=3, DM_SETTINGS=4,
       DM_TITLE=5, DM_CAREER=6, DM_MUSIC=7, DM_LIFE=8, DM_GAMES=9,
       DM_CONTACTS=12, DM_RESUME=13, DM_HOUSEHOLD=14, DM_NEEDS=15,
       DM_TRAITS=16, DM_WISH=17, DM_HELP=18, DM_ADOPT=19, DM_GOALS=20 };
enum { DAYS_HOME, DAYS_SLEEP, DAYS_PAY, DAYS_VISIT, DAYS_FRIEND, DAYS_OUTING, DAYS_N };
typedef struct { const char *label, *help; int action; } DsMenuRow;
static const char *const DS_MENU_TABS[4] = { "Home", "People", "Activities", "Game" };
static const unsigned char DS_MENU_COUNT[4] = { 5, 5, 5, 4 };
static const DsMenuRow DS_MENU_ROWS[4][5] = {
    {{"Resume", "Return to your life.", DM_RESUME},
     {"Furnish", "Choose furniture for your home.", DM_FURNISH},
     {"Build", "Edit floors, walls and furniture.", DM_BUILD},
     {"Neighborhood", "Visit places and manage properties.", DM_MAP},
     {"Adoption Center", "Meet dogs and choose a companion.", DM_ADOPT}},
    {{"Household", "Choose who to inspect or play as.", DM_HOUSEHOLD},
     {"Needs", "See food, rest, fun and care.", DM_NEEDS},
     {"Life goals", "Choose something to do next.", DM_GOALS},
     {"Traits", "See this Bore's personality.", DM_TRAITS},
     {"Lifetime wish", "See progress toward a life wish.", DM_WISH}},
    {{"Career", "Find work or begin a shift.", DM_CAREER},
     {"Contacts", "Keep in touch with friends.", DM_CONTACTS},
     {"Games", "Skate or care for a Boreagotchi.", DM_GAMES},
     {"Jukebox", "Choose a song or browse the archive.", DM_MUSIC},
     {"Wants and career", "See wants, fears and your career.", DM_LIFE}},
    {{"Save", "Keep your current progress.", DM_SAVE},
     {"Settings", "Change time, needs and controls.", DM_SETTINGS},
     {"How to play", "Read the controls and everyday tips.", DM_HELP},
     {"Save and title", "Leave only after a successful save.", DM_TITLE}}
};
enum { DS_HELP_PAGES = 5 };
static inline int ds_help_page(int page, int step) {
    return (page + DS_HELP_PAGES + step) % DS_HELP_PAGES;
}
enum { DS_ROW_X=8, DS_ROW_W=240, DS_ROW_Y=38, DS_ROW_H=24,
       DS_BACK_X=184, DS_BACK_Y=168, DS_BACK_W=64, DS_BACK_H=24 };
static int ds_row_hit(int x, int y, int first_y, int count) {
    if (x < DS_ROW_X || x >= DS_ROW_X + DS_ROW_W || y < first_y) return -1;
    int row = (y - first_y) / DS_ROW_H;
    return row < count ? row : -1;
}
static int ds_menu_action(int tab, int row) {
    return tab >= 0 && tab < 4 && row >= 0 && row < DS_MENU_COUNT[tab]
        ? DS_MENU_ROWS[tab][row].action : -1;
}
#endif
