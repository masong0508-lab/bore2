#!/usr/bin/env python3
"""Force real debug GL setup failures and keep playing through the 2D map."""
import json
import re
import subprocess
import time
from emulator_visual import adb, capture, wait_view, set_rotation, OUT, PACKAGE
from emulator_life import enter_game, nodes, open_tab, scroll_tap, text_tap, tap, state, wait_state


def phase(mode,step):
    (OUT/"gl-progress.json").write_text(json.dumps({"mode":mode,"phase":step},indent=2)+"\n")
    print("Android GL failure case",mode,step,flush=True)


def failure_evidence():
    # Request Java thread stacks without requiring the main thread to respond.
    try:
        pid=adb("shell","pidof",PACKAGE,timeout=10).decode().strip()
        if pid.isdigit():adb("shell","run-as",PACKAGE,"kill","-3",pid,timeout=10)
    except (subprocess.SubprocessError,OSError):pass
    for suffix,args in (
        ("logcat.txt",("logcat","-d","-t","1500")),
        ("activities.txt",("shell","dumpsys","activity","activities")),
        ("window.txt",("shell","dumpsys","window","windows")),
        ("png",("exec-out","screencap","-p")),
    ):
        try:(OUT/("gl-failure-"+suffix)).write_bytes(adb(*args,timeout=15))
        except (subprocess.SubprocessError,OSError) as error:print("GL diagnostic unavailable",suffix,error,flush=True)


def wait_map(failed=True):
    deadline=time.monotonic()+45
    while time.monotonic()<deadline:
        current=nodes()
        node=next((n for n in current if n.get("content-desc", "").startswith("San Boreas map.")),None)
        if node is not None:
            box=[int(x) for x in re.findall(r"\d+",node.get("bounds", ""))]
            unavailable=any("map remains usable" in n.get("text", "") for n in current)
            if len(box)==4 and box[2]-box[0]>100 and box[3]-box[1]>100 and (unavailable or not failed):
                if failed:
                    assert not any(n.get("text")=="Walk mode" for n in current),"walking control survived renderer failure"
                    places=open_tab("Places")
                    mode=next((n for n in places if n.get("text")=="3D"),None)
                    assert mode is not None and mode.get("enabled")=="false","failed renderer can still be enabled"
                    open_tab("Live")
                    return wait_map(False)
                return box,current
        time.sleep(.25)
    raise AssertionError("usable map did not replace failed renderer")


def start(mode=None):
    args=["shell","am","start","-W","-n",PACKAGE+"/.MainActivity"]
    if mode:args.extend(["--es","bore2.test.glFailure",mode])
    adb(*args)
    enter_game()


def main():
    results=[]
    for mode in ("shader","link","egl","surface"):
        phase(mode,"prepare healthy fixture")
        adb("shell","am","force-stop",PACKAGE)
        adb("shell","pm","clear",PACKAGE)
        set_rotation(0)
        start();wait_view(False)
        adb("shell","input","keyevent","3")
        before=wait_state(lambda s:s.get("seed")==1234)
        adb("shell","am","force-stop",PACKAGE)
        adb("logcat","-c")
        phase(mode,"launch forced failure")
        start(mode)
        pid=adb("shell","pidof",PACKAGE).strip()
        assert pid,"renderer failure terminated the application"
        phase(mode,"wait for usable fallback map")
        box,_=wait_map()
        (OUT/("gl-"+mode+"-map.png")).write_bytes(adb("exec-out","screencap","-p"))
        # Select the block immediately east of the map center through touch.
        x,y,X,Y=box;side=min(X-x,Y-y);cell=side/17
        adb("shell","input","tap",str(round((x+X)/2+cell)),str(round((y+Y)/2)))
        expected="Block %d, %d"%(before["x"]+1,before["y"])
        deadline=time.monotonic()+10
        while not any(n.get("content-desc", "").startswith("San Boreas map.")
                      and expected in n.get("content-desc", "") for n in nodes()):
            assert time.monotonic()<deadline,"map touch did not select adjacent block"
            time.sleep(.2)
        scroll_tap("Find places");text_tap("Homes to rent")
        label=tap(lambda s:re.search(r"(\d+) blocks away$",s) is not None,"generated home on fallback map")
        assert int(re.search(r"(\d+) blocks away$",label).group(1))>0,"fixture must exercise travel"
        phase(mode,"travel on fallback map")
        scroll_tap("Travel here")
        arrived=wait_state(lambda s:s.get("trips",0)==before["trips"]+1)
        assert arrived["funds"]==before["funds"] and arrived["seed"]==before["seed"],(mode,before,arrived)
        assert arrived["minute"]>before["minute"],(mode,before,arrived)
        assert (arrived["lifeX"],arrived["lifeY"])!=(before["lifeX"],before["lifeY"]),(mode,before,arrived)
        wait_map(False)
        phase(mode,"rotate fallback map")
        set_rotation(1);wait_map(False)
        (OUT/("gl-"+mode+"-landscape.png")).write_bytes(adb("exec-out","screencap","-p"))
        log=adb("logcat","-d","-s","BoreRenderer:W","AndroidRuntime:E").decode(errors="replace")
        (OUT/("gl-"+mode+"-logcat.txt")).write_text(log)
        assert adb("shell","pidof",PACKAGE).strip()==pid,"map operations restarted the failed app"
        # Android's mandatory pre-handler logs a GL-thread exception before the
        # view-specific handler can contain it. Only the intentional EGL error
        # may reach that boundary; actual process/UI survival is checked above.
        fatal=re.findall(r"FATAL EXCEPTION: ([^\r\n]+)",log)
        if mode=="egl":
            assert len(fatal)<=1 and all(name.startswith("GLThread ") for name in fatal),(mode,log)
            assert not fatal or "Forced EGL configuration failure" in log,(mode,log)
        else:assert not fatal,(mode,log)
        if mode=="surface":
            assert "Forced EGL window surface rejection" in log,(mode,"did not exercise EGL_NO_SURFACE",log)
            assert "EGL surface produced no frame" in log,(mode,"did not exercise the frame deadline",log)
        assert log.count("3D renderer unavailable")==1,(mode,"failure should be reported once",log)
        phase(mode,"save and relaunch")
        adb("shell","input","keyevent","3")
        adb("shell","am","force-stop",PACKAGE)
        set_rotation(0);start();wait_map(False)
        restored=state()
        for key in ("seed","worldGeneration","lifeX","lifeY","minute","funds","trips","energy","food"):
            assert restored[key]==arrived[key],(mode,key,restored,arrived)
        # A cold activity may try GL again; a debug injection must never persist.
        phase(mode,"retry healthy 3D")
        scroll_tap("3D");open_tab("Live")
        capture("gl-"+mode+"-retry",*wait_view(False))
        results.append({"mode":mode,"same_process":True,"map_touch":True,"travel":True,"rotation":True,"save_reload":True,"fresh_gl_retry":True})
        print("Android GL failure fallback PASS",mode,arrived,flush=True)
    (OUT/"gl-failure-results.json").write_text(json.dumps(results,indent=2)+"\n")
    phase("all","complete")


if __name__=="__main__":
    try:main()
    except Exception:
        failure_evidence()
        raise
