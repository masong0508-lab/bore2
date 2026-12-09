package com.bore2.game;
import java.nio.file.Path;
import java.util.*;
public final class MeetupScanProbe {
  static long queriesBefore,queriesAfter,checks;
  static final class Counted implements MeetupPlan.Schedule,MeetupPlanCandidate.Schedule {
    final ResidentAgenda source;
    int reads;
    Counted(ResidentAgenda source){this.source=source;}
    public ResidentSchedule.Entry at(int day,int minute){reads++;return source.at(day,minute);}
    public int stableUntil(int day,int minute,ResidentSchedule.Entry entry){return source.stableUntil(day,minute,entry);}
  }
  record Fixture(int seed,int x,int y,ResidentSchedule.Grid grid,int[] homes){}
  static final ArrayList<Fixture> fixtures=new ArrayList<>();
  static void search(Fixture f,int contact,int weekday,int minute,int policy,boolean print){
    ResidentAgenda agenda=new ResidentAgenda(f.grid,f.seed,contact,contact,40,weekday);
    Counted before=new Counted(agenda),after=new Counted(agenda);
    ArrayList<String> first=new ArrayList<>(),second=new ArrayList<>();
    MobileContacts ledger=new MobileContacts();ledger.load(contact+",30,40,"+(policy==1?3:1)+","+(policy==2?minute:0)+",2");
    String unchanged=ledger.save();
    MeetupPlan old=MeetupPlan.find(contact,30,40,minute,before,key->{first.add("lot "+key);return f.grid.lot(ResidentSchedule.x(key),ResidentSchedule.y(key));},key->{first.add("route "+key);return policy==3?-1:6*ResidentSchedule.distance(ResidentSchedule.pack(f.x,f.y),key);},(d,m)->{first.add("budget "+d+" "+m);return ledger.nextConversationMinute(contact,d,m);});
    MeetupPlanCandidate candidate=MeetupPlanCandidate.find(contact,30,40,minute,after,key->{second.add("lot "+key);return f.grid.lot(ResidentSchedule.x(key),ResidentSchedule.y(key));},key->{second.add("route "+key);return policy==3?-1:6*ResidentSchedule.distance(ResidentSchedule.pack(f.x,f.y),key);},(d,m)->{second.add("budget "+d+" "+m);return ledger.nextConversationMinute(contact,d,m);});
    String a=old==null?null:old.save(f.seed),b=candidate==null?null:candidate.save(f.seed);
    if(!Objects.equals(a,b)||!first.equals(second)||!unchanged.equals(ledger.save()))throw new AssertionError("offer/callback/ledger mismatch");
    checks++;queriesBefore+=before.reads;queriesAfter+=after.reads;
    if(print)System.out.println("seed="+f.seed+" contact="+contact+" weekday="+weekday+" minute="+minute+" policy="+policy+" saved="+a+" reads="+before.reads+" -> "+after.reads+" callback_count="+first.size()+" routes="+first.stream().filter(s->s.startsWith("route ")).count());
  }
  public static void main(String[] args)throws Exception{
    try(Scanner s=new Scanner(Path.of(args[0]))){while(s.hasNextInt()){
      int seed=s.nextInt(),generation=s.nextInt();s.nextLong();int x=s.nextInt(),y=s.nextInt();int[] cells=new int[441];for(int i=0;i<441;i++)cells[i]=(int)s.nextLong();
      var grid=ResidentSchedule.Grid.create(x,y,10,cells);ArrayList<Integer> homes=new ArrayList<>();
      for(int Y=y-7;Y<=y+7;Y++)for(int X=x-7;X<=x+7;X++)if(ResidentSchedule.homeLot(grid.lot(X,Y)))homes.add(ResidentSchedule.pack(X,Y));
      fixtures.add(new Fixture(seed,x,y,grid,homes.stream().mapToInt(Integer::intValue).toArray()));
    }}
    Fixture first=fixtures.get(0);
    for(int home:new int[]{ResidentSchedule.pack(491,424),ResidentSchedule.pack(491,422)})for(int policy:new int[]{0,1,3})search(first,home,0,450,policy,true);
    for(Fixture f:fixtures){
      int cap=Math.min(f.homes.length,12);
      for(int i=0;i<cap;i++)for(int weekday=0;weekday<7;weekday++)for(int minute:new int[]{419,719,960,1300})for(int policy=0;policy<4;policy++)search(f,f.homes[i],weekday,minute,policy,false);
    }
    System.out.println("Native schedule matrix: "+checks+" identical saved offers and full external callback traces; schedule queries "+queriesBefore+" -> "+queriesAfter);
  }
}
