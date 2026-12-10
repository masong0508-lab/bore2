#!/usr/bin/env python3
"""Exercise the APK's real score player, AudioTrack, controls and lifecycle."""
import json, re, time
import xml.etree.ElementTree as ET
from emulator_visual import adb, OUT, PACKAGE, set_rotation
from emulator_life import nodes, text_tap
from emulator_log import LiveLog, require_healthy_app

_music_capture = None
_music_epoch = 0


def start_music_log():
    global _music_capture, _music_epoch
    stop_music_log()
    _music_capture = None
    adb('logcat', '-c')
    _music_epoch += 1
    _music_capture = LiveLog(OUT/('music-raw-%d.log' % _music_epoch), PACKAGE).start()


def bind_music_process(pid):
    assert _music_capture is not None, 'music log capture not started'
    _music_capture.bind(pid)


def stop_music_log():
    if _music_capture is not None:
        _music_capture.close()

def prefs(name):
    raw=adb('shell','run-as',PACKAGE,'cat','shared_prefs/'+name+'.xml')
    return {n.get('name'):n.get('value') if n.tag!='string' else n.text for n in ET.fromstring(raw)}

def music_log():return _music_capture.text() if _music_capture is not None else ''


def raw_music_log():
    # The compatibility viewport check uses fresh shell-runtime diagnostics.
    # App health and audio assertions continue to use the process-scoped log.
    return _music_capture.path.read_text(errors="replace") if _music_capture is not None else ''


def progress_rows(track, log):
    pattern = rf'progress track={track} rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)'
    return [tuple(map(int, match)) for match in re.findall(pattern, log)]


def rendered_watermark(track, log):
    require_healthy_app(log)
    return max((row[0] for row in progress_rows(track, log)), default=0)


def progress(track,after=0):
    assert _music_capture is not None, 'music log capture not started'
    deadline=time.monotonic()+35
    while time.monotonic()<deadline:
        log = music_log()
        require_healthy_app(log)
        good=[r for r in progress_rows(track, log) if r[0]>after and r[1]>0 and r[2]>0]
        if good:return good[-1]
        time.sleep(.3)
    raise AssertionError('No non-silent sequencer output advancing through AudioTrack: '+str(track)+'\n'+music_log())

def open_music():
    for _ in range(8):
        for n in nodes():
            if n.get('text')=='Music':
                b=list(map(int,re.findall(r'\d+',n.get('bounds',''))))
                if len(b)==4 and b[2]>b[0] and b[3]>b[1]:
                    adb('shell','input','tap',str((b[0]+b[2])//2),str((b[1]+b[3])//2));return
        # Scroll only the controls pane; do not drag the rendered neighborhood.
        raw=adb('shell','wm','size').decode();w,h=map(int,re.findall(r'(\d+)x(\d+)',raw)[-1])
        adb('shell','input','swipe',str(w*3//4),str(h*9//10),str(w*3//4),str(h*3//5),'350')
    raise AssertionError('Music control unavailable')

def wait_preference(key,value):
    deadline=time.monotonic()+10
    while time.monotonic()<deadline:
        current=prefs('soundtrack')
        if current.get(key)==str(value):return current
        time.sleep(.2)
    raise AssertionError(('music preference missing',key,value,current))

def main():
    # Existing life test leaves a real home/career save. Do not clear it here.
    adb('shell','input','keyevent','3');time.sleep(.3)
    before=prefs('world_preview')
    adb('shell','am','force-stop',PACKAGE);set_rotation(0);start_music_log()
    adb('shell','am','start','-W','-n',PACKAGE+'/.MainActivity')
    bind_music_process(adb('shell','pidof',PACKAGE).strip())
    first=progress(1)
    match=re.search(r'catalog count=(\d+) archive=(\d+)',music_log());assert match,music_log()
    count,archive=map(int,match.groups());assert count in (127,128) and archive==74,(count,archive)
    open_music()
    text_tap('Music archive');wait_preference('track',52);archive_first=progress(52)
    text_tap('Previous');wait_preference('track',125);archive_last=progress(125)
    text_tap('Choose track')
    assert any('RESORT' in n.get('text','') or n.get('checked')=='true' for n in nodes()),'selected archive row missing'
    text_tap('Back')
    text_tap('Toukebox');wait_preference('track',1)
    text_tap('Previous');wait_preference('track',0)
    text_tap('Previous');last=count-1;wait_preference('track',last)
    public_last=progress(last)
    assert prefs('soundtrack').get('winnerV9')=='true','Winner edition marker missing'
    assert any("YOU'RE A WINNER V9" in n.get('text','') for n in nodes()),'Winner inaccessible'
    text_tap('Pause');wait_preference('enabled','false')
    time.sleep(.3);paused_log=music_log();time.sleep(2.5)
    settled_log = music_log()
    assert settled_log.count('progress track=')==paused_log.count('progress track='),'audio advanced after pause'
    # AudioTrack.flush resets the playback head, but rendered frames for the
    # sequencer continue across Play. Capture every report from before Play.
    before_play = rendered_watermark(last, settled_log)
    text_tap('Play')
    wait_preference('enabled','true')
    resumed = progress(last, before_play)
    # The actual slider persists its value independently of world state.
    slider=next(n for n in nodes() if n.get('content-desc')=='Music volume')
    x,y,X,Y=map(int,re.findall(r'\d+',slider.get('bounds','')))
    adb('shell','input','tap',str(x+(X-x)//3),str((y+Y)//2));time.sleep(.4)
    volume=int(prefs('soundtrack')['volume']);assert 15<=volume<=50,volume
    text_tap('Close')
    pid=adb('shell','pidof',PACKAGE).strip()
    set_rotation(1)
    confirmed_rotation = rendered_watermark(last, music_log())
    rotated = progress(last, confirmed_rotation)
    assert adb('shell','pidof',PACKAGE).strip()==pid,'rotation restarted the activity process'
    assert music_log().count('loaded track='+str(last)+' name=')==1,'rotation restarted the song'
    set_rotation(0);adb('shell','input','keyevent','3');time.sleep(.3)
    stopped=music_log();time.sleep(2.5)
    assert music_log().count('progress track=')==stopped.count('progress track='),'background music kept running'
    assert adb('shell','pidof',PACKAGE).strip()==pid,'process lost while backgrounded'
    after=prefs('world_preview')
    for key in ('seed','worldGeneration','lifeX','lifeY','minute','funds','homeX','homeY','career','contacts','homeDecor'):
        assert after.get(key)==before.get(key),(key,before.get(key),after.get(key))
    require_healthy_app(music_log())
    adb('shell','am','force-stop',PACKAGE);start_music_log()
    adb('shell','am','start','-W','-n',PACKAGE+'/.MainActivity')
    bind_music_process(adb('shell','pidof',PACKAGE).strip());restored=progress(last)
    assert int(prefs('soundtrack')['volume'])==volume,'music volume was not restored'
    open_music();(OUT/'music-player.png').write_bytes(adb('exec-out','screencap','-p'))
    if count==128:
        text_tap('Previous');wait_preference('track',126);progress(126)
        assert 'winnerV9' not in prefs('soundtrack'),'Duck retained Winner marker'
        assert any('DUCK & COVER' in n.get('text','') for n in nodes()),'Duck & Cover inaccessible'
        text_tap('Next');wait_preference('track',last)
        assert prefs('soundtrack').get('winnerV9')=='true','Winner marker was not restored'
    text_tap('Close')
    final_log = music_log()
    require_healthy_app(final_log)
    result={'bank_count':count,'archive_count':archive,'first':first,'archive_first':archive_first,'archive_last':archive_last,
        'public_last_id':last,'public_last':public_last,'resumed':resumed,'rotated':rotated,'restored':restored,
        'volume':volume,'background_paused':True,'life_save_unchanged':True}
    (OUT/'music-results.json').write_text(json.dumps(result,indent=2)+'\n')
    (OUT/'music-logcat.txt').write_text(final_log)
    print('Android sequenced music, actual AudioTrack progress, all library ranges and lifecycle PASS',result,flush=True)

if __name__=='__main__':
    try:main()
    except Exception:
        stop_music_log()
        (OUT/'music-failure.png').write_bytes(adb('exec-out','screencap','-p'))
        (OUT/'music-failure-logcat.txt').write_text(music_log())
        raise
    finally:
        stop_music_log()
