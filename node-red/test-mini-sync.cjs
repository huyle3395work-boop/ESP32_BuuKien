// Regression for the live MINI sorter: the conveyor can run after a parcel completes.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const source = fs.readFileSync(path.join(__dirname, 'functions/conveyor-guard.js'), 'utf8');
const guard = new Function('msg', 'context', 'node', 'Buffer', source);
const memory = new Map();
const context = { get: key => memory.get(key), set: (key, value) => memory.set(key, value) };
const warnings = [];
const node = { warn: message => warnings.push(message) };
const snapshot = {
    schema: 'mini-3bin', parcel_id: 'esp32-test-2', boot_id: 'esp32-test',
    seq: 1, uptime_ms: 351058, event: 'SNAPSHOT', stage: 'IDLE', state: 'IDLE',
    class: 'OVERLOAD', bin: 3, weight: 0.230899826, threshold: 0.1,
    station: 3, motor: true, feeder_active: false, gate_active: false,
    completed: true, ready: true, ir: [false, false, false], reason: ''
};
const input = payload => guard({ topic: 'group19/parcel/visual', payload, retain: false },
    context, node, Buffer);

assert.equal(input(snapshot).payload.synced, true);
assert.equal(input({ ...snapshot, seq: 2, state: 'SORTING' }).payload.synced, false);
assert.equal(input({ ...snapshot, seq: 3, event: 'SNAPSHOT', gate_active: true }).payload.synced, false);
assert.equal(input({ ...snapshot, seq: 4, event: 'SNAPSHOT' }).payload.synced, true);
assert.equal(warnings.length, 2);
console.log('MINI conveyor sync regression passed');
