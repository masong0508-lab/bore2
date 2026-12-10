package com.bore2.game;

/** Per-score calibration at 48 kHz. Columns are dB, in 128-entry bank order.
 * Trim, 105 Hz shelf, 340 Hz body, 1.85 kHz presence, 5.1 kHz shelf, high side.
 * Rows describe a specific arrangement. Never infer a mix from a title prefix.
 */
final class StudioProfiles {
    private StudioProfiles() {}
    static int index(int id,int count){
        if((count!=127 && count!=128)||id<0||id>=count)throw new IllegalArgumentException("Bad music profile");
        return id==count-1?127:id;
    }
    static float at(int index,int column){return DATA[index*6+column];}
    private static final float[] DATA={
          5.03f,  -2.50f,  -0.22f,   0.13f,   1.48f,   4.00f, //   0  THE DIPPER MAN
          6.56f,  -2.44f,  -0.53f,   0.99f,   1.49f,  -0.78f, //   1  EARTH AND THE SPACE CITIZENS
          7.85f,  -0.62f,  -0.36f,   1.07f,   2.34f,  -1.60f, //   2  AMIGA MUSIC
          0.47f,   0.55f,  -0.30f,   0.45f,   1.14f,   5.05f, //   3  EMERGENCY ON THE DANCE FLOOR
          7.05f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.29f, //   4  EMERGENCY (ORIGINAL)
          5.74f,   0.25f,  -0.50f,   2.65f,   4.20f,  -1.05f, //   5  TREE-AGE IN ACTION
          4.42f,  -0.56f,  -0.24f,   0.86f,   0.98f,  -0.49f, //   6  MELTDOWN IN MARS
          0.90f,  -0.40f,  -0.18f,  -0.39f,   0.99f,   0.48f, //   7  WORTHLESS CLOUDS
          2.47f,  -0.64f,   0.31f,  -0.60f,   4.00f,   0.40f, //   8  SUNMAN SUNRISE
          1.37f,  -0.51f,   0.25f,   1.66f,   3.60f,   1.62f, //   9  GOTTCHO BARRACHO
          3.53f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.48f, //  10  GOTTCHO BARRACHO (ORIGINAL)
          1.58f,   0.18f,  -0.14f,   1.66f,   4.00f,   1.68f, //  11  AN ODE TO THE SPANISH FLEXICODE
          3.76f,   0.05f,   0.11f,  -0.08f,   0.95f,   1.78f, //  12  MI CORA ZONE
          4.44f,  -0.19f,  -0.19f,   0.94f,   1.47f,   2.64f, //  13  EXCUSES
          3.39f,  -0.36f,  -0.76f,   0.83f,   0.50f,   2.84f, //  14  WHISTLER MAN
          2.99f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.90f, //  15  WHISTLER MAN (ORIGINAL)
         -1.99f,   0.93f,   0.07f,  -0.55f,  -0.07f,   3.50f, //  16  THE CYNICAL SYNDICATION
          1.81f,  -0.66f,  -0.09f,   0.36f,   0.60f,   4.00f, //  17  HOT DAMN
          1.90f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.80f, //  18  HOT DAMN (ORIGINAL)
          4.70f,  -0.40f,  -0.28f,   0.85f,   2.80f,   5.60f, //  19  AIM AND SHOOT
          4.70f,  -1.09f,   0.27f,   1.26f,   2.84f,   4.00f, //  20  THE MAGIC ACT
          3.33f,   0.39f,  -0.37f,   0.56f,   1.34f,   2.79f, //  21  NURSERY TIME
          6.74f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.28f, //  22  TREE-AGE IN ACTION (ORIGINAL)
          3.36f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.98f, //  23  TREE-AGE IN ACTION (FAST)
          4.06f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.98f, //  24  TREE-AGE IN ACTION (FAST) (ORIG
          2.20f,  -0.86f,  -0.18f,   0.82f,   1.33f,   3.77f, //  25  CONDENSED MUSIC
          4.44f,  -0.51f,  -0.29f,   0.25f,  -0.66f,   0.36f, //  26  COCAINE COLA
         10.71f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.44f, //  27  COCAINE COLA (ORIGINAL)
          3.04f,  -0.96f,  -0.06f,   0.85f,   1.46f,   2.86f, //  28  STAGED THE FULL PERFORMANCE
          2.57f,  -0.79f,  -0.22f,   0.26f,   0.39f,  -0.64f, //  29  CLOSER TO THE END
          3.25f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.83f, //  30  CLOSER TO THE END (ORIGINAL)
          4.42f,  -0.75f,   0.16f,   1.10f,   1.95f,   4.40f, //  31  THE TICKING BOMB
          2.51f,  -0.12f,  -0.25f,   0.70f,   1.25f,   3.45f, //  32  MISTER QUICKBULLET
          3.48f,  -0.35f,  -0.33f,   0.54f,   1.10f,   1.81f, //  33  OVER MY VOICE
          5.80f,  -2.50f,  -1.34f,  -0.47f,   0.52f,  -0.68f, //  34  YOU'RE WINNER (ORIGINAL)
          2.50f,   0.60f,  -0.38f,   0.81f,   0.38f,   4.15f, //  35  OHIO HOE
          4.15f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.81f, //  36  ANOTHER CIGARETTE
          6.80f,   0.00f,  -0.35f,   0.38f,   1.00f,  -1.30f, //  37  CLOSER TO THE END (DEMO)
          6.50f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.80f, //  38  CONDENSED MUSIC (DEMO)
          7.58f,   0.00f,  -0.35f,   0.38f,   1.00f,  -1.18f, //  39  EXCUSES (DEMO)
          3.53f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.66f, //  40  NURSERY TIME (DEMO)
          2.16f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.91f, //  41  ODE TO MEXICODE (DEMO)
          8.22f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.55f, //  42  STAGED (DEMO)
          4.95f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.82f, //  43  SUNMAN (DEMO)
          6.48f,   0.00f,  -0.35f,   0.38f,   1.00f,  -1.17f, //  44  THE MAGIC ACT (DEMO)
          5.05f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.84f, //  45  THE TICKING BOMB (DEMO)
          4.03f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.64f, //  46  WHISTLER MAN (DEMO)
          5.18f,   0.12f,  -0.36f,   1.15f,   1.35f,   0.45f, //  47  CYNICALLER MADNESS
          8.10f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.80f, //  48  HERE TODAY GONE TOMORROW
          6.68f,   0.00f,  -0.35f,   0.38f,   1.00f,  -0.05f, //  49  HERE TODAY (MISSY'S SONG)
          6.00f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.80f, //  50  HERE TODAY (FULL VERSION)
          6.69f,   0.00f,  -0.35f,   0.38f,   1.00f,  -1.22f, //  51  HERE TODAY (ORIGINAL)
          9.93f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.40f, //  52  SUNDAY ON ELM STREET
          8.51f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.61f, //  53  THE LAST BUS
          6.80f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.71f, //  54  PAVEMENT PARADE
          9.00f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.80f, //  55  BLUE HOUR AT THE PIER
          6.15f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.26f, //  56  MARKET DAY
          9.40f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.75f, //  57  ROOFTOPS AFTER RAIN
          7.30f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.75f, //  58  NEON SKATE NIGHT
          8.51f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.69f, //  59  ISLAND MORNING
          9.52f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.49f, //  60  THE MORNING CUP
         10.53f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.44f, //  61  BETWEEN THE SHELVES
          6.18f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.00f, //  62  ONE MORE LAP
          9.02f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.59f, //  63  POOL REFLECTIONS
         10.03f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.46f, //  64  AFTER THE CREDITS
          8.19f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.82f, //  65  THE HARVEST TABLE
          9.11f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.66f, //  66  GREENWAY AFTERNOON
          6.09f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.87f, //  67  TOKEN RUSH
         10.63f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.41f, //  68  GALLERY IN GOLD
         10.24f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.38f, //  69  QUIET CHECK IN
          8.72f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.54f, //  70  FIRST BELL
          9.52f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.55f, //  71  VIEW FROM ORBIT
          8.72f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.50f, //  72  FIRST LIGHT ON ELM
          8.11f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.67f, //  73  COMMUTER EXPRESS
          6.59f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.81f, //  74  OPEN THE SHOPS
          8.99f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.83f, //  75  LOW TIDE SUNRISE
          6.35f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.30f, //  76  UNPACKING THE STALLS
          9.93f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.47f, //  77  TOOLS IN THE SUN
          7.40f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.73f, //  78  WHEELS BEFORE SCHOOL
          9.32f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.55f, //  79  COCONUT BREAKFAST
          8.50f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.80f, //  80  ESPRESSO AT DAWN
          9.81f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.69f, //  81  THE READING ROOM
          6.26f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.17f, //  82  WARM UP CIRCUIT
          9.01f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.66f, //  83  SUN ON THE LANES
          9.51f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.63f, //  84  EARLY SCREENING
          8.72f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.58f, //  85  WATER THE SEEDLINGS
         10.11f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.68f, //  86  MORNING BIRDS
          7.40f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.71f, //  87  FIRST HIGH SCORE
         10.52f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.51f, //  88  OPEN THE GALLERY
         10.64f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.35f, //  89  BREAKFAST RECEPTION
          9.02f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.57f, //  90  WALK TO SCHOOL
         10.43f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.43f, //  91  FIRST LIGHT TELESCOPE
         13.41f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.61f, //  92  PORCH LIGHTS
         10.98f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.94f, //  93  THE MIDNIGHT ROUTE
          8.99f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.85f, //  94  STREET LAMPS
         12.19f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.86f, //  95  TIDE AFTER DARK
          9.44f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.40f, //  96  CLOSING THE MARKET
         12.91f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.70f, //  97  WORKSHOP LAMPLIGHT
         10.39f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.90f, //  98  AFTER HOURS SKATE
         12.40f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.79f, //  99  CAMPFIRE ABOVE THE SEA
         11.69f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.83f, // 100  LAST CUP
         12.59f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.84f, // 101  BOOKS AT CLOSING
          8.85f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.24f, // 102  LAST REP
         12.80f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.76f, // 103  THE QUIET POOL
         14.03f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.39f, // 104  LATE SHOW
         12.30f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.74f, // 105  FARMHOUSE SUPPER
         13.19f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.81f, // 106  FIREFLIES ON THE PATH
          8.98f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.95f, // 107  ARCADE AFTER DARK
         13.62f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.55f, // 108  AFTER THE EXHIBITION
         13.12f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.59f, // 109  HOTEL LOBBY AT NIGHT
         12.61f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.64f, // 110  EMPTY CLASSROOMS
         12.70f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.78f, // 111  CONSTELLATIONS
          9.32f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.56f, // 112  SATURDAY ON ELM
          6.90f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.75f, // 113  SUNDAY STREET FAIR
          8.40f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.70f, // 114  BRUNCH TABLE
          9.51f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.60f, // 115  WEEKEND BOOK CLUB
          6.37f,   0.00f,  -0.35f,   0.38f,   1.00f,   1.08f, // 116  THE FITNESS MEET
          8.81f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.62f, // 117  FAMILY SWIM
          9.22f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.52f, // 118  FESTIVAL MATINEE
          8.42f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.54f, // 119  THE PRODUCE FAIR
          9.71f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.60f, // 120  PICNIC IN THE PARK
          7.31f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.64f, // 121  SCOREBOARD SATURDAY
          9.93f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.47f, // 122  OPEN STUDIO
         10.24f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.32f, // 123  RESORT WEEKEND
          9.22f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.53f, // 124  COMMUNITY SCHOOL DAY
          9.73f,   0.00f,  -0.35f,   0.38f,   1.00f,   0.43f, // 125  SCIENCE OPEN HOUSE
          5.45f,  -0.83f,  -0.34f,   0.89f,   0.99f,  -0.21f, // 126  DUCK & COVER
         14.25f,  -0.27f,  -0.37f,   0.45f,   0.39f,   4.80f, // 127  YOU'RE A WINNER V9
    };
}
