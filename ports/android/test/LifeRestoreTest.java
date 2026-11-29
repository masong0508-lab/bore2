package com.bore2.game;

import java.util.HashMap;
import java.util.Map;

/** Preference writes can fail after changing memory; never leave that imported memory active. */
public final class LifeRestoreTest {
    private static int checks;
    private static Map<String,Object> life(int funds,String name) {
        Map<String,Object> values=new HashMap<>();values.put("funds",funds);values.put("avatarName",name);return values;
    }
    private static void check(boolean value,String label) {checks++;if(!value)throw new AssertionError(label);}
    private static final class Store implements LifeRestore.Store {
        final Map<String,Object> memory=new HashMap<>();
        int calls;final boolean first,second,throwAfterFirst;
        Store(boolean first,boolean second,boolean throwAfterFirst) {
            memory.putAll(life(781,"Before"));this.first=first;this.second=second;this.throwAfterFirst=throwAfterFirst;
        }
        public Map<String,Object> read(){return memory;}
        public boolean write(Map<String,Object> values) {
            // Model the platform's memory-before-disk ordering, not just a false return.
            memory.clear();memory.putAll(values);calls++;
            if(calls==1&&throwAfterFirst)throw new IllegalStateException("write failed after memory update");
            return calls==1?first:second;
        }
    }
    public static void main(String[] args) {
        Map<String,Object> restored=life(9876,"After");
        Store success=new Store(true,true,false);
        check(LifeRestore.apply(success,restored)==LifeRestore.Result.SUCCESS,"successful replacement");
        check(success.memory.equals(restored)&&success.calls==1,"successful write must not roll back");

        Store failed=new Store(false,true,false);
        check(LifeRestore.apply(failed,restored)==LifeRestore.Result.PREVIOUS_RESTORED,"failed disk write reported");
        check(failed.memory.equals(life(781,"Before")),"old values retained despite aliased read map");

        Store threw=new Store(false,true,true);
        check(LifeRestore.apply(threw,restored)==LifeRestore.Result.PREVIOUS_RESTORED,"exception also rolls back");
        check(threw.memory.equals(life(781,"Before")),"exception cannot leave imported values active");

        Store persistentFailure=new Store(false,false,false);
        check(LifeRestore.apply(persistentFailure,restored)==LifeRestore.Result.STORAGE_FAILED,"second disk failure distinguished");
        check(persistentFailure.memory.equals(life(781,"Before")),"rollback still restores platform memory");

        Store missing=new Store(false,true,false);missing.memory.remove("avatarName");
        check(LifeRestore.apply(missing,restored)==LifeRestore.Result.PREVIOUS_RESTORED,"missing value rollback");
        check(!missing.memory.containsKey("avatarName")&&missing.memory.get("funds").equals(781),"missing keys not invented on rollback");
        System.out.println("LifeRestoreTest PASS "+checks+" transaction checks");
    }
}
