package android.util;

import java.util.ArrayList;
import java.util.List;

public class Log {
    public static final List<String> movement=new ArrayList<>();
    public static int d(String tag,String message){
        if("Bore2AI".equals(tag))movement.add(message);
        return 0;
    }
}
