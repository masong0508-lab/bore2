#pragma once

enum { FIRST_HOME, FIRST_REST, FIRST_PAY, FIRST_FRIEND, FIRST_OUTING,
       FIRST_N, FIRST_MORE = FIRST_N, FIRST_BACK };
enum { PACK_OPEN_FIRST_DAYS = 256 };

// PKINFO renders the journal in the overlay arena. The resident game runs
// the selected action after releasing that arena back to the city renderer.
extern int first_action, first_place, first_outing, first_fare, first_done;
