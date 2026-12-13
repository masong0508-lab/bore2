#!/usr/bin/env python3
"""Reject unreachable farm transactions and discard interrupted action rewards.

The farm handler, approach/path functions, social arrival and timed completion
are extracted verbatim from main.c. Notification consumers are observed at the
fixture boundary; this does not reproduce the implementation in a model.
"""
import argparse
from pathlib import Path
from ds_sim_fixture import fixture, compile_run

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source', type=Path)
args = parser.parse_args()

TESTS = r'''
typedef struct {
 Sim member[SIM_MAX]; TrState traits[SIM_MAX];
 int money, event[SIM_MAX][EV_N], life_event[SIM_MAX][WN_N];
 u32 random; u8 crops[12], flags[17]; u16 stock[16];
} FarmState;
static FarmState farm_state(void){
 FarmState s;memset(&s,0,sizeof s);
 memcpy(s.member,sims,sizeof sims);memcpy(s.traits,dtr,sizeof dtr);
 s.money=funds;s.random=fm_rs;memcpy(s.event,events,sizeof events);memcpy(s.life_event,life_events,sizeof life_events);
 memcpy(s.crops,fm_n,4);memcpy(s.crops+4,fm_g,4);memcpy(s.crops+8,fm_dry,4);
 u8 flags[]={fm_wet,fm_hens,fm_cows,fm_fed,fm_fert,fm_fz,fm_pest,fm_up,fm_wc,fm_ordk,fm_ordq,fm_ordt,fm_fair,fm_cdone,fm_cday,0,0};memcpy(s.flags,flags,sizeof flags);
 memcpy(s.stock,fm_stock,sizeof fm_stock);s.stock[4]=fm_egg;s.stock[5]=fm_milk;s.stock[6]=fm_pe;s.stock[7]=fm_pm;s.stock[8]=fm_built;s.stock[9]=fm_last;memcpy(s.stock+10,fsk,sizeof fsk);return s;
}
static int farm_char(int code){return code<110?0xDB:code<=FC_FEEDH?0xDC:code<=FC_FEEDC?0xDD:0xDE;}
static void farm_setup(int code,int block){
 reset();farm_reset();fm_rs=12345;at(0,3,4);put(PS1ID[farm_char(code)]-1,4,4,0);
 if(block)sealed(4,4,0);
 if(code==FC_HARV){fm_n[0]=2;fm_g[0]=3;}
 if(code==FC_WATER)fm_n[0]=2;
 if(code==FC_SPRAY){fm_n[0]=2;fm_pest=1;}
 if(code==FC_FEEDH)fm_hens=1;
 if(code==FC_FEEDC)fm_cows=1;
 if(code==FC_EGGS)fm_pe=3;
 if(code==FC_MILK)fm_pm=4;
 if(code==FC_SELL)fm_stock[0]=3;
 if(code==FC_ORDER){fm_ordk=0;fm_ordq=2;fm_ordt=3;fm_stock[0]=3;}
 if(code==FC_FAIR){fm_stock[3]=1;st_days=9;minutes=700;}
 if(code==FC_EAT){fm_stock[1]=2;sims[0].need[0]=10;}
}
static void rejected_farm(void){
 const int code[]={FC_PLANT,FC_PLANT+1,FC_PLANT+2,FC_PLANT+3,FC_WATER,FC_HARV,FC_SPRAY,FC_HEN,FC_COW,FC_FEEDH,FC_FEEDC,FC_EGGS,FC_MILK,FC_SELL,FC_ORDER,FC_FAIR,FC_FERT,FC_UP,FC_EAT};
 for(unsigned k=0;k<sizeof code/sizeof code[0];k++){
  farm_setup(code[k],1);FarmState before=farm_state();farm_do(code[k],0,0);FarmState after=farm_state();
  CHECK(!memcmp(&before,&after,sizeof before),"unreachable farm request preserves money/crops/stock/flags/skill/needs/events/RNG/action");
  CHECK(strstr(message,"No clear way")!=0,"unreachable farm refusal is not overwritten by success");
 }
 const int actor[]={-1,SIM_MAX,2,0,0,0,0};const int object[]={0,0,0,-1,1,0,0};
 for(int k=0;k<7;k++){
  farm_setup(FC_FERT,0);if(k==5)objs[0].c=2;if(k==6)slv[0]=1;
  FarmState before=farm_state();farm_do(FC_FERT,actor[k],object[k]);FarmState after=farm_state();
  CHECK(!memcmp(&before,&after,sizeof before),"invalid actor/object/type/storey rejects before farm mutation");
 }
 farm_setup(FC_FERT,0);sims[0].age=0;FarmState before=farm_state();farm_do(FC_FERT,0,0);FarmState after=farm_state();
 CHECK(!memcmp(&before,&after,sizeof before),"age-ineligible actor cannot transact at farm furniture");
 farm_setup(FC_PLANT,0);funds=0;before=farm_state();farm_do(FC_PLANT,0,0);after=farm_state();
 CHECK(!memcmp(&before,&after,sizeof before)&&strstr(message,"wallet")!=0,"insufficient funds leaves pending action and all farm data untouched");
 farm_setup(FC_LEDGER,1);farm_do(FC_LEDGER,0,0);CHECK(farm_ui==1,"read-only ledger can be inspected without physical action");
 farm_setup(FC_NOORDER,1);before=farm_state();farm_do(FC_NOORDER,0,0);after=farm_state();
 CHECK(!memcmp(&before,&after,sizeof before)&&strstr(message,"Not enough")!=0,"informational order refusal is safe without walking");
}
static void accepted_farm(void){
 farm_setup(FC_PLANT,0);farm_do(FC_PLANT,0,0);CHECK(funds==998&&fm_n[0]==1&&fsk[0]==12&&sims[0].face==150&&sims[0].act==1,"reachable planting keeps existing immediate cost/crop/skill and duration");
 CHECK(sims[0].tx==3*16&&sims[0].ty==4*16,"farm action approaches a free neighboring cell");
 farm_setup(FC_WATER,0);farm_do(FC_WATER,0,0);CHECK(fm_wet==1&&fm_wc==1&&fsk[0]==10&&sims[0].need[2]==88&&sims[0].face==200,"reachable watering preserves energy/skill/wet semantics");
 farm_setup(FC_HARV,0);farm_do(FC_HARV,0,0);CHECK(!fm_n[0]&&fm_stock[0]>=4&&fm_stock[0]<=6&&fm_rs!=12345&&sims[0].face==260&&sims[0].need[2]==86&&life_events[0][WN_HARVEST]==1,"reachable harvesting keeps quantity/RNG/event and timed work");
 farm_setup(FC_SPRAY,0);farm_do(FC_SPRAY,0,0);CHECK(funds==997&&!fm_pest&&fsk[0]==15&&sims[0].face==120,"reachable spraying keeps price and duration");
 farm_setup(FC_HEN,0);farm_do(FC_HEN,0,0);CHECK(funds==960&&fm_hens==1&&fsk[0]==15&&sims[0].act==-1,"reachable hen purchase remains immediate");
 farm_setup(FC_COW,0);farm_do(FC_COW,0,0);CHECK(funds==750&&fm_cows==1&&fsk[0]==25,"reachable cow purchase preserves economy");
 farm_setup(FC_FEEDH,0);farm_do(FC_FEEDH,0,0);CHECK(funds==998&&fm_fed==1&&fsk[0]==8&&sims[0].face==120&&life_events[0][WN_ANIMALS]==1,"reachable hen feeding preserves reward");
 farm_setup(FC_FEEDC,0);farm_do(FC_FEEDC,0,0);CHECK(funds==995&&fm_fed==2&&fsk[0]==10&&sims[0].face==120,"reachable cow feeding preserves reward");
 farm_setup(FC_EGGS,0);farm_do(FC_EGGS,0,0);CHECK(fm_egg==3&&!fm_pe&&fsk[0]==15&&sims[0].act==-1,"reachable egg collection remains immediate");
 farm_setup(FC_MILK,0);farm_do(FC_MILK,0,0);CHECK(fm_milk==4&&!fm_pm&&fsk[0]==20&&sims[0].face==200,"reachable milk collection preserves stock and timed work");
 farm_setup(FC_SELL,0);farm_do(FC_SELL,0,0);CHECK(funds==1012&&!fm_stock[0]&&life_events[0][WN_FARMSELL]==1,"reachable sale keeps market income");
 farm_setup(FC_ORDER,0);farm_do(FC_ORDER,0,0);CHECK(funds==1016&&fm_stock[0]==1&&!fm_ordq&&!fm_ordt&&fsk[0]==25,"reachable order preserves payout and remaining stock");
 farm_setup(FC_FAIR,0);farm_do(FC_FAIR,0,0);CHECK(funds==1040&&!fm_stock[3]&&fm_fair==1&&fsk[0]==40&&fm_rs!=12345,"reachable fair preserves prize and RNG");
 farm_setup(FC_FERT,0);farm_do(FC_FERT,0,0);CHECK(funds==994&&fm_fert==1,"reachable fertilizer purchase preserves price");
 farm_setup(FC_UP,0);farm_do(FC_UP,0,0);CHECK(funds==600&&fm_up==1,"reachable farm upgrade preserves price");
 farm_setup(FC_EAT,0);farm_do(FC_EAT,0,0);CHECK(!fm_stock[1]&&sims[0].need[0]==10&&sims[0].face==150,"reachable meal consumes food but retains timed need gain");
 for(int t=1;t<180;t++)step(t);CHECK(sims[0].need[0]==50&&life_events[0][WN_EAT]==1,"reachable meal completes through ordinary progression");
}
static void interrupted_social(void){
 reset();at(0,3,4);at(1,4,4);
 sims[1].act=2;sims[1].act_left=300;sims[1].face=600;sims[1].act_amt=80;
 start_soc(0,1,S_SHARE);decline_social=1;
 CHECK(!arrive(0)&&sims[0].act==-1&&!sims[0].act_amt,"rejected request never begins a social refill");
 CHECK(sims[1].act==2&&sims[1].act_left==300&&sims[1].act_amt==80,"declined activity leaves recipient asleep");
 decline_social=0;
 for(int id=S_TEASE;id<=S_ARGUE;id++){
  reset();at(0,3,4);at(1,4,4);
  start_soc(0,1,id);CHECK(arrive(0)&&!sims[0].act_amt&&!sims[1].act_amt,"hostility pays no passive social progress");
 }
 const int item[]={16,0};
 for(int which=0;which<2;which++){
  reset();at(0,3,4);at(1,4,4);
  int id=item[which];if(which)for(int k=0;k<NITEM;k++)if(!strcmp(ITEMS[k].lab,"Read")){id=k;break;}
  put(id,5,4,0);sims[1].act=which?1:2;sims[1].act_obj=0;sims[1].act_amt=80;sims[1].act_left=300;sims[1].face=600;trg_arrive(1);
  int old_kind=trg_ak[1];CHECK(old_kind==(which?7:4),"fixture starts real read/sleep completion classification");
  sims[1].tx=sims[1].wx=8*16;sims[1].ty=sims[1].wy=8*16;
  start_soc(0,1,S_CHAT);CHECK(arrive(0)==1&&sims[0].act_amt==50,"nearby requested conversation begins");
  CHECK(sims[1].act==103&&sims[1].act_left==120&&sims[1].face==120&&sims[1].act_amt==0&&sims[1].act_obj==-1,"recipient gets complete new social duration and action");
  CHECK(trg_ak[1]==0&&trg_ah[1]==E_ACT_TALK&&sims[1].tgt==0&&sims[1].soc==S_CHAT,"recipient reclassifies hooks and target for social action");
  CHECK(sims[1].tx==sims[1].x&&sims[1].wx==sims[1].x&&sims[1].ty==sims[1].y&&sims[1].wy==sims[1].y,"interrupted destination cannot resume after conversation");
  for(int t=1;t<=120;t++)step(t);
  CHECK(sims[1].act==-1&&events[1][EV_SLEPT]==0&&events[1][EV_BOOKS]==0&&life_events[1][WN_SLEEP]==0,"interrupted old work never receives completion reward");
 }
 reset();at(0,3,4);put(16,4,4,0);sims[0].need[2]=5;start_act(&sims[0],0,-1);for(int t=1;t<300;t++)step(t);
 CHECK(events[0][EV_SLEPT]==1&&life_events[0][WN_SLEEP]==1&&sims[0].need[2]>=90,"uninterrupted sleep still earns ordinary completion");
}
int main(void){rejected_farm();accepted_farm();interrupted_social();printf("DS action integrity: %d checks, %d failures\n",checks,fails);return fails?1:0;}
'''

raise SystemExit(compile_run(fixture(args.source, farm=True) + TESTS))
