#!/bin/bash
# ds_flow.sh : D82 scripted-input flow tests in melonDS (stylus and keys through the real screens; needs a dsrun and any mkp.sh build with its bore.elf next to bore.nds).
#   usage: OUT=/tmp/ds82f tools/dsbuild/mkp.sh; DSRUN=/tmp/dsrun bash ports/dsi/test/ds_flow.sh [builddir]
# 1. BUY + SAVE + LOAD: Live, Home menu, Furnish, the Chair row, Place (funds down by 90, one more thing), back to Live, menu > Save ("Game saved"), Game menu > Save and title, Continue directly into Live:
#    the funds and the things are what they were saved with.
# 2. JOB: Activities menu > Career, pick the first job (hired), the Activities menu again, Go to work: "Good shift", paid ($80), the shift took six hours of the clock.
# Prints the numbers and PASS / FAIL.
D=${1:-/tmp/ds82f}; RUN=${DSRUN:-/tmp/dsrun}; ELF=$D/bore.elf
sym() { llvm-nm "$ELF" | grep " $1\$" | cut -d' ' -f1; }
M="$(sym funds),$(sym nobj),$(sym minutes)"
last() { DBGMEM=$M BORE_SAV=$D/flow.sav $RUN $D/bore.nds $1 $D/flow.ppm "$2" 2>&1 | grep "^f" | tail -1; }
LIVE="100-103:1:-1,-1;120-123:1:-1,-1;140-143:8:-1,-1;160-163:1:-1,-1;200-203:1:-1,-1"; MENU="128,180"
fail=0
rm -f "$D/flow.sav"
after_home=$(last 330 "$LIVE")
set -- ${after_home#*:}; wallet=$1
# 1
rm -f $D/flow.sav
S1="$LIVE;400-403:0:$MENU;440-443:0:128,74;500-503:0:128,108;540-542:1:-1,-1;600-603:8:-1,-1;640-643:0:$MENU;660-663:0:218,26;680-683:0:128,50"
a=$(last 760 "$S1"); echo "after buy and save: $a"
# A fresh emulator process now opens Continue directly in Live. Keep the
# purchase from S1; do not replay an attempted second purchase on the saved lot.
S2="100-103:1:-1,-1;400-403:0:$MENU;440-443:0:218,26;480-483:0:128,122;600-603:1:-1,-1"
b=$(last 1100 "$S2"); echo "after title > continue: $b"
set -- ${a#*:}; fa=$1; na=$2; set -- ${b#*:}; fb=$1; nb=$2
if [ "$fa" = "$((wallet - 90))" ] && [ "$fb" = "$fa" ] && [ "$na" = "$nb" ] && [ "$na" -gt 0 ]; then echo "FLOW buy/save/load PASS (funds $fb, things $nb)"; else echo "FLOW buy/save/load FAIL"; fail=1; fi
# 2
rm -f $D/flow.sav
S3="$LIVE;400-403:0:$MENU;420-423:0:158,26;440-443:0:128,50;480-483:0:100,32;540-543:0:$MENU;580-583:0:128,50;620-623:0:70,122"
c=$(last 700 "$S3"); echo "after job: $c"
set -- ${c#*:}; fc=$1; mc=$3
if [ "$fc" = "$((wallet + 80))" ] && [ "$mc" -gt 1000 ]; then echo "FLOW job PASS (paid $((fc - wallet)), clock $mc)"; else echo "FLOW job FAIL"; fail=1; fi
exit $fail
