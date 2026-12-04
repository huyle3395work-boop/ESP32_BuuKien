// Offline regression: executes the actual exported Function code, with file IO in temp dirs.
// Does not deploy Node-RED, connect MQTT, or write to the live user directory.
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const ROOT = __dirname;
const code = fs.readFileSync(path.join(ROOT, 'functions/parcel-ledger.js'), 'utf8');
const run = new Function('msg', 'context', 'node', 'Buffer', code);
const completed = (id, cls = 'MEDIUM', weight = .64, threshold = 1) => ({
    topic: 'group19/parcel/completed', payload: {
        event: 'SORTED', parcel_id: id, class: cls, weight, threshold,
        bin: { EMPTY: 1, MEDIUM: 2, HEAVY: 3, OVERLOAD: 4 }[cls]
    }, retain: false
});
class Harness {
    constructor(dir) {
        this.dir = dir;
        this.memory = new Map();
        this.context = { get: k => this.memory.get(k), set: (k, v) => this.memory.set(k, v) };
        this.errors = []; this.warnings = []; this.io = []; this.charts = [];
        this.node = { error: e => this.errors.push(e), warn: e => this.warnings.push(e), status() {} };
        this.auto = true;
    }
    get state() { return this.memory.get('parcelLedger'); }
    get journal() { return path.join(this.dir, 'parcel-events.jsonl'); }
    get csv() { return path.join(this.dir, 'parcel-history.csv'); }
    input(msg) {
        const out = run(msg, this.context, this.node, Buffer);
        this.view = out[1].payload;
        if (out[0]) this.io.push({ type: 'journal', msg: out[0] });
        if (out[2]) this.io.push({ type: 'csv', msg: out[2] });
        if (out[3]) this.charts.push(out[3]);
        if (this.auto && !this.draining) this.drain();
    }
    oneWrite() {
        const task = this.io.shift();
        if (!task) return;
        if (this.failWrites) {
            this.input({ _kind: 'storage_error', error: { message: 'EACCES test' } });
        } else {
            if (task.type === 'journal') fs.appendFileSync(this.journal, task.msg.payload + '\n');
            else fs.writeFileSync(this.csv, task.msg.payload);
            this.input({ _kind: task.type === 'journal' ? 'journal_done' : 'csv_done', _txn: task.msg._txn });
        }
    }
    drain() { this.draining = true; while (this.io.length) this.oneWrite(); this.draining = false; }
    load() { this.input({ _kind: 'load', payload: fs.existsSync(this.journal) ? fs.readFileSync(this.journal, 'utf8') : '' }); }
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'parcel-dashboard-test-'));
try {
    let h = new Harness(dir);
    // MQTT can arrive before restore finishes: queue it, persist it, then count it.
    h.input(completed('boot-a:0001'));
    assert.equal(h.view.total, 0); assert.equal(h.view.ready, false);
    h.load(); assert.equal(h.view.total, 1); assert.equal(h.view.ready, true);
    h.input(completed('boot-a:0002')); // Same class, different parcel: MUST count.
    assert.equal(h.view.total, 2); assert.equal(h.view.counts.MEDIUM, 2);
    for (let i = 0; i < 5; i++) h.input(completed('boot-a:0001'));
    assert.equal(h.view.total, 2);
    const retained = completed('retained-old'); retained.retain = true; h.input(retained);
    assert.equal(h.view.total, 2);
    h.input({ topic: 'group19/parcel/class', payload: 'HEAVY' });
    h.input({ topic: 'group19/parcel/status', payload: 'SORTED' });
    assert.equal(h.view.total, 2); assert.match(h.view.health, /NOT COUNTED/);
    h.input({ topic: 'group19/parcel/bin', payload: '3' }); assert.equal(h.view.currentBin, 3);
    h.input({ topic: 'group19/parcel/status', payload: 'IDLE' }); assert.equal(h.view.currentBin, '--');
    h.input({ topic: 'group19/parcel/weight', payload: '0.64' });
    assert.equal(h.charts.at(-1).payload.weight, .64);
    h.input(completed('boot-a:0001', 'HEAVY', 2.01));
    assert.equal(h.view.total, 2); assert.match(h.view.health, /conflicting/);
    for (const bad of [
        { event: 'SORTED', parcel_id: 'bad', class: 'EMPTY', weight: 0, threshold: 1, bin: 1 },
        { event: 'SORTED', parcel_id: 'bad', class: 'HEAVY', weight: 2.01, threshold: 1, bin: 2 },
        { event: 'SORTED', parcel_id: '=spreadsheet', class: 'EMPTY', weight: .2, threshold: 1, bin: 1 }
    ]) h.input({ topic: 'group19/parcel/completed', payload: bad });
    h.input({ topic: 'group19/parcel/completed', payload: 'broken json' });
    assert.equal(h.view.total, 2); assert.equal(h.view.ready, true);
    h.input({ topic: 'parcel/reset_counters', payload: { confirm: false, request_id: 'reset-1' } });
    assert.equal(h.view.total, 2);
    const reset = { topic: 'parcel/reset_counters', payload: { confirm: true, request_id: 'reset-1' } };
    h.input(reset); assert.equal(h.view.total, 0);
    h.input(completed('boot-a:0001')); assert.equal(h.view.total, 0); // Keep dedup IDs after reset.
    h.input(completed('boot-a:0003')); assert.equal(h.view.total, 1);
    h.input(reset); assert.equal(h.view.total, 1); // Same reset request cannot reset twice.
    assert.equal(fs.readFileSync(h.csv, 'utf8').trim().split(/\r?\n/).length, 4);
    // Normal restart/redeploy: restore ID history AND counts since the last reset.
    h = new Harness(dir); h.load(); assert.equal(h.view.total, 1);
    h.input(completed('boot-a:0002')); assert.equal(h.view.total, 1);
    h.input(completed('boot-a:0004', 'EMPTY', .20));
    h.input(completed('boot-a:0005', 'HEAVY', 2.01));
    h.input(completed('boot-a:0006', 'OVERLOAD', 4.07));
    assert.deepEqual(h.view.counts, { EMPTY: 1, MEDIUM: 1, HEAVY: 1, OVERLOAD: 1 });
    // Failure between journal and CSV: next start reconstructs CSV without recounting.
    h.auto = false; h.input(completed('boot-a:0007')); h.oneWrite();
    assert.equal(h.state.pending.stage, 'csv');
    h = new Harness(dir); h.load(); assert.equal(h.view.total, 5);
    h.input(completed('boot-a:0007')); assert.equal(h.view.total, 5);
    const csv = fs.readFileSync(h.csv, 'utf8');
    assert.ok(csv.startsWith('timestamp,parcel_id,weight,class,threshold,bin\r\n'));
    assert.match(csv, /"boot-a:0007"/); assert.match(csv, /"OVERLOAD"/);
    // File error: no undurable new count and no continued counting.
    h.failWrites = true; h.input(completed('boot-a:0008'));
    assert.equal(h.view.total, 5); assert.equal(h.view.ready, false);
    h.input(completed('boot-a:0009')); assert.equal(h.view.total, 5);
    // Corrupt/incomplete history: fail closed instead of discarding IDs.
    h = new Harness(dir); h.input({ _kind: 'load', payload: '{partial' });
    assert.equal(h.view.ready, false); assert.match(h.view.health, /Incomplete/);
    const render = new Function('msg', fs.readFileSync(path.join(ROOT, 'functions/render-counters.js'), 'utf8'));
    assert.equal(render({ payload: h.view })[4].payload, '--');

    const addon = JSON.parse(fs.readFileSync(path.join(ROOT, 'dashboard-addon.import.json')));
    const preview = JSON.parse(fs.readFileSync(path.join(ROOT, 'flows.upgraded.PREVIEW-ONLY.json')));
    const backupPath = fs.readdirSync(path.join(ROOT, 'backups')).find(f => f.startsWith('flows.before-'));
    const original = JSON.parse(fs.readFileSync(path.join(ROOT, 'backups', backupPath)));
    assert.deepEqual(preview.slice(0, original.length), original);
    for (const type of ['ui-base', 'ui-page', 'ui-group']) {
        assert.equal(addon.filter(n => n.type === type).length, 0);
        assert.equal(preview.filter(n => n.type === type).length, original.filter(n => n.type === type).length);
    }
    const ids = new Set(preview.map(n => n.id)); assert.equal(ids.size, preview.length);
    for (const n of addon) {
        for (const key of ['z', 'group', 'broker']) if (n[key]) assert.ok(ids.has(n[key]));
        for (const links of n.wires) for (const target of links) assert.ok(ids.has(target));
        if (n.type === 'function') new Function('msg', 'context', 'node', 'Buffer', n.func);
    }
    assert.equal(addon.find(n => n.name === 'Parcel ledger').func, code);
    const template = addon.find(n => n.type === 'ui-template');
    assert.equal(template.storeOutMessages, false); assert.equal(template.resendOnRefresh, false);
    assert.match(template.format, /v-dialog/); assert.match(template.format, /confirm: true/);
    assert.ok(addon.find(n => n.type === 'ui-chart').xAxisType === 'time');
    const expectedHash = fs.readFileSync(path.join(ROOT, 'source.sha256'), 'utf8').split(/\s/)[0];
    const liveDisk = fs.readFileSync('C:/Users/lequo/.node-red/flows.json');
    assert.equal(crypto.createHash('sha256').update(liveDisk).digest('hex'), expectedHash);
    console.log('PASS: unique same-class parcels; duplicate/retained/legacy rejection; confirmed reset; persistent dedup after reset/restart; CSV recovery; storage errors; IDs/wiring/dashboard reuse; live flows.json unchanged.');
} finally {
    fs.rmSync(dir, { recursive: true, force: true }); // Only this test-created temp directory.
}
