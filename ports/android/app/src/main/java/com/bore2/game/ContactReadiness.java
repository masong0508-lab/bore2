package com.bore2.game;

/** Current conversation availability, using observed access and schedule data. */
record ContactReadiness(Block block,MobileContacts.ConversationBudget budget) {
    static final int ENERGY_COST=2;

    enum LocalAccess { PRESENT, ABSENT, APPROACH_RESIDENT }
    enum Block { READY, PHONE_FROM_HOME, ABSENT, APPROACH_RESIDENT, SLEEPING, COMMUTING, WORKING, LOW_ENERGY, CONTACT_BUDGET }

    static ContactReadiness evaluate(boolean phone,boolean atHome,LocalAccess local,
                                     ResidentSchedule.Entry schedule,MobileContacts.ConversationBudget budget,int energy){
        return new ContactReadiness(block(phone,atHome,local,schedule,budget,energy),budget);
    }

    private static Block block(boolean phone,boolean atHome,LocalAccess local,
                               ResidentSchedule.Entry schedule,MobileContacts.ConversationBudget budget,int energy){
        if(phone){
            if(!atHome)return Block.PHONE_FROM_HOME;
            if(budget.status()==MobileContacts.BudgetStatus.UNKNOWN_PHONE_CONTACT)return Block.CONTACT_BUDGET;
            if(schedule!=null){
                switch(schedule.phase){
                    case ResidentSchedule.SLEEP: return Block.SLEEPING;
                    case ResidentSchedule.COMMUTE: return Block.COMMUTING;
                    case ResidentSchedule.WORK: return Block.WORKING;
                }
            }
        }else{
            if(local==LocalAccess.ABSENT)return Block.ABSENT;
            if(local==LocalAccess.APPROACH_RESIDENT)return Block.APPROACH_RESIDENT;
        }
        if(energy<ENERGY_COST)return Block.LOW_ENERGY;
        return budget.ready()?Block.READY:Block.CONTACT_BUDGET;
    }

    boolean ready(){return block==Block.READY;}
}
