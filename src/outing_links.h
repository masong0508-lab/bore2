// Persistent links from venue sessions to the ordinary life simulation.
#pragma once
enum { OUTING_COMMUNITY_GAIN = 6 };
static inline int outing_link_social_gain(int community,int social) {
    return community ? OUTING_COMMUNITY_GAIN : social >= 14 ? 3 : 0;
}
// Coordinates are tiles within the same loaded map; never credit a resident
// from a neighboring block, even if they are physically close to its edge.
static inline int outing_link_distance(int ax,int ay,int bx,int by,int block) {
    if(block<=0||ax<0||ay<0||bx<0||by<0||ax/block!=bx/block||ay/block!=by/block)return -1;
    int dx=ax-bx,dy=ay-by;
    if(dx < -4||dx > 4||dy < -4||dy > 4)return -1;
    int d=dx*dx+dy*dy;
    return d<=16?d:-1;
}
// Squared range is 0..16. For the companion only, rank established
// connections first, then distance within that familiarity level.
static inline int outing_companion_cost(int d,int known){
    return (3-known)*17+d;
}
// Nearest local first. At equal range favor the stronger bond, then a
// stable identity so streaming actor slots cannot change the decision.
static inline int outing_link_prefer(int d,int rel,int id,int best_d,int best_rel,int best_id) {
    if (d < 0) return 0;
    if (d != best_d) return d < best_d;
    return rel != best_rel ? rel > best_rel : id < best_id;
}
static inline int outing_link_grade(int grade,int study,int student) {
    if(!study||!student)return grade;
    return grade>=96?100:grade+4;
}
