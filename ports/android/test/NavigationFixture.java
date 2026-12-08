package com.bore2.game;

import java.io.PrintWriter;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Scanner;
import java.util.function.IntUnaryOperator;

/** Select generated layouts, identities, real routes and both meetup control windows. */
public final class NavigationFixture {
    private static int[][] stations(InteriorPlan plan) {
        int[][] stations = new int[plan.actionCount()][4];
        for (int slot = 0; slot < stations.length; slot++) {
            for (int d = 0; d < 4; d++) {
                int cell = InteriorPlan.neighbor(plan.objects[slot], d);
                stations[slot][d] = plan.canUse(cell, slot) ? cell : -1;
            }
        }
        return stations;
    }

    private static String meeting(String executable, int seed, int generation, int x, int y,
                                  int member, ResidentSchedule.Grid grid) throws Exception {
        Process routes = new ProcessBuilder(executable).start();
        try (PrintWriter request = new PrintWriter(routes.getOutputStream(), true);
             Scanner reply = new Scanner(routes.getInputStream())) {
            request.println(seed+" "+generation+" "+x+" "+y);
            HashMap<Integer,Integer> costs = new HashMap<>();
            IntUnaryOperator travel = key -> costs.computeIfAbsent(key, dest -> {
                int X=ResidentSchedule.x(dest), Y=ResidentSchedule.y(dest);
                request.println(X+" "+Y);
                int[] route = new int[Math.max(0, reply.nextInt())];
                for (int i=0; i<route.length; i++) route[i]=(int)reply.nextLong();
                return LifeRules.validRoute(x,y,X,Y,route)?LifeRules.travelMinutes(route.length):-1;
            });
            for (int Y=y-3; Y<=y+3; Y++) for (int X=x-3; X<=x+3; X++) {
                int key=ResidentSchedule.pack(X,Y);
                if (key==member || key==ResidentSchedule.pack(x,y) || !LifeRules.isHome(grid.lot(X,Y))) continue;
                MeetupPlan.Schedule schedule=(d,m)->grid.located(seed,key,d%7,m);
                IntUnaryOperator lot=k->grid.lot(ResidentSchedule.x(k),ResidentSchedule.y(k));
                MeetupPlan today=MeetupPlan.find(key,60,5,480,schedule,lot,travel);
                MobileContacts contacts=new MobileContacts();
                String exhausted=key+",60,5,3,405,2";
                contacts.load(exhausted);
                MeetupPlan tomorrow=MeetupPlan.find(key,60,5,480,schedule,lot,travel,
                    (d,m)->contacts.nextConversationMinute(key,d,m));
                if (!contacts.save().equals(exhausted)) throw new AssertionError("planning mutated contact");
                if (today==null || today.day!=5 || tomorrow==null || tomorrow.day!=6) continue;
                return ",\"contact\":"+key+",\"contact_name\":\""+new MobileContacts.Resident(seed,key).name
                    +"\",\"today_control\":\""+today.save(seed)+"\",\"tomorrow_control\":\""+tomorrow.save(seed)+"\"";
            }
            return null;
        } finally { routes.destroy(); }
    }

    public static void main(String[] args) throws Exception {
        try (Scanner input = new Scanner(Path.of(args[0]))) {
            while (input.hasNextInt()) {
                int seed=input.nextInt(), gen=input.nextInt(), x=input.nextInt(), y=input.nextInt();
                int member=input.nextInt(), floors=input.nextInt(), home=ResidentSchedule.pack(x,y);
                int[] route=new int[input.nextInt()], cells=new int[441], raw=new int[327];
                for (int[] series : new int[][]{route,cells,raw})
                    for (int i=0;i<series.length;i++) series[i]=(int)input.nextLong();
                ResidentSchedule.Grid grid=ResidentSchedule.Grid.create(x,y,10,cells);
                BuildingPlan building=BuildingPlan.create(raw,seed^home,floors,false);
                MobileContacts.Resident person=new MobileContacts.Resident(seed,member);
                if (building==null || building.count()<2 || person.trait!=10 || !Household.local(member,home)
                    || !LifeRules.isHome(grid.lot(ResidentSchedule.x(member),ResidentSchedule.y(member)))
                    || !LifeRules.validRoute(x,y,ResidentSchedule.x(member),ResidentSchedule.y(member),route)) continue;
                HomeCare care=new HomeCare();
                care.load("1,"+seed+","+home+","+member+",6,100,100,0,0,0",seed,home,member);
                int first=HomeRoutineView.intention(care,grid.locatedAt(seed,member,home,5,480),member,home,480,person.trait);
                care.clean();
                int next=HomeRoutineView.intention(care,grid.locatedAt(seed,member,home,5,510),member,home,510,person.trait);
                if (first!=HomeRoutine.CLEAN || next!=HomeRoutine.HOBBY) continue;
                boolean alone=true;
                for(int minute=480;minute<=510;minute++) {
                    var present=grid.snapshot(seed,x,y,0,5,minute,home,member);
                    present.removeIf(e -> e.phase==ResidentSchedule.SLEEP || e.phase==ResidentSchedule.COMMUTE);
                    if(present.size()!=1 || present.get(0).home!=member || present.get(0).phase!=ResidentSchedule.HOME) {
                        alone=false;
                        break;
                    }
                }
                if(!alone) continue;
                InteriorPlan p=building.floor(0);
                int[][] goals=stations(p);
                int sofa=p.slotFor(InteriorPlan.SOFA), desk=p.slotFor(InteriorPlan.HOBBY);
                int lo=18,hi=-1;
                boolean[] walkable=new boolean[InteriorPlan.N];
                for (int c=0;c<walkable.length;c++) {
                    walkable[c]=p.walkable(c);
                    if(p.floor(c)){lo=Math.min(lo,c%18);hi=Math.max(hi,c%18);}
                }
                int split=(lo+hi)/2, passages=0;
                for(int c=split;c<InteriorPlan.N;c+=18) if(p.canStep(c,c+1)) passages++;
                if(passages!=1) continue;
                String saved=HomeDecor.create(building,seed,home,"").save();
                int[] original=p.objects.clone();
                for(int at=0;at<walkable.length;at++) {
                    if(!walkable[at] || at==p.entry || at==building.landing) continue;
                    int origin=-1;
                    String transit=null;
                    boolean valid=true;
                    int[][] target={goals[desk]};
                    // Dialog focus events change the view's next tick. All four direction
                    // orders must begin at the sofa, require transit and reach the desk.
                    for(int phase=0;phase<4;phase++) {
                        IndoorCrowd crowd=IndoorCrowd.create(walkable,p.walls,goals,p.entry,building.landing,at,new int[]{member},p.objects[sofa]);
                        if(crowd.size()!=1 || !p.canUse(crowd.cell(0),sofa)) {valid=false;break;}
                        origin=crowd.cell(0);
                        for(int tick=phase;tick<phase+64;tick++)
                            if(crowd.advanceToward(at,p.entry,building.landing,goals,target,tick)==null) break;
                        if(p.canUse(crowd.cell(0),desk)) {valid=false;break;}
                        crowd=IndoorCrowd.create(walkable,p.walls,goals,p.entry,building.landing,at,new int[]{member},p.objects[sofa]);
                        transit=null;
                        for(int tick=phase;tick<phase+64;tick++) {
                            IndoorCrowd.Step step=crowd.advanceTowardWithTransit(at,p.entry,building.landing,goals,target,tick);
                            if(step==null) break;
                            if(step.hops()>1 && (step.from%18<=split)!=(step.to%18<=split)) {
                                int[] path=new int[step.hops()+1];
                                for(int i=0;i<path.length;i++) path[i]=step.cellAt(i);
                                transit=Arrays.toString(path);
                            }
                        }
                        if(transit==null || !p.canUse(crowd.cell(0),desk)) {valid=false;break;}
                    }
                    if(!valid) continue;
                    String meetup=meeting(args[1],seed,gen,x,y,member,grid);
                    if(meetup==null) continue;
                    int[] clear=new int[InteriorPlan.N];int count=0;
                    for(int i=0;i<clear.length;i++)if(walkable[i])clear[count++]=i;
                    System.out.println("{\"seed\":"+seed+",\"generation\":"+gen+",\"home\":"+home+",\"member\":"+member+
                        ",\"name\":\""+person.name+"\",\"entry\":"+p.entry+",\"stairs\":"+building.landing+",\"player\":"+at+
                        ",\"host_path\":"+transit+",\"raw_interior\":"+Arrays.toString(raw)+",\"original_objects\":"+Arrays.toString(original)+",\"decor\":\""+saved+"\",\"origin\":"+origin+",\"split\":"+split+",\"stations\":"+Arrays.deepToString(goals)+
                        ",\"walkable\":"+Arrays.toString(Arrays.copyOf(clear,count))+",\"walls\":"+Arrays.toString(p.walls)+
                        ",\"clean_label\":\""+HomeRoutine.label(first)+"\",\"hobby_label\":\""+HomeRoutine.label(next)+"\""+meetup+"}");
                    return;
                }
            }
        }
        throw new AssertionError("No generated cross-room clean-to-hobby household and meetup control");
    }
}
