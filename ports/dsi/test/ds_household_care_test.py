#!/usr/bin/env python3
"""Housemates use the real DS catalog, path planner and timed action loop."""
import argparse
from pathlib import Path
from ds_sim_fixture import fixture, compile_run

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source',type=Path)
args=parser.parse_args()

TESTS=r'''
static void recovery(void){
 static const int need[]={0,2,4,5,1},item[]={11,16,18,32,8};
 for(int k=0;k<5;k++){
  reset();at(1,3,4);put(item[k],4,4,0);sims[1].need[need[k]]=20;
  step(91);CHECK(sims[1].act==need[k]&&sims[1].act_obj==0,"idle housemate chooses real item for low need");
  for(int t=92;t<400;t++)step(t);
  CHECK(sims[1].need[need[k]]>20,"ordinary care reaches and restores its need");
  CHECK(sims[0].act==-1&&sims[0].need[need[k]]==90,"care does not take over controlled member");
 }
 reset();put(11,4,4,0);put(16,6,4,0);put(18,8,4,0);at(1,3,4);
 sims[1].need[0]=sims[1].need[2]=sims[1].need[4]=20;step(91);
 CHECK(sims[1].act==0,"hunger wins equal low-need priority");
 reset();put(11,4,4,0);put(16,6,4,0);put(18,8,4,0);at(1,3,4);
 sims[1].need[0]=30;sims[1].need[2]=sims[1].need[4]=20;step(91);
 CHECK(sims[1].act==2,"energy wins bladder tie after a healthier hunger");
 reset();put(18,4,4,0);put(32,6,4,0);put(8,8,4,0);at(1,3,4);
 sims[1].need[4]=sims[1].need[5]=sims[1].need[1]=20;step(91);
 CHECK(sims[1].act==4,"bladder wins hygiene and fun ties");
 reset();put(11,4,4,0);put(32,6,4,0);at(1,3,4);sims[1].need[0]=30;sims[1].need[5]=10;step(91);
 CHECK(sims[1].act==5,"lower hygiene outranks a less urgent hunger");
 reset();at(1,3,4);put(8,4,4,0);put(11,3,5,0);sims[1].need[0]=12;sims[1].need[1]=1;step(91);
 CHECK(sims[1].act==0&&sims[1].act_obj==1,"eat before playing when hungry and bored");
 int played=0;
 for(int t=92;t<2000;t++){
  step(t);
  if(sims[1].act==1){played=1;break;}
 }
 CHECK(played&&sims[1].need[0]>12,"return to entertainment after eating");
 reset();at(1,3,4);put(8,4,4,0);put(11,3,5,0);sims[1].need[0]=42;sims[1].need[1]=1;step(91);
 CHECK(sims[1].act==1,"extreme boredom may outrank a mild appetite");
 reset();put(11,4,4,0);sims[1].need[0]=45;step(91);CHECK(sims[1].act==-1,"healthy threshold retains wandering without unnecessary food");
}
static void ownership(void){
 reset();put(11,4,4,0);sims[0].need[0]=20;sims[1].age=0;step(128);
 CHECK(sims[0].act==-1&&sims[0].x==sims[0].tx,"controlled resident remains manual");
 reset();put(11,4,4,0);sims[1].age=0;sims[1].need[0]=20;step(91);CHECK(sims[1].act==-1,"baby never starts ordinary furniture care");
 reset();put(28,4,4,0);sims[1].age=4;sims[1].need[0]=20;step(91);CHECK(sims[1].act==-1,"toddler cannot use a stove excluded by its age mask");
 reset();put(11,4,4,0);sims[1].age=9;sims[1].need[0]=20;step(91);CHECK(sims[1].act==0,"age-allowed child can choose fridge");
 reset();put(11,4,4,1);sims[1].need[0]=20;step(91);CHECK(sims[1].act==-1,"care does not reach furniture on another storey");
 reset();put(11,4,4,1);slv[1]=1;sims[1].need[0]=20;step(91);CHECK(sims[1].act==0,"care uses reachable furniture on resident storey");
 reset();put(11,4,4,0);sims[1].need[0]=20;sims[1].tx=9*16;sims[1].wx=4*16;step(91);
 CHECK(sims[1].act==-1&&sims[1].tx==9*16&&care_attempts==0,"manual walk owns pending destination");
 reset();put(11,4,4,0);sims[1].need[0]=20;sims[1].act=5;sims[1].act_left=70;sims[1].face=70;sims[1].act_amt=30;step(91);
 CHECK(sims[1].act==5&&sims[1].act_left==69&&care_attempts==0,"care preserves active manual work");
 reset();put(11,4,4,0);sims[1].need[0]=20;sims[1].act=0;sims[1].act_obj=0;sims[1].tx=3*16;sims[1].ty=4*16;step(91);
 CHECK(sims[1].act==0&&care_attempts==0,"pending interaction is not reselected by care");
 reset();put(11,4,4,0);put(11,8,4,0);sims[1].need[0]=20;sims[0].act=0;sims[0].act_obj=0;sims[0].act_left=100;sims[0].face=100;
 step(91);CHECK(sims[1].act==0&&sims[1].act_obj==1,"another member's occupied item is reserved");
 reset();put(11,4,4,0);put(11,8,4,0);sims[1].need[0]=20;sims[0].act=0;sims[0].act_obj=0;sims[0].tx=4*16;sims[0].ty=3*16;
 step(91);CHECK(sims[1].act==0&&sims[1].act_obj==1,"queued item use reserves before arrival");
 reset();put(11,4,4,0);sims[0].act_obj=0;sims[1].need[0]=20;step(91);
 CHECK(sims[1].act==0,"stale item index on idle member is not a reservation");
 obj_delete(0);int before=sims[1].need[0];for(int t=92;t<300;t++)step(t);
 CHECK(sims[1].need[0]==before&&sims[1].act==-1,"removed queued care item cannot award need gain");
 reset();nsim=3;put(11,4,4,0);put(11,8,4,0);sims[1].need[0]=sims[2].need[0]=20;
 for(int t=1;t<=128;t++)step(t);
 CHECK(sims[1].act==0&&sims[2].act==0&&sims[1].act_obj!=sims[2].act_obj,"staggered members claim different objects");
}
static void blocked_and_bounded(void){
 reset();at(1,3,4);put(11,4,4,0);sealed(4,4,0);put(11,8,4,0);sims[1].need[0]=20;step(91);
 CHECK(sims[1].act==0&&sims[1].act_obj==1,"farther reachable fridge survives blocked nearest item");
 CHECK(care_attempts<=2,"two actual start attempts per decision");
 reset();at(1,3,4);put(11,4,4,0);sealed(4,4,0);put(32,8,4,0);sims[1].need[0]=10;sims[1].need[5]=20;step(91);
 CHECK(sims[1].act==5,"blocked primary need falls through to another low need");
 for(int phase=0;phase<8;phase++){
  reset();at(1,1,1);put(11,3,3,0);sealed(3,3,0);put(11,4,3,0);sealed(4,3,0);put(11,5,3,0);sealed(5,3,0);put(11,10,10,0);sims[1].need[0]=20;
  int started=0;
  /* Ordinary movement is allowed between failed decisions; do not call
   * only the care helper at consecutive idealized cadence boundaries. */
  for(int t=1+phase*128;t<=8192+phase*128;t++){step(t);if(sims[1].act==0){started=1;break;}}
  CHECK(started,"rotating fallback survives skipped cadence and wandering");
 }
 reset();sims[1].need[0]=20;for(int t=1;t<512;t++)step(t);CHECK(sims[1].act==-1&&care_attempts==0,"empty lot has no care action or path attempt");
 reset();at(1,1,1);for(int k=0;k<400;k++)put(11,4,4,0);
 /* The item's own four edges are open, but the surrounding room is sealed.
  * Each rejected neighbor really reaches the production BFS boundary. */
 for(int x=2;x<10;x++)hwl[2][x]=hwl[10][x]=1;
 for(int y=2;y<10;y++)vwl[y][2]=vwl[y][10]=1;
 sims[1].need[0]=20;step(91);
 CHECK(care_attempts==2&&path_searches>=4&&path_searches<=16,"400 entries retain two approach attempts even when each must search a sealed room");
}
static void specials(void){
 const int ch[]={0xDB,0xDC,0xDD,0xDE,'s','!','y','B','@','+',0xBE,0xBF,0xC0,0xC3,0xC4,0xC5,0x89,0x8A,0x85,0x87,0x84,0x8D,0x86,0x88,0x8C,0x8B,'a'};
 for(unsigned k=0;k<sizeof ch/sizeof ch[0];k++){
  reset();zone=Z_ISLAND;in_arcade_flag=1;int id=PS1ID[ch[k]]-1;if(id<0)continue;put(id,4,4,0);for(int n=0;n<6;n++)sims[1].need[n]=20;
  step(91);CHECK(sims[1].act==-1&&care_attempts==0&&funds==1000,"care excludes special actions and charges");
 }
 reset();put(69,4,4,0);sims[1].need[3]=20;step(91);CHECK(sims[1].act==-1,"care does not initiate social or phone actions");
}
static void timing(void){
 reset();put(11,4,4,0);sims[1].need[0]=20;menu_open=1;run_ticks(500,4);
 CHECK(sims[1].act==-1&&live_pacing.ticks==0,"paused menu prevents care and world advance");menu_open=0;run_ticks(91,7);CHECK(sims[1].act==0,"care resumes at active cadence after menu closes");
 Sim expected[SIM_MAX];DsPacing expected_p;int expected_m;
 for(int fast=1;fast<=3;fast++){
  reset();put(11,4,4,0);sims[1].need[0]=20;speed=fast;run_ticks(1536/fast,fast==1?1:4);
  if(fast==1){memcpy(expected,sims,sizeof sims);expected_p=live_pacing;expected_m=minutes;}
  else CHECK(!memcmp(expected,sims,sizeof sims)&&!memcmp(&expected_p,&live_pacing,sizeof live_pacing)&&expected_m==minutes,"1x 2x 3x batching preserves exact household outcome");
 }
 reset();put(11,4,4,0);sims[1].need[0]=20;run_ticks(90,3);Sim before[SIM_MAX];memcpy(before,sims,sizeof sims);unsigned char saved[DS_PACING_SAVE_SIZE];ds_pacing_pack(&live_pacing,saved,sizeof saved);int clock=minutes;
 run_ticks(1446,2);memcpy(expected,sims,sizeof sims);expected_p=live_pacing;expected_m=minutes;
 memcpy(sims,before,sizeof sims);minutes=clock;ds_pacing_restore(&live_pacing,saved,sizeof saved,o_day);run_ticks(1446,7);
 CHECK(!memcmp(expected,sims,sizeof sims)&&!memcmp(&expected_p,&live_pacing,sizeof live_pacing)&&expected_m==minutes,"restored active phase preserves care choice and simulation");
}
int main(void){recovery();ownership();blocked_and_bounded();specials();timing();printf("DS household care: %d checks, %d failures; max start attempts=%d paths=%d\n",checks,fails,max_care_attempts,max_path_searches);return fails?1:0;}
'''

raise SystemExit(compile_run(fixture(args.source)+TESTS))
