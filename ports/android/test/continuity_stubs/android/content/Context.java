package android.content;

import android.content.pm.ApplicationInfo;

public class Context {
    private final ApplicationInfo info=new ApplicationInfo();
    public ApplicationInfo getApplicationInfo(){return info;}
}
