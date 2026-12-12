#!/usr/bin/env python3
"""Real APK UI regression: generated home, travel, lease, sleep, cook, reload."""
import re, subprocess, time
import xml.etree.ElementTree as ET
from emulator_visual import adb, wait_view, OUT, PACKAGE
from emulator_evidence import launcher_anr_close_button

# The outdoor action groups are real buttons in the lower tray. Keep dialog
# controls separate: e.g. "Wait" also confirms a duration in a modal.
TABS = {
    "Live": ("Home", "Find places", "Enter", "Character", "Travel here", "Walk mode", "Stop walking"),
    "Places": ("Center lot", "3D", "Map", "Zoom −", "Zoom +", "Capital", "My location"),
    "My day": ("Wait", "Activities", "Rest 1h", "Work shift", "Career", "Eat / cook", "Sleep", "Life goals"),
    "People": ("Meet locals", "Contacts", "Pet Center"),
    "Game": ("Music", "Life saves", "New life", "Crowds: moving", "Crowds: still",
             "Save now", "Save and title", "Settings", "How to play"),
}

def nodes():
    adb("shell","uiautomator","dump","/sdcard/bore-life-ui.xml")
    return list(ET.fromstring(adb("exec-out","cat","/sdcard/bore-life-ui.xml")).iter("node"))

def rect(node):
    box = tuple(map(int, re.findall(r"-?\d+", node.get("bounds", ""))))
    if len(box) == 4 and box[2] > box[0] >= 0 and box[3] > box[1] >= 0:
        return box

def control(snapshot, label):
    return next((n for n in snapshot if n.get("package") == PACKAGE and
                 n.get("text", "").casefold() == label.casefold() and rect(n)
                 and n.get("clickable") == "true" and n.get("enabled") == "true"), None)

def press(node):
    x, y, right, bottom = rect(node)
    adb("shell", "input", "tap", str((x+right)//2), str((y+bottom)//2))

def is_playing(node):
    # An upstairs save restores without a street exit until the player descends.
    return (node.get("package") == PACKAGE and node.get("clickable") == "true"
            and node.get("text") in ("Live", "Exit home", "Exit building", "Downstairs") and bool(rect(node)))

def save_screen(name, snapshot):
    png = adb("exec-out", "screencap", "-p")
    assert png.startswith(b"\x89PNG\r\n\x1a\n"), name
    (OUT / (name + ".png")).write_bytes(png)
    (OUT / (name + ".xml")).write_bytes(ET.tostring(snapshot[0], encoding="utf-8"))

def buy_first_home():
    deadline = time.monotonic() + 40
    while time.monotonic() < deadline:
        snapshot = nodes()
        listing = next((n for n in snapshot if n.get("package") == PACKAGE and rect(n)
                        and n.get("content-desc", "").endswith(". Review home")), None)
        if listing is not None:
            press(listing)
            text_tap("Buy and move in")
            return
        time.sleep(.25)
    raise AssertionError("No real home listing in Bore City")

def finish_first_life():
    text_tap("Next")
    text_tap("Review family")
    text_tap("Start life")
    buy_first_home()

def enter_game(*, shot=None, expected=None, resume=False):
    """Use the public title once on a cold launch. A warm resume must return directly."""
    deadline = time.monotonic() + 60
    snapshot = []
    chosen = None
    while time.monotonic() < deadline:
        try:
            snapshot = nodes()
        except (ET.ParseError, subprocess.CalledProcessError):
            time.sleep(.3)
            continue
        if snapshot:
            close = launcher_anr_close_button(snapshot[0])
            if close:
                save_screen("launcher-anr-title", snapshot)
                adb("shell", "input", "tap", *map(str, close))
                continue
        button = control(snapshot, "Continue")
        if button is None:
            button = control(snapshot, "Create a Bore")
        if button is not None:
            assert not resume, "The title interrupted a warm resume"
            if chosen is None:
                if shot:
                    save_screen(shot, snapshot)
                chosen = button.get("text")
                if expected:
                    assert chosen == expected, ("Unexpected start action", chosen, expected)
                press(button)
                if chosen == "Create a Bore":
                    finish_first_life()
                    deadline = time.monotonic() + 60
        elif (chosen is not None or resume) and any(map(is_playing, snapshot)):
            return chosen
        time.sleep(.25)
    if snapshot:
        save_screen("title-timeout", snapshot)
    raise AssertionError(("Could not enter gameplay through the start screen", chosen, resume))

def load_legacy_homeless_fixture():
    """Set up the installed rental-save regression after exercising real purchase."""
    from emulator_backup import read_preferences, write_preferences
    adb("shell", "am", "force-stop", PACKAGE)
    draft = read_preferences("world_preview")
    assert draft.get("ownsHome") and draft["funds"] < 250 and draft["homeX"] >= 0, draft
    draft.pop("ownsHome")
    x, y = 498, 426  # the seed 1234 capital in the current world generator
    draft.update(homeX=-1, homeY=-1, lifeX=x, lifeY=y, x=x, y=y, tileX=x*18+2, tileY=y*18+2, funds=250)
    write_preferences("world_preview", draft)
    adb("shell", "am", "start", "-W", "-n", PACKAGE+"/.MainActivity")
    enter_game(expected="Continue")

def open_tab(label):
    """Select a tray and wait for its own controls, before tapping any action."""
    if label not in TABS:
        raise ValueError("Unknown tray " + label)
    deadline = time.monotonic() + 25
    tapped = False
    while time.monotonic() < deadline:
        try:
            snapshot = nodes()
        except (ET.ParseError, subprocess.CalledProcessError):
            time.sleep(.25)
            continue
        tab = control(snapshot, label)
        if tab is not None and all(control(snapshot, name) is not None for name in TABS):
            if tab.get("selected") == "true":
                return snapshot
            if not tapped:
                press(tab)
                tapped = True
                continue
        time.sleep(.25)
    raise AssertionError(("Navigation did not select the requested tab", label))

def tap(predicate,label):
    deadline=time.monotonic()+25
    while time.monotonic()<deadline:
        try:
            for node in nodes():
                text=node.get("text","")
                if not predicate(text):continue
                b=[int(x) for x in re.findall(r"\d+",node.get("bounds",""))]
                if len(b)==4 and b[2]>b[0] and b[3]>b[1]:
                    adb("shell","input","tap",str((b[0]+b[2])//2),str((b[1]+b[3])//2))
                    return text
        except (subprocess.CalledProcessError,ET.ParseError):pass
        time.sleep(.4)
    raise AssertionError("Could not find tappable "+label)

def text_tap(text):return tap(lambda s:s.casefold()==text.casefold(),text)
def scroll_tap(text):
    """Use the matching outdoor tab, scrolling the controls pane on small screens."""
    tab = next((name for name, labels in TABS.items() if text in labels), None)
    if tab is None:
        raise ValueError("Unknown tray action " + text)
    snapshot = open_tab(tab)
    for _ in range(6):
        item = control(snapshot, text)
        if item is not None:
            press(item)
            return item.get("text")
        panel=next((n for n in snapshot if n.get("package")==PACKAGE
                    and n.get("class")=="android.widget.ScrollView" and rect(n)),None)
        if panel is None: break
        x,y,X,Y=rect(panel)
        adb("shell","input","swipe",str((x+X)//2),str(y+(Y-y)*4//5),str((x+X)//2),str(y+(Y-y)//5),"400")
        snapshot=nodes()
    raise AssertionError(("Could not find enabled action on tab",text,tab))

def state():
    raw=adb("shell","run-as",PACKAGE,"cat","shared_prefs/world_preview.xml")
    return {n.get("name"):int(n.get("value")) for n in ET.fromstring(raw) if n.tag=="int"}
def decor_state():
    raw=adb("shell","run-as",PACKAGE,"cat","shared_prefs/world_preview.xml")
    root=ET.fromstring(raw)
    return next((n.text or "" for n in root if n.get("name")=="homeDecor"),"")
def wait_decor(predicate):
    deadline=time.monotonic()+25
    while time.monotonic()<deadline:
        try:
            s=decor_state()
            if predicate(s):return s
        except (subprocess.CalledProcessError,ET.ParseError):pass
        time.sleep(.3)
    raise AssertionError("Home decoration was not saved")
def wait_state(predicate):
    deadline=time.monotonic()+30
    while time.monotonic()<deadline:
        try:
            s=state()
            if predicate(s):return s
        except (subprocess.CalledProcessError,ET.ParseError):pass
        time.sleep(.3)
    raise AssertionError("Game save did not reach expected state")
def main():
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","pm","clear",PACKAGE)
    adb("shell","settings","put","system","user_rotation","0")
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    load_legacy_homeless_fixture()
    wait_view(False)
    scroll_tap("Character")
    # Change the real outfit spinner; cancel must leave saved appearance alone.
    tap(lambda s:s=="Teal","top color")
    text_tap("Red")
    text_tap("Cancel")
    scroll_tap("Character")
    tap(lambda s:s=="Teal","cancel retained original top")
    text_tap("Red")
    text_tap("Save appearance")
    customized=wait_state(lambda s:((s.get("avatarStyle",0)>>6)&7)==2)
    (OUT/"life-customized-character.png").write_bytes(adb("exec-out","screencap","-p"))
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game(shot="title-continue", expected="Continue")
    wait_view(False)
    assert state()["avatarStyle"]==customized["avatarStyle"],"outfit not restored"
    scroll_tap("Character")
    assert any(n.get("text")=="Red" for n in nodes()),"editor did not restore saved outfit"
    text_tap("Cancel")
    print("Android real UI character appearance save and reload PASS")
    scroll_tap("Find places")
    text_tap("Homes to rent")
    label=tap(lambda s:"blocks away" in s,"generated home listing")
    distance=int(re.search(r"(\d+) blocks away",label).group(1))
    if distance:
        scroll_tap("Travel here")
        wait_state(lambda s:s.get("trips",0)>=1)
        wait_view(False)
    scroll_tap("Home")
    text_tap("Move in")
    leased=wait_state(lambda s:s.get("homeX",-1)>=0)
    assert leased["homeX"]==leased["lifeX"] and leased["homeY"]==leased["lifeY"],leased
    assert leased["funds"]==175,leased
    scroll_tap("Home")
    original_decor=wait_decor(lambda s:s.startswith("1,"))
    text_tap("Household")
    assert any("You live alone" in n.get("text","") for n in nodes()),"new home has unexpected roommate"
    text_tap("Cancel")
    assert state().get("roommate",-1)==-1,"opening household changed membership"
    text_tap("Decorate home")
    text_tap("Bed")
    text_tap("Next spot")
    moved_decor=wait_decor(lambda s:s!=original_decor and s.startswith("1,"))
    assert moved_decor.split(";")[1].split(",")[1]!=original_decor.split(";")[1].split(",")[1],"bed did not move"
    text_tap("Room style")
    text_tap("Sage")
    decorated=wait_decor(lambda s:s.split(";")[1].startswith("2,") if ";" in s else False)
    text_tap("Done decorating")
    assert state()["funds"]==leased["funds"] and state()["minute"]==leased["minute"],"decorating changed money or time"
    (OUT/"life-decorated-home.png").write_bytes(adb("exec-out","screencap","-p"))
    text_tap("Bed")
    slept=wait_state(lambda s:s.get("homeNights",0)==1)
    assert slept["energy"]==100 and slept["minute"]==(leased["minute"]+480)%1440,slept
    assert slept["funds"]==leased["funds"]-12*((leased["minute"]+480)//1440),slept
    text_tap("Kitchen")
    cooked=wait_state(lambda s:s.get("skill4",0)>=12)
    assert cooked["food"]>=slept["food"] and cooked["funds"]==slept["funds"]-5-12*((slept["minute"]+30)//1440),cooked
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    # Relaunch must restore the interior and its last committed walking cell.
    deadline=time.monotonic()+35
    while time.monotonic()<deadline:
        if any(n.get("text")=="Exit home" for n in nodes()):break
        time.sleep(.3)
    else:raise AssertionError("Home view not restored")
    loaded=state()
    assert decor_state()==decorated,"furniture or room style lost on relaunch"
    print("Android real UI furniture relocation, theme and reload PASS")
    for k in ("homeX","homeY","lifeX","lifeY","funds","food","energy","minute","homeNights","skill4","roomCell"):
        assert loaded[k]==cooked[k],(k,loaded,cooked)
    (OUT/"life-home.png").write_bytes(adb("exec-out","screencap","-p"))
    text_tap("Exit home")
    wait_state(lambda s:s.get("roomCell",0)==-1)
    wait_view(False)
    (OUT/"life-exterior-return.png").write_bytes(adb("exec-out","screencap","-p"))
    scroll_tap("Walk mode")
    started=wait_state(lambda s:s.get("tileX",-1)>=0 and s.get("tileY",-1)>=0)
    scroll_tap("Wait")
    text_tap("Cancel")
    walk_ui={n.get("text","") for n in open_tab("Live")}
    assert {"Stop walking","East"}<=walk_ui,"canceling a wait exited Walk mode"
    assert state()==started,"canceling a wait in Walk mode changed saved life"
    # The home arrival spawns on the street/yard strip at local (2,2),
    # one tile east is still outside the generated building footprint.
    text_tap("East")
    walked=wait_state(lambda s:s.get("tileX")==started["tileX"]+1 and s.get("tileY")==started["tileY"])
    # This deterministic home-yard step is flat (160 ms); short walks now
    # retain fractional game minutes rather than rounding each step up.
    total=started.get("walkRemainder",0)+80  # 160 ms tile at the 2.4 s default
    assert walked["minute"]==(started["minute"]+total//1200)%1440,walked
    assert walked["walkRemainder"]==total%1200,walked
    assert walked["lifeX"]==walked["tileX"]//18 and walked["lifeY"]==walked["tileY"]//18,walked
    (OUT/"life-outdoor-walk.png").write_bytes(adb("exec-out","screencap","-p"))
    scroll_tap("Stop walking")
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    wait_view(False)
    restored=state()
    for k in ("tileX","tileY","lifeX","lifeY","minute","funds","walkRemainder"):
        assert restored[k]==walked[k],(k,restored,walked)
    print("Android real UI outdoor step and relaunch PASS",restored)
    scroll_tap("Find places")
    text_tap("Food and groceries")
    label=tap(lambda s:"blocks away" in s,"food venue listing")
    distance=int(re.search(r"(\d+) blocks away",label).group(1))
    if distance:
        scroll_tap("Travel here")
        wait_state(lambda s:s.get("trips",0)>restored["trips"])
        wait_view(False)
    scroll_tap("Enter")
    entered=wait_state(lambda s:s.get("insideLot",-1) in (6,7,10,15,21,25,30,31) and s.get("roomCell",-1)>=0)
    assert entered["funds"]==restored["funds"],entered
    text_tap("Order meal")
    if entered["insideLot"] in (6,31):text_tap("Eat here")
    served=wait_state(lambda s:s.get("funds",0)==entered["funds"]-8)
    assert served["minute"]==(entered["minute"]+30)%1440 and served["food"]>=entered["food"],served
    (OUT/"life-venue-meal.png").write_bytes(adb("exec-out","screencap","-p"))
    # Seed 1234's nearest food shop at (500,423) is a real retail lot.
    assert entered["insideLot"]==6,"fixed-world retail fixture changed"
    text_tap("Order meal")
    text_tap("Groceries ($12 / 3 portions)")
    groceries=wait_state(lambda s:s.get("supplyStock")==3)
    assert groceries["funds"]==served["funds"]-12 and groceries["minute"]==(served["minute"]+15)%1440,groceries
    text_tap("Order meal")
    text_tap("Comfort mattress ($30)")
    bought=wait_state(lambda s:s.get("furnitureUpgrades")==1)
    assert bought["funds"]==groceries["funds"]-30 and bought["minute"]==(groceries["minute"]+15)%1440,bought
    assert bought["supplyStock"]==3,bought
    served=bought
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    deadline=time.monotonic()+35
    while time.monotonic()<deadline:
        if any(n.get("text")=="Exit building" for n in nodes()):break
        time.sleep(.3)
    else:raise AssertionError("Commercial interior not restored")
    reloaded=state()
    for k in ("insideLot","insideX","insideY","roomCell","funds","minute","supplyStock","furnitureUpgrades","upgradeHome"):
        assert reloaded[k]==served[k],(k,reloaded,served)
    text_tap("Exit building")
    wait_state(lambda s:s.get("roomCell",0)==-1)
    wait_view(False)
    print("Android real UI venue counter service and reload PASS",served)
    scroll_tap("Find places")
    text_tap("Tall buildings")
    label=tap(lambda s:"floors" in s and "blocks away" in s,"multi-storey public building")
    distance=int(re.search(r"(\d+) blocks away",label).group(1))
    before=state()
    if distance:
        scroll_tap("Travel here")
        wait_state(lambda s:s.get("trips",0)>before["trips"])
        wait_view(False)
    scroll_tap("Enter")
    ground=wait_state(lambda s:s.get("insideLot",-1) in (14,15) and s.get("roomFloor",-1)==0)
    text_tap("Upstairs")
    upstairs=wait_state(lambda s:s.get("roomFloor")==1)
    assert upstairs["minute"]==(ground["minute"]+2)%1440,upstairs
    assert upstairs["lifeX"]==ground["lifeX"] and upstairs["lifeY"]==ground["lifeY"],upstairs
    (OUT/"life-upstairs.png").write_bytes(adb("exec-out","screencap","-p"))
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    deadline=time.monotonic()+35
    while time.monotonic()<deadline:
        if any(n.get("text")=="Downstairs" for n in nodes()):break
        time.sleep(.3)
    else:raise AssertionError("Upper floor not restored")
    loaded_floor=state()
    for k in ("insideX","insideY","insideLot","roomFloor","roomCell","minute"):
        assert loaded_floor[k]==upstairs[k],(k,loaded_floor,upstairs)
    text_tap("Downstairs")
    down=wait_state(lambda s:s.get("roomFloor")==0)
    assert down["roomCell"]==upstairs["roomCell"],down
    text_tap("Exit building")
    wait_state(lambda s:s.get("roomFloor",0)==-1 and s.get("roomCell",0)==-1)
    wait_view(False)
    print("Android real UI aligned stair transition and upper floor reload PASS",upstairs)
    scroll_tap("Home")
    prev=state()
    if prev["lifeX"]!=prev["homeX"] or prev["lifeY"]!=prev["homeY"]:
        scroll_tap("Travel here")
        wait_state(lambda s:s["lifeX"]==s["homeX"] and s["lifeY"]==s["homeY"])
        wait_view(False)
    scroll_tap("Home")
    before_cook=wait_state(lambda s:s.get("insideLot",-1) in (1,2,3,4,5) and s.get("roomFloor")==0)
    text_tap("Kitchen")
    pantry=wait_state(lambda s:s.get("supplyStock")==2)
    assert pantry["funds"]==before_cook["funds"]-12*((before_cook["minute"]+30)//1440),pantry
    assert pantry["skill4"]==before_cook["skill4"]+12,pantry
    text_tap("Bed")
    mattress=wait_state(lambda s:s.get("homeNights",0)==pantry["homeNights"]+1)
    assert mattress["minute"]==(pantry["minute"]+420)%1440,mattress
    assert mattress["energy"]==100,mattress
    assert mattress["supplyStock"]==2 and mattress["furnitureUpgrades"]==1,mattress
    (OUT/"life-upgraded-home.png").write_bytes(adb("exec-out","screencap","-p"))
    print("Android real UI shop purchase, pantry cooking and mattress recovery PASS",mattress)
    # Cleaning is a real timed household action and must survive a reload.
    assert mattress["homeDirt"]>0,mattress
    text_tap("Home care")
    text_tap("Clean home")
    cleaned=wait_state(lambda s:s.get("homeDirt",100)<mattress["homeDirt"])
    assert cleaned["minute"]==(mattress["minute"]+30)%1440,cleaned
    assert cleaned["energy"]==mattress["energy"]-6 and cleaned["funds"]==mattress["funds"],cleaned
    assert cleaned["supplyStock"]==mattress["supplyStock"],cleaned
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    deadline=time.monotonic()+35
    while time.monotonic()<deadline:
        if any(n.get("text")=="Home care" for n in nodes()):break
        time.sleep(.3)
    else:raise AssertionError("Home care view not restored")
    restored_care=state()
    for k in ("homeDirt","minute","energy","funds","supplyStock"):
        assert restored_care[k]==cleaned[k],(k,restored_care,cleaned)
    print("Android real UI cleaning, time cost and home care reload PASS",restored_care)
    ready=restored_care
    while ready["minute"]<480:
        old=ready["minute"]
        text_tap("Sofa")
        ready=wait_state(lambda s:s["minute"]==(old+60)%1440)
    assert ready["minute"]<=900,"career fixture needs an open shop"
    text_tap("Exit home")
    wait_state(lambda s:s.get("roomCell",0)==-1)
    wait_view(False)
    scroll_tap("Find places")
    # Return to the same nearest food shop already verified as a retail lot.
    # A substring match in the mixed workplace list can select another venue.
    text_tap("Food and groceries")
    label=tap(lambda s:re.search(r"(\d+) blocks away$",s) is not None,"verified retail workplace")
    distance=int(re.search(r"(\d+) blocks away$",label).group(1))
    target=(entered["insideX"],entered["insideY"])
    print("Career fixture destination:",label,"expected",target,flush=True)
    if distance:
        scroll_tap("Travel here")
        wait_state(lambda s:s.get("trips",0)>ready["trips"])
        wait_view(False)
    arrived=state()
    assert (arrived["lifeX"],arrived["lifeY"])==target,("Wrong retail destination",label,arrived,target)
    scroll_tap("Enter")
    hired_at=wait_state(lambda s:s.get("insideLot",-1)==6 and s.get("roomFloor")==0)
    assert (hired_at["insideX"],hired_at["insideY"])==target,hired_at
    text_tap("Work counter")
    text_tap("Accept regular job")
    employed=wait_state(lambda s:s.get("jobKey",-1)>=0 and s.get("jobShifts")==1)
    assert employed["jobKey"]==employed["lifeX"]|(employed["lifeY"]<<16),employed
    assert employed["jobLot"]==6 and employed["funds"]==hired_at["funds"]+70,employed
    assert employed["minute"]==hired_at["minute"]+180 and employed["careerShifts"]==hired_at["careerShifts"]+1,employed
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    text_tap("Work counter")
    time.sleep(1)
    after=state()
    for k in ("jobKey","jobLot","jobShifts","lastShiftDay","careerShifts","funds","minute"):
        assert after[k]==employed[k],(k,after,employed)
    (OUT/"life-career.png").write_bytes(adb("exec-out","screencap","-p"))
    print("Android real UI hire, paid shift, employer reload and daily limit PASS",after)
    text_tap("Exit building")
    wait_state(lambda s:s.get("roomCell",0)==-1)
    wait_view(False)
    before_wait=state()
    scroll_tap("Wait")
    text_tap("Cancel")
    assert state()==before_wait,"canceling a wait changed saved life"
    scroll_tap("Wait")
    assert any(n.get("text","").startswith("15 minutes · ") for n in nodes()),"short wait not offered"
    (OUT/"life-wait-options.png").write_bytes(adb("exec-out","screencap","-p"))
    text_tap("Wait")
    waited=wait_state(lambda s:s.get("minute")== (before_wait["minute"]+15)%1440)
    for key,period in (("energy",60),("food",30),("fun",180),("social",240)):
        cost=(before_wait["minute"]+15)//period-before_wait["minute"]//period
        assert waited[key]==max(0,before_wait[key]-cost),(key,waited,before_wait)
    days=(before_wait["minute"]+15)//1440
    bill=before_wait["rentDebt"]+12*days
    assert waited["funds"]==max(0,before_wait["funds"]-bill),waited
    assert waited["rentDebt"]==max(0,bill-before_wait["funds"]),waited
    assert waited["day"]==(before_wait["day"]+days)%7,waited
    assert waited["lifeDay"]==before_wait["lifeDay"]+days,waited
    assert waited["homeDirt"]==min(100,before_wait["homeDirt"]+3*((before_wait["minute"]+15)//180-before_wait["minute"]//180)),waited
    for key in ("lifeX","lifeY","tileX","tileY","trips","sessions","careerShifts","homeNights","meetupsDone","supplyStock",*("skill"+str(i) for i in range(7))):
        assert waited.get(key)==before_wait.get(key),(key,waited,before_wait)
    adb("shell","input","keyevent","3")
    adb("shell","am","force-stop",PACKAGE)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    wait_view(False)
    restored_wait=state()
    for key in ("minute","day","lifeDay","energy","food","fun","social","funds","rentDebt","lifeX","lifeY","homeDirt"):
        assert restored_wait[key]==waited[key],(key,restored_wait,waited)
    print("Android real UI short wait, cancel, costs, no rewards and reload PASS",restored_wait)
    # Set up one precise late-night fixture in the debug emulator's existing
    # world so the public preview and commit exercise the same partial payment.
    adb("shell","am","force-stop",PACKAGE)
    snapshot=ET.fromstring(adb("shell","run-as",PACKAGE,"cat","shared_prefs/world_preview.xml"))
    fields={n.get("name"):n for n in snapshot if n.tag=="int"}
    for key,value in {"minute":1430,"energy":60,"food":80,"fun":35,"social":0,"funds":5,"rentDebt":0}.items():
        fields[key].set("value",str(value))
    subprocess.run(["adb","shell","-T","run-as",PACKAGE,"tee","shared_prefs/world_preview.xml"],
        input=ET.tostring(snapshot,encoding="utf-8",xml_declaration=True),stdout=subprocess.DEVNULL,check=True,timeout=45)
    adb("shell","am","start","-W","-n",PACKAGE+"/.MainActivity")
    enter_game()
    wait_view(False)
    scroll_tap("Wait")
    midnight_label=next(n.get("text","") for n in nodes() if n.get("text","").startswith("15 minutes · 00:05"))
    for effect in ("Energy −1","Food −1","Fun −1","Social −0","Rent paid $5","Rent due $7"):
        assert effect in midnight_label,(effect,midnight_label)
    (OUT/"life-wait-midnight.png").write_bytes(adb("exec-out","screencap","-p"))
    text_tap("Wait")
    midnight_wait=wait_state(lambda s:s.get("minute")==5)
    assert {key:midnight_wait[key] for key in ("energy","food","fun","social","funds","rentDebt")}=={
        "energy":59,"food":79,"fun":34,"social":0,"funds":0,"rentDebt":7},midnight_wait
    print("Android real UI midnight wait preview matches clamped needs and partial rent payment PASS",midnight_wait)
    print("Android real UI rent/travel/sleep/cooking/relaunch PASS",loaded)

if __name__=="__main__":
    try:main()
    except Exception:
        try:
            (OUT/"life-failure.png").write_bytes(adb("exec-out","screencap","-p"))
            (OUT/"life-failure-logcat.txt").write_bytes(adb("logcat","-d","-t","1000"))
        except Exception:pass
        raise
