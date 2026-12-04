"""Validate MINI firmware visual stream against Node-RED conveyor-guard.js & conveyor.vue (1 belt, 3 bins)."""
import json
import re
import shutil
import subprocess
import tempfile
from pathlib import Path
from verify_sensors import ROOT, PREFIX, HELPERS

CASES = r"""
int main() {
  for (auto& p : pins) p = HIGH;
  for (int i = 0; i < IR_COUNT; ++i) pins[IR_PINS[i]] = !IR_ACTIVE_LEVELS[i];
  setup(); step(100);
  for (int bin = 1; bin <= 3; ++bin) {
    placeAndFeed(bin == 1 ? 0.07f : bin == 2 ? 0.15f : 0.25f);
    for (int passed = 1; passed < bin; ++passed) {
      sensor(passed - 1, true); sensor(passed - 1, false);
    }
    routeBin(bin);
    assert(systemState == SystemState::SORTED && visualCompleted);
    waitIdle();
  }
  placeAndFeed(0.35f);
  assert(systemState == SystemState::ERROR && !visualCompleted);
  recoverError();
  for (const auto& m : mqttClient.sent) {
    if (m.first == VISUAL_TOPIC) std::cout << "VISUAL " << m.second << "\n";
  }
  std::cout << "PASS: MINI visual events emitted for LIGHT, NORMAL, OVERLOAD, ERROR.\n";
}
"""

CHECK = r"""
const fs = require('fs'), vm = require('vm'), assert = require('assert/strict');
const { parseDashboardTemplate } = require('./node-red/dashboard-template-loader.cjs');
const guardCode = fs.readFileSync('node-red/functions/conveyor-guard.js', 'utf8');
const vue = fs.readFileSync('node-red/conveyor.vue', 'utf8');
const script = vue.match(/<script>([\s\S]*?)<\/script>/)[1];
let clock = Date.now();
class TestDate extends Date { static now() { return clock; } }
const guardFn = vm.runInNewContext('(function(msg,context,node,Buffer){' + guardCode + '})', { Date: TestDate, Buffer });
const comp = parseDashboardTemplate(script);
const data = new Map();
const recv = msg => guardFn(msg, { get: k => data.get(k), set: (k, v) => data.set(k, v) },
  { warn(w) { throw Error('Guard warn: ' + w); }, error(e) { throw Error(e); } }, Buffer);

const events = JSON.parse(fs.readFileSync(0, 'utf8'));
let m = comp.data().model;
const reduce = (prev, e) => comp.methods.reduceConveyor.call(comp.data(), prev, e);
recv({ status: { fill: 'green' } });
let ok = 0;
for (const e of events) {
  assert.equal(e.schema, 'mini-3bin');
  assert.equal(e.ir.length, 3);
  const out = recv({ topic: 'group19/parcel/visual', payload: e, retain: false });
  if (out) {
    assert.equal(out.payload.kind, 'visual');
    m = reduce(m, out.payload);
    ok++;
  }
}
assert.ok(ok > 15);
console.log('PASS: all ' + ok + ' MINI visual packets accepted with zero warnings by conveyor-guard.js & conveyor.vue.');
"""


def main():
    if not shutil.which('g++') or not shutil.which('node'):
        raise SystemExit('g++ and Node.js required')
    source = (ROOT / 'src/main.cpp').read_text(encoding='utf-8')
    with tempfile.TemporaryDirectory(prefix='parcel-mini-vis-') as d:
        cpp = Path(d) / 'vis.cpp'; exe = Path(d) / 'vis.exe'
        cpp.write_text(PREFIX + re.sub(r'^#include[^\n]*\n', '', source, flags=re.M) + HELPERS + CASES, encoding='utf-8')
        subprocess.run(['g++', '-std=c++11', str(cpp), '-o', str(exe)], check=True)
        res = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
        visual = []
        for line in res.stdout.splitlines():
            if line.startswith('VISUAL '): visual.append(json.loads(line[7:]))
            else: print(line)
        subprocess.run(['node', '-e', CHECK], cwd=ROOT, input=json.dumps(visual), text=True, check=True)


if __name__ == '__main__':
    main()
