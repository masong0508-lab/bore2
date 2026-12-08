import builtins
import importlib.util
import json
import os
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
import types

ROOT = Path(__file__).resolve().parents[3]
TEST = ROOT / 'ports/android/test'
ERROR = 'AI fixtures require assertions; run Python without -O/-OO and unset PYTHONOPTIMIZE'
SCRIPTS = [('emulator_ai.py', 'run_native', 'ai-results.json', 'AI fixture is restricted to an Android emulator'),
           ('emulator_ai_planning.py', 'native', 'planning-results.json', 'Seeding requires an emulator')]


def stubs(events, response=b'0\n'):
    def unexpected(name):
        def call(*args, **kwargs):
            events.append((name, args))
            raise RuntimeError('Unexpected device or subprocess work: ' + name)
        return call
    def adb(*args, **kwargs):
        events.append(('adb', args))
        if args == ('shell', 'getprop', 'ro.kernel.qemu'):
            return response
        raise RuntimeError('Unexpected device call: ' + repr(args))
    modules = {
        'emulator_backup': {'read_preferences': unexpected('read_preferences'), 'write_preferences': unexpected('write_preferences')},
        'emulator_life': {name: unexpected(name) for name in ('nodes', 'scroll_tap', 'text_tap', 'tap')},
        'emulator_visual': {'adb': adb, 'set_rotation': unexpected('set_rotation'), 'PACKAGE': 'com.bore2.game'},
    }
    for name, attrs in modules.items():
        module = types.ModuleType(name)
        module.__dict__.update(attrs)
        sys.modules[name] = module
    for name in ('run', 'check_output', 'Popen'):
        setattr(subprocess, name, unexpected('subprocess.' + name))


def optimized_child():
    target = Path(sys.argv[2])
    mode = sys.argv[3]
    events = []
    stubs(events)
    # The planning fixture must reject optimization itself, even if its constants
    # provider is already imported and supplies no independent startup check.
    provider = types.ModuleType('emulator_ai')
    provider.__dict__.update(ROOT=ROOT, TEST=TEST, JAVA=ROOT / 'ports/android/app/src/main/java',
                             CPP=ROOT / 'ports/android/app/src/main/cpp')
    sys.modules['emulator_ai'] = provider
    original_import = builtins.__import__
    def import_checked(name, *args, **kwargs):
        if name in ('emulator_ai', 'emulator_backup', 'emulator_life', 'emulator_visual'):
            events.append(('import', name))
        return original_import(name, *args, **kwargs)
    builtins.__import__ = import_checked
    with tempfile.TemporaryDirectory(prefix='bore-opt-guard-') as temp:
        evidence = Path(temp) / 'evidence'
        sys.argv = [str(target), '--output', str(evidence)]
        if mode == 'host':
            sys.argv.append('--fixture-only')
        try:
            runpy.run_path(str(target), run_name='__main__')
        except RuntimeError as exc:
            if str(exc) != ERROR:
                raise
        else:
            raise RuntimeError('Optimized execution was not refused')
        if events or evidence.exists():
            raise RuntimeError('Work occurred before optimized refusal: ' + repr(events))
    print(json.dumps({'optimization': sys.flags.optimize, 'mode': mode, 'fixture_or_device_events': events,
                      'evidence_created': False, 'refused': True}))


def check_all():
    base_env = os.environ.copy()
    base_env.pop('PYTHONOPTIMIZE', None)
    base_env['PYTHONDONTWRITEBYTECODE'] = '1'
    for name, native_name, result_name, refusal in SCRIPTS:
        for label, options, optimize_env in [('python -O', ['-O'], None), ('python -OO', ['-OO'], None),
                                              ('PYTHONOPTIMIZE=1', [], '1'), ('PYTHONOPTIMIZE=2', [], '2')]:
            for mode in ('host', 'native'):
                env = dict(base_env)
                if optimize_env is not None:
                    env['PYTHONOPTIMIZE'] = optimize_env
                result = subprocess.run([sys.executable, *options, __file__, '--optimized-child', str(TEST / name), mode],
                                        check=True, text=True, capture_output=True, env=env)
                print(name, label, mode, 'PASS', result.stdout.strip())
    real_subprocess = {name: getattr(subprocess, name) for name in ('run', 'check_output', 'Popen')}
    sys.path.insert(0, str(TEST))
    for name, native_name, result_name, refusal in SCRIPTS:
        for response in (b'0\n', b''):
            events = []
            stubs(events, response)
            spec = importlib.util.spec_from_file_location(name[:-3], TEST / name)
            module = importlib.util.module_from_spec(spec)
            sys.modules[name[:-3]] = module
            spec.loader.exec_module(module)
            results = {'native_runtime_executed': False}
            with tempfile.TemporaryDirectory(prefix='bore-device-guard-') as temp:
                try:
                    getattr(module, native_name)({}, Path(temp), results)
                except RuntimeError as exc:
                    if str(exc) != refusal:
                        raise
                else:
                    raise RuntimeError('Nonemulator was not refused')
            expected = [('adb', ('shell', 'getprop', 'ro.kernel.qemu'))]
            if events != expected or results['native_runtime_executed']:
                raise RuntimeError('Device mutation or false runtime evidence: ' + repr((events, results)))
            print(name, 'direct native response=' + repr(response), 'PASS', 'one read-only qemu query; no mutation; native_runtime_executed=false')
        events = []
        stubs(events)
        module.fixture = lambda output: {}
        with tempfile.TemporaryDirectory(prefix='bore-main-guard-') as temp:
            sys.argv = [str(TEST / name), '--output', temp]
            try:
                module.main()
            except RuntimeError as exc:
                if str(exc) != refusal:
                    raise
            else:
                raise RuntimeError('CLI nonemulator was not refused')
            report = json.loads((Path(temp) / result_name).read_text())
            expected = [('adb', ('shell', 'getprop', 'ro.kernel.qemu'))]
            if events != expected or report['native_runtime_executed'] or report['passed']:
                raise RuntimeError('Refusal ran diagnostics or reported pass: ' + repr((events, report)))
            print(name, 'main nonemulator PASS', 'one read-only qemu query; no mutation/diagnostics; passed=false; native_runtime_executed=false')
    for name, value in real_subprocess.items():
        setattr(subprocess, name, value)
    print('Fixture guard matrix PASS: 16 optimized startup refusals; 4 direct nonemulator refusals; 2 main nonemulator refusals; no real device calls')


if len(sys.argv) > 1 and sys.argv[1] == '--optimized-child':
    optimized_child()
else:
    check_all()
