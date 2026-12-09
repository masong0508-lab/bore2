"""Exercise the Activity's production dialog callbacks against generated seed-1234 terrain. Run from repo root."""
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

TEST = Path('ports/android/test')
JAVA = Path('ports/android/app/src/main/java')
sys.path.insert(0, str(TEST.resolve()))
from emulator_ai_venue import CC_INCLUDES, FIXTURE_UNITS

path = JAVA / 'com/bore2/game/MainActivity.java'
revision = os.environ.get('BORE_ACTIVITY_REVISION')
production = subprocess.check_output(['git', 'show', f'{revision}:{path}'], text=True) if revision else path.read_text()
activity = production.splitlines(keepends=True)
names = set('residentAgenda currentResident conversationReadiness conversationStatus localConversationAccess localEntries venueEntries '
            'showContactActions residentDialogue showConversation openConversation checkConversationReady appointmentHere meetupAccess '
            'meetupAccessStatus talkFromContacts finishDialogue clock'.split())
# Include the residence lookup if present, so the same test reproduces both bugs on the parent revision.
names.update(('agendaAtResidence', 'contactResidence'))
methods = []
for start, line in enumerate(activity):
    if match := re.match(r'    private [^\n]+ (\w+)\(', line):
        if match.group(1) in names:
            end = start
            if not line.rstrip().endswith('}'):
                while activity[end].rstrip() != '    }':
                    end += 1
            methods.extend(activity[start:end + 1])
with tempfile.TemporaryDirectory(prefix='bore40-final-activity-') as directory:
    work = Path(directory)
    harness = Path(__file__).with_name('FinalFixActivity.java.in').read_text()
    source = work / 'FinalFixActivity.java'
    source.write_text(harness.replace('    // ACTIVITY_METHODS', ''.join(methods)))
    compiler = ['java', '-XX:-UsePerfData', '-m', 'jdk.compiler/com.sun.tools.javac.Main', '-source', '17', '-target', '17']
    subprocess.run(compiler + ['-Xlint:all', '-sourcepath', str(JAVA), '-d', str(work), str(source),
                              str(TEST / 'VenueFixture.java')], check=True)
    generator = work / 'generator'
    subprocess.run(['cc', '-O2', '-std=gnu11', *CC_INCLUDES, *FIXTURE_UNITS, '-o', str(generator)], check=True)
    native = work / 'terrain.txt'
    native.write_bytes(subprocess.check_output([str(generator), 'agenda']))
    cases = sys.argv[1:] or ['worker', 'strict', 'lease', 'roommate']
    failed = False
    for case in cases:
        result = subprocess.run(['java', '-XX:-UsePerfData', '-cp', str(work), 'com.bore2.game.FinalFixActivity', str(native), case])
        failed |= result.returncode != 0
    sys.exit(int(failed))
