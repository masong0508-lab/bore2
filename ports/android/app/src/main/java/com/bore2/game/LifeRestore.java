package com.bore2.game;

import java.util.HashMap;
import java.util.Map;

/** A failed persistent write must not leave the imported preference snapshot in memory. */
final class LifeRestore {
    interface Store {
        Map<String,Object> read();
        boolean write(Map<String,Object> values);
    }
    enum Result {SUCCESS,PREVIOUS_RESTORED,STORAGE_FAILED}
    private LifeRestore(){}
    static Result apply(Store store,Map<String,Object> replacement) {
        Map<String,Object> previous=new HashMap<>(store.read());
        try {if(store.write(replacement))return Result.SUCCESS;}
        catch(RuntimeException failedWrite) { /* Some stores update memory before reporting failure. */ }
        try {if(store.write(previous))return Result.PREVIOUS_RESTORED;}
        catch(RuntimeException failedRollback) { /* Caller must report that durability is unconfirmed. */ }
        return Result.STORAGE_FAILED;
    }
}
