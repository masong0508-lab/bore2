"""Read existing PS1 heap symbols and contiguous preserved stack paint."""
import hashlib
import json
import struct
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent
integrated = root.parent / '20261207-integrated'
source = integrated / 'source'

def digest(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def inspect(out):
    syms = {}
    for line in (out / 'symbols.txt').read_text().splitlines():
        p = line.split()
        if len(p) >= 3:
            syms.setdefault(p[-1], []).append(int(p[0], 16) & 0x1fffffff)
    ram = (out / 'ram.bin').read_bytes()
    assert len(ram) == 0x200000
    def addr(name):
        entries = syms[name]
        assert len(entries) == 1
        return entries[0]
    def value(name):
        return struct.unpack_from('<I', ram, addr(name))[0]
    values = {name: value(name) for name in ['_heap_start', '_heap_end', '_heap_limit', '_heap_alloc', '_heap_alloc_max']}
    start, end = (values[name] & 0x1fffffff for name in ['_heap_start', '_heap_end'])
    assert addr('_end') <= start < end < 0x1ffff0 and end % 4 == 0
    first = end
    while first < 0x1ffff0 and struct.unpack_from('<I', ram, first)[0] == 0x5ac0ffee:
        first += 4
    assert first > end and first < 0x1ffff0
    return {
        'ram_sha256': digest(out / 'ram.bin'), 'symbols_sha256': digest(out / 'symbols.txt'),
        'resident_end': hex(addr('_end')), 'resident_free_bytes': len(ram) - addr('_end'),
        'runtime_ram_bytes': len(ram),
        'sdk_heap_start': hex(values['_heap_start']), 'sdk_heap_end': hex(values['_heap_end']),
        'sdk_heap_limit': hex(values['_heap_limit']),
        'sdk_heap_allocation_bytes': values['_heap_alloc'],
        'sdk_heap_peak_allocation_bytes': values['_heap_alloc_max'],
        'sdk_heap_span_including_headers': end - start,
        'paint_word': '0x5ac0ffee', 'untouched_heap_to_stack_gap_bytes': first - end,
        'first_modified_word_above_heap': hex(first | 0x80000000),
        'first_modified_word_value': hex(struct.unpack_from('<I', ram, first)[0]),
        'stack_top_convention': '0x801ffff0',
        'deepest_modified_stack_extent_bytes': 0x1ffff0 - first,
        'limits': 'Observed contiguous preserved paint immediately above allocated SDK heap in an existing endpoint RAM dump. This is route-specific high-water evidence, not a bound on all paths or a proof that every stack byte was written. stack_paint runs at main entry and excludes the currently live stack region.',
    }

snapshot = json.loads((integrated / 'snapshot.json').read_text())
native = {mode: inspect(integrated / mode) for mode in ['stock', 'taxi']}
baseline = inspect(root.parent / '20261207-baseline/stock')
assert baseline['sdk_heap_span_including_headers'] == 6176
assert baseline['untouched_heap_to_stack_gap_bytes'] == 8160
for record in native.values():
    assert record['sdk_heap_allocation_bytes'] == record['sdk_heap_peak_allocation_bytes'] == 6144
    assert record['sdk_heap_span_including_headers'] == 6176
report = {
    'source_commit': '4e6ab2e29ae15e123fbd50e9b5ef8a09c73bb119',
    'snapshot_files_sha256': snapshot['snapshot_files_sha256'],
    'provenance': 'Existing isolated integrated native runs, no replay or production instrumentation added.',
    'stack_paint_source_sha256': digest(source / 'src/main.c'),
    'inspector_sha256': digest(__file__),
    'runs': native,
    'baseline_parser_check': baseline,
}
target = root / 'native-heap-stack-supplement.json'
target.write_text(json.dumps(report, indent=2) + '\n')
print(json.dumps({'record': str(target), 'sha256': digest(target), 'runs': native}, indent=2))
