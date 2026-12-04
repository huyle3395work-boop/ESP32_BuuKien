"""Offline completion/outbox regression for MINI 3-class firmware + Node-RED parcel-ledger.js.
Run: python tests/verify_completed.py (g++ and Node.js required).
"""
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
  assert(completionStoreReady && !completedPending && readyForParcel);

  // 1. LIGHT (0.07kg) offline -> NVS commit -> lost PUBACK retry with same parcel_id
  placeAndFeed(0.07f);
  const std::string id1 = currentParcelId;
  mqttClient.online = false; mqttClient.allowConnect = false;
  routeBin(1);
  assert(systemState == SystemState::SORTED && completedPending && completedDurable);
  assert(nvsMemory.count("completed") == 1 && mqttClient.completedCalls.empty());
  const std::string p1 = completedOutbox;
  WiFi.online = false; step(11000); assert(completedPending);
  WiFi.online = true; mqttClient.allowConnect = true; mqttClient.failCompletedPublishes = 1;
  step(5001); assert(completedPending && mqttClient.completedCalls.size() == 1);
  step(5001); assert(!completedPending && mqttClient.completedCalls.size() == 2 && mqttClient.completedCalls.back().payload == p1);
  waitIdle();

  // 2. Reboot recovery (NORMAL 0.15kg)
  placeAndFeed(0.15f);
  mqttClient.online = false; mqttClient.allowConnect = false;
  routeBin(2);
  const std::string saved = completedOutbox;
  completionStore.end(); stopMotor(); initializeParcelEvents();
  assert(completedPending && completedDurable && completedOutbox == saved && !motorRunning);
  setSystemState(SystemState::SORTED);
  mqttClient.allowConnect = true; step(5001);
  assert(!completedPending && mqttClient.completedCalls.back().payload == saved);
  waitIdle();

  // 3. OVERLOAD (0.25kg) via IR_BIN3
  placeAndFeed(0.25f);
  routeBin(3);
  assert(systemState == SystemState::SORTED && !completedPending);
  waitIdle();

  // 4. No completion on ERROR (>0.30kg)
  const size_t beforeErr = mqttClient.completedCalls.size();
  placeAndFeed(0.35f);
  assert(systemState == SystemState::ERROR && mqttClient.completedCalls.size() == beforeErr);
  recoverError();

  for (const auto& c : mqttClient.completedCalls) {
    assert(!c.retain && c.qos == 1 && c.payload.size() < sizeof(completedOutbox));
    std::cout << "PAYLOAD " << c.payload << "\n";
  }
  std::cout << "PASS: MINI NVS outbox, lost-PUBACK same-ID retry, reboot recovery, all 3 classes, no completion on ERROR.\n";
}
"""

LEDGER_CHECK = r"""
const fs = require('fs'), assert = require('assert');
const events = JSON.parse(fs.readFileSync(0, 'utf8'));
const code = fs.readFileSync('node-red/functions/parcel-ledger.js', 'utf8');
const fn = new Function('msg', 'context', 'node', 'Buffer', code);
const values = new Map(); let view; let lastChart = null;
const context = { get: k => values.get(k), set: (k, v) => values.set(k, v) };
const node = { warn(w) { throw Error('Ledger warn: ' + w); }, error(e) { throw Error(e); }, status() {} };
function deliver(msg) {
  const out = fn(msg, context, node, Buffer);
  view = out[1].payload;
  if (out[3]) lastChart = out[3];
  if (out[0]) deliver({ _kind: 'journal_done', _txn: out[0]._txn });
  if (out[2]) deliver({ _kind: 'csv_done', _txn: out[2]._txn });
}
deliver({ _kind: 'load', payload: '' });
for (const payload of events) deliver({ topic: 'group19/parcel/completed', payload, retain: false });
assert.equal(view.total, new Set(events.map(e => e.parcel_id)).size);
assert.ok(view.counts.LIGHT === 1 && view.counts.NORMAL === 1 && view.counts.OVERLOAD === 1);
assert.ok(lastChart && lastChart.action === 'replace' && Array.isArray(lastChart.payload) && lastChart.payload.length === 3);
// Re-sending all events must not double-count
for (const payload of events) deliver({ topic: 'group19/parcel/completed', payload, retain: false });
assert.equal(view.total, 3);
console.log('PASS: MINI firmware JSON validated by 3-class Node-RED parcel-ledger.js (LIGHT=1, NORMAL=1, OVERLOAD=1, dedup OK).');
"""


def main():
    compiler = shutil.which('g++')
    node = shutil.which('node')
    if not compiler or not node:
        raise SystemExit('g++ and Node.js required.')
    source = (ROOT / 'src/main.cpp').read_text(encoding='utf-8')
    with tempfile.TemporaryDirectory(prefix='parcel-mini-comp-') as directory:
        cpp = Path(directory) / 'test.cpp'
        exe = Path(directory) / 'test.exe'
        cpp.write_text(PREFIX + re.sub(r'^#include[^\n]*\n', '', source, flags=re.M) + HELPERS + CASES, encoding='utf-8')
        subprocess.run([compiler, '-std=c++11', str(cpp), '-o', str(exe)], check=True)
        result = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
    events = []
    expected = set(json.loads((ROOT / 'node-red/completed-event.example.json').read_text()))
    for line in result.stdout.splitlines():
        if line.startswith('PAYLOAD '):
            ev = json.loads(line[8:])
            assert set(ev) == expected and ev['event'] == 'SORTED'
            events.append(ev)
        else:
            print(line)
    assert len(events) > len({e['parcel_id'] for e in events})
    subprocess.run([node, '-e', LEDGER_CHECK], cwd=ROOT, input=json.dumps(events), text=True, check=True)


if __name__ == '__main__':
    main()
