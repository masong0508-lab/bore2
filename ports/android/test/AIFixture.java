package com.bore2.game;

import java.nio.file.Path;
import java.util.Scanner;

/** Validate the native fixture using production identity, layout and schedule code. */
public final class AIFixture {
    private static String quote(String value) {
        return "\"" + value.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n") + "\"";
    }
    private static void verifyStep(ResidentSchedule.Grid grid,int seed,int home,int member,int trait,
                                   int day,int minute,String before,String expected) {
        String prefix="1,"+seed+","+home+","+member+",";
        HomeCare care=new HomeCare();care.load(prefix+before,seed,home,member);
        if(!care.save(seed,home,member).equals(prefix+before))throw new AssertionError("legacy fixture load");
        care.advance(day,minute,15,true,true,trait,(d,m)->{
            ResidentSchedule.Entry entry=grid.locatedAt(seed,member,home,d,m);
            return entry==null||entry.phase==ResidentSchedule.HOME&&entry.location!=home?HomeCare.AWAY:entry.phase;
        });
        if(!care.save(seed,home,member).equals(prefix+expected))throw new AssertionError("generated-world hourly effect: "+care.save(seed,home,member));
        HomeCare restored=new HomeCare();restored.load(care.save(seed,home,member),seed,home,member);
        if(!restored.save(seed,home,member).equals(prefix+expected))throw new AssertionError("household fixture reload");
    }
    public static void main(String[] args) throws Exception {
        try (Scanner input = new Scanner(Path.of(args[0]))) {
            while (input.hasNextInt()) {
                int seed=input.nextInt(), generation=input.nextInt(), x=input.nextInt(), y=input.nextInt();
                int member=input.nextInt(), floors=input.nextInt(), length=input.nextInt();
                if(length<=0||length>1089)throw new AssertionError("native route dimensions");
                int[] route=new int[length], cells=new int[441], raw=new int[327];
                for(int i=0;i<route.length;i++)route[i]=(int)input.nextLong();
                for(int i=0;i<cells.length;i++)cells[i]=(int)input.nextLong();
                for(int i=0;i<raw.length;i++)raw[i]=input.nextInt();
                int home=ResidentSchedule.pack(x,y);
                ResidentSchedule.Grid grid=ResidentSchedule.Grid.create(x,y,10,cells);
                BuildingPlan building=BuildingPlan.create(raw,seed^home,floors,false);
                MobileContacts.Resident person=new MobileContacts.Resident(seed,member);
                if(grid==null||building==null||building.count()<2||person.trait!=10||!Household.local(member,home))continue;
                if(!LifeRules.isHome(grid.lot(ResidentSchedule.x(member),ResidentSchedule.y(member))))continue;
                if(!LifeRules.validRoute(x,y,ResidentSchedule.x(member),ResidentSchedule.y(member),route))continue;
                ResidentSchedule.Entry before=grid.locatedAt(seed,member,home,5,525);
                ResidentSchedule.Entry after=grid.locatedAt(seed,member,home,5,540);
                ResidentSchedule.Entry workBefore=grid.locatedAt(seed,member,home,0,585);
                ResidentSchedule.Entry workAfter=grid.locatedAt(seed,member,home,0,600);
                if(before==null||after==null||before.phase!=ResidentSchedule.HOME||after.phase!=ResidentSchedule.HOME||
                   before.location!=home||after.location!=home||workBefore==null||workAfter==null||
                   workBefore.phase!=ResidentSchedule.WORK||workAfter.phase!=ResidentSchedule.WORK||
                   workBefore.location==home||workAfter.location!=workBefore.location)continue;
                Household household=new Household();
                String householdSave="1,"+seed+","+home+","+member;
                household.load(householdSave,seed,home,60,true);
                if(household.member()!=member)throw new AssertionError("real household load");
                verifyStep(grid,seed,home,member,person.trait,5,525,"6,100,100,0,0,0","0,89,92,1,0,1");
                verifyStep(grid,seed,home,member,person.trait,5,525,"30,15,20,0,0,0","33,12,52,0,1,2");
                verifyStep(grid,seed,home,member,person.trait,5,525,"30,15,100,0,0,0","33,37,92,0,0,3");
                verifyStep(grid,seed,home,member,person.trait,0,585,"6,100,100,0,0,0","6,92,92,0,0,0");
                int clean=HomeRoutine.choose(HomeCare.HOME,525,person.trait,100,100,6);
                int meal=HomeRoutine.choose(HomeCare.HOME,525,person.trait,20,15,30);
                int rest=HomeRoutine.choose(HomeCare.HOME,525,person.trait,100,15,30);
                if(HomeRoutine.choose(HomeCare.WORK,585,person.trait,100,100,6)!=HomeRoutine.IDLE)
                    throw new AssertionError("working resident has no household intention");
                System.out.println("{\"seed\":"+seed+",\"generation\":"+generation+",\"home_x\":"+x+",\"home_y\":"+y+
                    ",\"home\":"+home+",\"member\":"+member+",\"name\":"+quote(person.name)+",\"trait\":"+person.trait+
                    ",\"storeys\":"+building.count()+",\"entry\":"+building.floor(0).entry+",\"route_steps\":"+length+
                    ",\"workplace\":"+workAfter.location+",\"household\":"+quote(household.save(seed))+
                    ",\"clean_label\":"+quote(HomeRoutine.label(clean))+",\"meal_label\":"+quote(HomeRoutine.label(meal))+
                    ",\"rest_label\":"+quote(HomeRoutine.label(rest))+"}");
                return;
            }
        }
        throw new AssertionError("No real generated Neat household with home and work schedule windows");
    }
}
