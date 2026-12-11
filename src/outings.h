// Local Activities: common rules and content for both engines. No save
// format change; entry fees are paid on start, benefits only on completion.
#pragma once
#include "scene_music.h"
#include "living_calendar.h"
#include "native_life.h"
enum { OUT_FUN, OUT_LEARN, OUT_COMMUNITY };
enum { OUT_SK_FUN, OUT_SK_LOGIC, OUT_SK_BODY, OUT_SK_CREAT, OUT_SK_COOK, OUT_SK_FARM, OUT_SK_CHAR };
enum { OUT_OK, OUT_NO_VENUE, OUT_AGE, OUT_CLOSED, OUT_MONEY, OUT_TIRED, OUT_BUSY };
#define OUT_N LIVING_OUTING_COUNT
#define OUT_DS_ACTION 81
typedef struct {
    const char *title,*desc,*done;
    unsigned short duration;
    unsigned char fee,age,from,to,energy,fun,social,food,rest,kind,skill,gain;
} Outing;
extern const Outing outing_table[OUT_N];
extern const char *const outing_venue_names[SC_VENUE_COUNT];
extern const char *const outing_reason[];
#ifdef OUTINGS_IMPLEMENTATION
const char *const outing_venue_names[SC_VENUE_COUNT]={
    "Cafe","Library","Gym","Pool","Cinema","Farm","Park","Arcade","Gallery","Hotel and spa","School","Science center"
};
const char *const outing_reason[]={"Ready","Visit a local venue first","Too young for this activity","Not open at this hour","Not enough money","Rest first","Finish your current action"};
// Steps at nominal 60 Hz; age is normalized: 0 child, 1 teen, 2 adult.
const Outing outing_table[OUT_N]={
    {"Coffee tasting","Try a flight of coffees and compare the flavors.","Found a favorite blend!",360,8,1,6,20,8,16,8,8,10,OUT_FUN,OUT_SK_COOK,24},
    {"Baking workshop","Mix a batch of pastries with the cafe baker.","Fresh pastries, new skills!",540,18,1,8,18,15,12,14,18,0,OUT_LEARN,OUT_SK_COOK,80},
    {"Reading circle","Read a short story and join the discussion.","What a good chapter!",480,0,0,9,19,8,18,15,0,0,OUT_LEARN,OUT_SK_LOGIC,60},
    {"Library volunteer","Sort returned books and help visitors find titles.","The shelves look great!",600,0,1,9,18,20,8,20,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Circuit class","Follow a supervised strength circuit.","A proper workout!",540,10,1,6,21,25,18,10,0,0,OUT_LEARN,OUT_SK_BODY,85},
    {"Stretch session","Work through a gentle mobility routine.","Feeling flexible!",300,4,0,6,21,10,14,5,0,5,OUT_FUN,OUT_SK_BODY,35},
    {"Swim lesson","Practice strokes with the pool instructor.","A better swimmer!",540,12,0,9,19,22,20,8,0,0,OUT_LEARN,OUT_SK_BODY,75},
    {"Poolside social","Relax and meet the regulars by the pool.","A lovely afternoon!",360,6,0,9,19,8,20,18,0,4,OUT_FUN,OUT_SK_CHAR,20},
    {"Matinee screening","Enjoy a feature and the afternoon crowd.","That was a great film!",720,12,0,12,21,10,32,6,0,4,OUT_FUN,OUT_SK_FUN,35},
    {"Film discussion","Discuss a scene and how the story was made.","Seeing films differently!",420,5,1,14,21,12,16,18,0,0,OUT_LEARN,OUT_SK_CREAT,65},
    {"Garden workshop","Learn how to plant and care for seedlings.","Ready to grow!",480,5,0,7,18,18,16,10,0,0,OUT_LEARN,OUT_SK_FARM,70},
    {"Farm helper","Help prepare crates for the market.","The growers thank you!",600,0,1,7,17,24,10,24,0,0,OUT_COMMUNITY,OUT_SK_FARM,60},
    {"Nature observation","Look for birds and identify local plants.","Spotted something new!",360,0,0,6,20,10,20,5,0,0,OUT_LEARN,OUT_SK_LOGIC,40},
    {"Park clean up","Collect litter and tidy the common space.","A cleaner neighborhood!",480,0,0,7,19,18,10,24,0,0,OUT_COMMUNITY,OUT_SK_BODY,30},
    {"Arcade tournament","Join the local high-score competition.","What a close match!",540,10,0,11,22,15,32,14,0,0,OUT_FUN,OUT_SK_FUN,60},
    {"Game design club","Trade ideas for levels and clever puzzles.","New ideas for games!",480,4,1,13,21,12,22,15,0,0,OUT_LEARN,OUT_SK_CREAT,70},
    {"Sketching class","Learn to compose and sketch a still life.","A finished sketch!",540,12,0,10,18,12,20,8,0,0,OUT_LEARN,OUT_SK_CREAT,85},
    {"Gallery guide","Help introduce an exhibition to visitors.","The visitors enjoyed it!",480,0,1,10,17,14,10,25,0,0,OUT_COMMUNITY,OUT_SK_CHAR,65},
    {"Relaxation session","Take time out in the wellness lounge.","Much more relaxed!",480,15,1,9,21,5,18,4,0,25,OUT_FUN,OUT_SK_FUN,20},
    {"Cooking demonstration","Watch the kitchen team prepare a meal.","Dinner inspiration!",480,15,1,11,20,10,14,10,20,4,OUT_LEARN,OUT_SK_COOK,70},
    {"Study workshop","Work through a lesson with other learners.","Learned something new!",540,0,0,8,17,12,12,10,0,0,OUT_LEARN,OUT_SK_LOGIC,80},
    {"School community fair","Help set up displays and greet families.","Everyone pitched in!",480,0,0,9,17,16,20,24,0,0,OUT_COMMUNITY,OUT_SK_CHAR,45},
    {"Observatory tour","Explore the exhibits and study the night sky.","The sky feels closer!",540,8,0,10,21,10,24,8,0,0,OUT_LEARN,OUT_SK_LOGIC,85},
    {"Rocket workshop","Build a model and learn about flight.","Successful model launch!",600,12,1,10,19,16,24,12,0,0,OUT_LEARN,OUT_SK_LOGIC,95},
    {"Brunch club","Share a weekend breakfast with the cafe regulars.","A lovely brunch!",480,12,0,8,14,8,21,22,25,8,OUT_FUN,OUT_SK_COOK,40},
    {"Bread for neighbors","Bake rolls for the neighborhood table.","Fresh bread to share!",600,8,1,9,17,20,14,23,8,0,OUT_COMMUNITY,OUT_SK_COOK,90},
    {"Local history club","Trade stories about San Boreas with local readers.","Found some history!",540,0,0,10,18,10,17,20,0,0,OUT_LEARN,OUT_SK_LOGIC,70},
    {"Book exchange","Help sort books for the community exchange.","Books found new homes!",480,0,0,10,17,15,15,25,0,0,OUT_COMMUNITY,OUT_SK_CHAR,45},
    {"Fitness meet","Practice a friendly group endurance circuit.","A new personal best!",660,12,1,8,20,30,25,18,0,0,OUT_LEARN,OUT_SK_BODY,100},
    {"Family exercise","Join a gentle group movement session.","Everyone got moving!",360,0,0,9,18,12,20,20,0,5,OUT_FUN,OUT_SK_BODY,40},
    {"Family swim","Practice together in the shallow lanes.","A great weekend swim!",600,10,0,10,19,24,30,18,0,0,OUT_LEARN,OUT_SK_BODY,80},
    {"Water safety club","Help visitors learn basic pool safety.","A safer pool today!",420,0,1,10,17,12,14,25,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Festival matinee","Watch a weekend feature with the locals.","The crowd loved it!",720,14,0,11,20,10,36,17,0,5,OUT_FUN,OUT_SK_FUN,40},
    {"Movie makers club","Discuss scripts and practice a short scene.","That scene worked!",540,7,1,12,20,16,24,20,0,0,OUT_LEARN,OUT_SK_CREAT,85},
    {"Seed exchange","Swap growing tips and sort local seed varieties.","Ready for next season!",540,4,0,8,17,18,20,20,0,0,OUT_LEARN,OUT_SK_FARM,100},
    {"Produce fair help","Help neighbors prepare their produce displays.","The market is ready!",660,0,1,7,18,25,18,26,0,0,OUT_COMMUNITY,OUT_SK_FARM,85},
    {"Community picnic","Share an afternoon with local park visitors.","A friendly afternoon!",480,5,0,10,19,8,27,28,18,8,OUT_FUN,OUT_SK_CHAR,40},
    {"Trail volunteers","Clear a walking path for neighborhood visitors.","The path looks great!",600,0,1,8,18,24,15,26,0,0,OUT_COMMUNITY,OUT_SK_BODY,55},
    {"Arcade league","Practice in the weekend score league.","A close competition!",660,15,0,10,22,20,35,21,0,0,OUT_FUN,OUT_SK_FUN,85},
    {"Puzzle makers","Build a puzzle concept with the local club.","A clever new puzzle!",540,5,1,12,20,14,26,20,0,0,OUT_LEARN,OUT_SK_CREAT,90},
    {"Open studio","Work on a painting with local artists.","A lovely new painting!",600,15,0,10,18,15,25,20,0,0,OUT_LEARN,OUT_SK_CREAT,100},
    {"Art fair helpers","Welcome visitors to the weekend exhibition.","The gallery is buzzing!",540,0,1,10,18,18,20,27,0,0,OUT_COMMUNITY,OUT_SK_CHAR,75},
    {"Weekend retreat","Join a calm group wellness session.","What a restful break!",600,18,1,9,20,6,24,12,0,32,OUT_FUN,OUT_SK_FUN,30},
    {"Hotel cooking club","Learn a new weekend lunch recipe.","The meal was delicious!",540,16,1,11,19,14,19,17,25,0,OUT_LEARN,OUT_SK_COOK,95},
    {"Homework club","Study with classmates before the new week.","Ready for Monday!",600,0,0,9,17,15,15,18,0,0,OUT_LEARN,OUT_SK_LOGIC,90},
    {"School open day","Welcome families and help with displays.","The school feels alive!",540,0,0,10,17,16,23,27,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Science open house","Explore demonstrations with local visitors.","A fascinating day!",600,10,0,10,20,14,29,20,0,0,OUT_LEARN,OUT_SK_LOGIC,95},
    {"Astronomy club","Discuss the sky and build a star chart.","A new view of the sky!",540,6,1,12,21,12,25,20,0,0,OUT_LEARN,OUT_SK_LOGIC,90},
    // Wednesday sessions, appended IDs 48–71; never reorder the original 48.
    {"Tea tasting","Blend leaves and compare fragrant teas.","A favorite new tea!",420,6,1,7,19,8,14,10,6,4,OUT_FUN,OUT_SK_COOK,30},
    {"Pastry lab","Practice decorating and filling pastries.","A tray of treats!",480,14,1,8,18,16,15,12,20,0,OUT_LEARN,OUT_SK_COOK,70},
    {"Poetry circle","Read poems and trade interpretations.","A fresh verse!",420,0,0,9,18,8,18,15,0,0,OUT_LEARN,OUT_SK_CREAT,55},
    {"Archive helpers","Index local photos and old records.","The archive is organized!",540,0,1,10,17,18,10,22,0,0,OUT_COMMUNITY,OUT_SK_LOGIC,60},
    {"Balance clinic","Practice balance and careful footwork.","Steadier on your feet!",420,5,0,6,20,14,16,8,0,4,OUT_LEARN,OUT_SK_BODY,55},
    {"Dance fitness","Follow a friendly dance workout.","Found the rhythm!",540,9,1,10,21,24,26,12,0,0,OUT_FUN,OUT_SK_BODY,70},
    {"Float practice","Learn calm floating and breathing.","More confident in water!",420,6,0,9,19,14,20,8,0,5,OUT_LEARN,OUT_SK_BODY,50},
    {"Pool volunteers","Help set out equipment and towels.","Poolside ready!",480,0,1,10,17,16,12,24,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Silent film club","Watch a classic without dialogue.","A wonderful screening!",600,9,0,11,21,10,28,9,0,4,OUT_FUN,OUT_SK_FUN,45},
    {"Storyboard lab","Sketch shots for a short film.","A new storyboard!",540,6,1,13,20,14,22,16,0,0,OUT_LEARN,OUT_SK_CREAT,80},
    {"Herb garden","Plant and label culinary herbs.","New sprouts planted!",480,4,0,7,18,16,16,12,0,0,OUT_LEARN,OUT_SK_FARM,75},
    {"Orchard helpers","Sort fruit and help tend the trees.","The orchard is thriving!",540,0,1,7,17,22,14,25,0,0,OUT_COMMUNITY,OUT_SK_FARM,80},
    {"Wildlife sketch","Sketch plants and visiting birds.","A lovely nature journal!",420,0,0,7,19,10,22,8,0,0,OUT_LEARN,OUT_SK_CREAT,55},
    {"Trail survey","Inspect paths and report blocked routes.","The paths are checked!",540,0,1,8,18,20,15,22,0,0,OUT_COMMUNITY,OUT_SK_BODY,50},
    {"Rhythm contest","Try a friendly timing challenge.","A strong performance!",540,8,0,10,22,14,30,12,0,0,OUT_FUN,OUT_SK_FUN,65},
    {"Puzzle clinic","Solve puzzles and share strategies.","A clever solution!",480,3,0,12,21,12,20,15,0,0,OUT_LEARN,OUT_SK_LOGIC,70},
    {"Clay workshop","Shape and decorate a clay model.","A handmade sculpture!",540,10,0,10,18,15,24,10,0,0,OUT_LEARN,OUT_SK_CREAT,90},
    {"Art display team","Help arrange the gallery displays.","The display looks great!",480,0,1,10,17,16,12,25,0,0,OUT_COMMUNITY,OUT_SK_CHAR,65},
    {"Quiet hour","Rest in a peaceful wellness lounge.","Feeling refreshed!",480,12,1,9,21,5,18,5,0,28,OUT_FUN,OUT_SK_FUN,25},
    {"Tasting table","Compare small dishes with the chef.","A delicious discovery!",540,14,1,11,20,12,18,14,25,3,OUT_LEARN,OUT_SK_COOK,85},
    {"Science club","Explore simple classroom experiments.","A new discovery!",540,0,0,8,17,14,16,12,0,0,OUT_LEARN,OUT_SK_LOGIC,90},
    {"School garden","Tend the school garden with neighbors.","The garden looks lovely!",480,0,0,9,17,18,18,24,0,0,OUT_COMMUNITY,OUT_SK_FARM,60},
    {"Star mapping","Make a chart of visible constellations.","A finished sky map!",480,7,0,10,21,10,22,12,0,0,OUT_LEARN,OUT_SK_LOGIC,90},
    {"Model satellites","Build a small model satellite.","Ready for orbit!",600,11,1,11,19,18,24,14,0,0,OUT_LEARN,OUT_SK_CREAT,95},
    // Tuesday community program, appended IDs 72-95.
    {"Soup kitchen","Prepare simple meals for neighbors.","The soup was shared!",540,0,1,8,18,18,14,25,12,0,OUT_COMMUNITY,OUT_SK_COOK,70},
    {"Recipe swap","Share favorite recipes with the cafe club.","A new recipe to try!",420,5,0,10,19,9,18,20,12,3,OUT_LEARN,OUT_SK_COOK,50},
    {"Reading buddies","Help a reader work through a story.","Another chapter read!",480,0,1,9,18,12,16,26,0,0,OUT_COMMUNITY,OUT_SK_CHAR,65},
    {"Map room","Study historic maps of San Boreas.","Found a forgotten route!",540,0,0,10,19,10,18,12,0,0,OUT_LEARN,OUT_SK_LOGIC,75},
    {"Team warmup","Guide a friendly group stretch.","The team is ready!",360,0,1,7,20,14,18,22,0,4,OUT_COMMUNITY,OUT_SK_BODY,45},
    {"Agility course","Practice changes of direction and pace.","A sharper stride!",480,8,1,10,21,22,24,10,0,0,OUT_LEARN,OUT_SK_BODY,80},
    {"Pool cleanup","Help put the pool area in order.","The pool looks great!",480,0,1,9,17,17,12,24,0,0,OUT_COMMUNITY,OUT_SK_CHAR,50},
    {"Water games","Join a supervised team water game.","A splash of fun!",540,7,0,10,19,22,30,20,0,0,OUT_FUN,OUT_SK_BODY,60},
    {"Cinema hosts","Help welcome visitors to the cinema.","Everyone found a seat!",420,0,1,11,20,14,12,25,0,0,OUT_COMMUNITY,OUT_SK_CHAR,60},
    {"Film sound lab","Explore sound effects and film scores.","The scene sounds alive!",480,6,0,13,21,12,24,12,0,0,OUT_LEARN,OUT_SK_CREAT,80},
    {"Harvest share","Sort produce for local households.","The harvest is shared!",540,0,1,7,17,22,12,26,0,0,OUT_COMMUNITY,OUT_SK_FARM,85},
    {"Compost lesson","Learn how to improve garden soil.","Better soil for next season!",420,3,0,8,18,15,14,10,0,0,OUT_LEARN,OUT_SK_FARM,65},
    {"Park hosts","Welcome visitors and explain the trails.","The park feels welcoming!",420,0,0,8,18,12,16,26,0,0,OUT_COMMUNITY,OUT_SK_CHAR,50},
    {"Bird walk","Identify birds along the park paths.","A new bird spotted!",480,0,0,7,18,12,22,10,0,0,OUT_LEARN,OUT_SK_LOGIC,65},
    {"Game helpers","Teach a newcomer the arcade games.","A new player joined!",420,0,1,11,20,12,22,24,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Score attack","Try a friendly high-score session.","A score to remember!",540,10,0,12,22,18,32,12,0,0,OUT_FUN,OUT_SK_FUN,75},
    {"Gallery helpers","Prepare labels and help exhibition visitors.","The exhibit is ready!",480,0,1,10,17,16,12,26,0,0,OUT_COMMUNITY,OUT_SK_CHAR,65},
    {"Print workshop","Design and make a simple art print.","A beautiful print!",540,11,0,10,18,15,22,10,0,0,OUT_LEARN,OUT_SK_CREAT,85},
    {"Lounge hosts","Welcome guests and help set up the lounge.","The guests feel at home!",420,0,1,9,18,10,12,24,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Wellness tea","Enjoy a restful tea with the wellness club.","Rested and refreshed!",420,10,1,11,20,5,20,12,10,22,OUT_FUN,OUT_SK_FUN,30},
    {"Peer tutors","Help another learner practice a lesson.","The class learned together!",480,0,0,8,17,14,16,26,0,0,OUT_COMMUNITY,OUT_SK_LOGIC,70},
    {"Paper engineering","Build a strong paper bridge.","The bridge held!",540,0,0,9,17,16,22,10,0,0,OUT_LEARN,OUT_SK_CREAT,85},
    {"Exhibit hosts","Explain science displays to visitors.","The visitors learned a lot!",480,0,1,10,19,14,18,26,0,0,OUT_COMMUNITY,OUT_SK_CHAR,70},
    {"Orbit models","Compare miniature planetary orbits.","The model is complete!",600,9,0,11,20,16,24,12,0,0,OUT_LEARN,OUT_SK_LOGIC,95},
    // Thursday skills and clubs program, appended IDs 96-119.
    {"Breakfast crew","Prepare a shared breakfast for early visitors.","Breakfast is served!",480,0,1,7,16,14,12,24,10,0,OUT_COMMUNITY,OUT_SK_COOK,60},
    {"Bread lab","Knead dough and bake a fresh loaf.","A beautiful loaf!",480,12,1,8,18,14,16,14,18,0,OUT_LEARN,OUT_SK_COOK,80},
    {"Mystery club","Solve a short mystery with fellow readers.","Mystery solved!",480,0,0,9,19,10,23,16,0,0,OUT_LEARN,OUT_SK_LOGIC,75},
    {"Story hour hosts","Welcome families and share favorite tales.","The children loved it!",420,0,1,10,17,12,14,26,0,0,OUT_COMMUNITY,OUT_SK_CHAR,55},
    {"Footwork drills","Practice quick turns and controlled steps.","A nimble workout!",480,8,1,7,21,20,22,12,0,0,OUT_LEARN,OUT_SK_BODY,85},
    {"Walking club","Take a gentle group walk and cool down.","A refreshing walk!",360,0,0,8,19,10,18,22,0,5,OUT_FUN,OUT_SK_BODY,40},
    {"Relay practice","Practice team relays in the pool.","Great teamwork!",600,10,0,10,19,24,28,20,0,0,OUT_LEARN,OUT_SK_BODY,85},
    {"Aqua stretch","Join a gentle shallow-water stretch.","Feeling loose and rested!",360,6,0,9,18,8,19,12,0,8,OUT_FUN,OUT_SK_BODY,35},
    {"Film club quiz","Test your film knowledge with the club.","A winning answer!",420,5,0,12,21,8,26,19,0,0,OUT_FUN,OUT_SK_LOGIC,50},
    {"Prop workshop","Make a simple prop for a local film.","The prop is ready!",540,9,1,13,20,16,22,15,0,0,OUT_LEARN,OUT_SK_CREAT,90},
    {"Flower nursery","Pot and label flowers for the season.","Flowers ready to grow!",480,5,0,7,18,16,19,12,0,0,OUT_LEARN,OUT_SK_FARM,85},
    {"Market packing","Pack baskets for the neighborhood market.","Baskets ready to share!",540,0,1,7,17,22,13,26,0,0,OUT_COMMUNITY,OUT_SK_FARM,80},
    {"Nature trail club","Follow a nature trail and compare finds.","A wonderful trail!",480,0,0,7,19,16,24,18,0,0,OUT_LEARN,OUT_SK_LOGIC,65},
    {"Flower bed crew","Help plant flowers along the park paths.","The park is blooming!",540,0,0,8,18,18,15,25,0,0,OUT_COMMUNITY,OUT_SK_FARM,65},
    {"Co-op game night","Team up for friendly arcade challenges.","A brilliant team score!",600,12,0,13,22,15,35,25,0,0,OUT_FUN,OUT_SK_FUN,80},
    {"Logic league","Try timed puzzles with the arcade club.","A sharp solution!",480,5,0,11,21,12,22,16,0,0,OUT_LEARN,OUT_SK_LOGIC,85},
    {"Color workshop","Mix colors and paint a small landscape.","A colorful landscape!",540,12,0,10,18,14,24,12,0,0,OUT_LEARN,OUT_SK_CREAT,95},
    {"Exhibit setup","Help the artists arrange their new work.","The exhibit is ready!",480,0,1,10,17,16,14,25,0,0,OUT_COMMUNITY,OUT_SK_CHAR,65},
    {"Spa music hour","Enjoy a calming acoustic session.","Feeling refreshed!",420,12,1,9,21,5,24,12,0,24,OUT_FUN,OUT_SK_FUN,35},
    {"Lunch masterclass","Learn to prepare a balanced lunch.","A satisfying lunch!",540,16,1,11,19,14,20,15,24,0,OUT_LEARN,OUT_SK_COOK,95},
    {"Math team","Work through friendly math challenges.","The team solved it!",540,0,0,8,17,14,19,18,0,0,OUT_LEARN,OUT_SK_LOGIC,90},
    {"Craft club","Make classroom decorations together.","A brighter classroom!",480,0,0,9,17,16,23,24,0,0,OUT_COMMUNITY,OUT_SK_CREAT,65},
    {"Telescope basics","Learn to focus and aim a telescope.","The view is clear!",480,8,0,10,21,10,22,12,0,0,OUT_LEARN,OUT_SK_LOGIC,85},
    {"Robotics lab","Assemble and test a simple robot model.","The robot works!",600,12,1,11,19,18,26,14,0,0,OUT_LEARN,OUT_SK_CREAT,100}
};
#endif
static inline int outing_group(int lot,int street){int cue=scene_music_venue(lot);return street||cue<SC_VENUE_FIRST?-1:cue-SC_VENUE_FIRST;}
static inline const Outing *outing_get(int id){return id>=0&&id<OUT_N?&outing_table[id]:0;}
/* Use the actual activity, not a generic wave, while its timer runs. */
static inline int outing_task(int id){
    const Outing *o=outing_get(id);
    if(!o)return BT_IDLE;
    int group=living_outing_group(id);
    if(o->skill==OUT_SK_FUN){
        if(group==SC_ARCADE-SC_VENUE_FIRST)return BT_GAME;
        return BT_RELAX;
    }
    switch(o->skill){
    case OUT_SK_LOGIC:return BT_READ;
    case OUT_SK_BODY:return group==SC_PARK-SC_VENUE_FIRST&&o->kind==OUT_COMMUNITY?BT_WORK:BT_EXERCISE;
    case OUT_SK_CREAT:return BT_CRAFT;
    case OUT_SK_COOK:return o->kind==OUT_FUN||id==67?BT_EAT:BT_COOK;
    case OUT_SK_FARM:return BT_WORK;
    case OUT_SK_CHAR:return BT_TALK;
    default:return BT_IDLE;
    }
}
/* Duration is part of the immutable calendar entry. Correct even after
 * a skipped render, control change or a second session with the same ID. */
static inline int outing_progress(int id,int remaining){
    const Outing *o=outing_get(id);
    if(!o||!o->duration)return -1;
    if(remaining>=o->duration)return 0;
    if(remaining<=0)return 100;
    return (o->duration-remaining)*100/o->duration;
}
static inline int outing_is_open(const Outing *o,int minute){
    return o&&minute>=o->from*60&&minute<o->to*60;
}
static inline int outing_check(int id,int group,int age,int minute,long money,int rest,int busy){
    const Outing *o=outing_get(id);
    if(!o||group<0||group>=SC_VENUE_COUNT||living_outing_group(id)!=group)return OUT_NO_VENUE;
    if(age<o->age)return OUT_AGE;
    if(!outing_is_open(o,minute))return OUT_CLOSED;
    if(money<o->fee)return OUT_MONEY;
    if(rest<(int)o->energy+8)return OUT_TIRED;
    return busy?OUT_BUSY:OUT_OK;
}
static inline int outing_complete(int id,int group,int remaining){return outing_get(id)&&group==living_outing_group(id)&&remaining==0;}
