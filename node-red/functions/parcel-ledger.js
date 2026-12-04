// Node-RED Function (MINI 3-Class): outputs [append journal, dashboard view, write CSV, chart].
// Only self-contained SORTED events with a globally unique parcel_id are counted.
// Classes: LIGHT (bin 1, 0.03..threshold), NORMAL (bin 2, >threshold..0.20), OVERLOAD (bin 3, >0.20..0.30).
// Legacy 4-class CSV (parcel-history.csv) is preserved untouched as an archive.
const classes = { LIGHT: 1, NORMAL: 2, OVERLOAD: 3 };
const blank = () => ({ LIGHT: 0, NORMAL: 0, OVERLOAD: 0 });
let s = context.get('parcelLedgerMini');
if (!s) s = {
    loaded: false, ready: false, fault: '', notice: 'Waiting for persistent MINI history',
    counts: blank(), seen: {}, resets: {}, events: [], queue: [], pending: null,
    sequence: 0, session: Date.now().toString(36), currentBin: null, status: 'IDLE'
};
const out = [null, null, null, null];
const stamp = () => new Date().toISOString();
function idOK(id) {
    return typeof id === 'string' && /^[A-Za-z0-9][A-Za-z0-9._:-]{0,159}$/.test(id);
}
function validateEvent(e) {
    if (!e || typeof e !== 'object' || Array.isArray(e) || e.event !== 'SORTED' ||
        !idOK(e.parcel_id) || !Object.prototype.hasOwnProperty.call(classes, e.class)) {
        throw Error('Expected SORTED + unique parcel_id + LIGHT/NORMAL/OVERLOAD');
    }
    if (typeof e.weight !== 'number' || !Number.isFinite(e.weight) || e.weight < 0.03 || e.weight > 0.30 ||
        typeof e.threshold !== 'number' || !Number.isFinite(e.threshold) || e.threshold < 0.05 || e.threshold > 0.19 ||
        e.bin !== classes[e.class]) {
        throw Error('Invalid MINI weight (0.03-0.30kg), threshold (0.05-0.19kg) or class/bin');
    }
    const expected = e.weight <= e.threshold ? 'LIGHT' : e.weight <= 0.20 ? 'NORMAL' : 'OVERLOAD';
    if (expected !== e.class) throw Error('Weight/class disagree with applied threshold');
    return e;
}
function sameParcel(a, b) {
    return ['parcel_id', 'weight', 'class', 'threshold', 'bin'].every(k => a[k] === b[k]);
}
function apply(record) {
    if (record.type === 'RESET') {
        if (!idOK(record.reset_id)) throw Error('Invalid reset_id');
        const key = '$' + record.reset_id;
        if (!s.resets[key]) { s.counts = blank(); s.resets[key] = true; }
    } else if (record.type === 'SORTED') {
        validateEvent(record);
        const key = '$' + record.parcel_id;
        if (s.seen[key]) {
            if (!sameParcel(s.seen[key], record)) throw Error('Conflicting reused parcel_id');
            return;
        }
        s.seen[key] = record;
        s.events.push(record);
        s.counts[record.class]++;
    } else throw Error('Unknown journal record type');
}
function csv() {
    const quote = v => '"' + String(v).replace(/"/g, '""') + '"';
    const columns = ['timestamp', 'parcel_id', 'weight', 'class', 'threshold', 'bin'];
    return columns.join(',') + '\r\n' + s.events.map(e => columns.map(k => quote(e[k])).join(',')).join('\r\n') +
        (s.events.length ? '\r\n' : '');
}
function txn() { return s.session + '-' + (++s.sequence); }
function pump() {
    if (!s.ready || s.fault || s.pending) return;
    while (s.queue.length) {
        const record = s.queue.shift();
        if (record.type === 'SORTED' && s.seen['$' + record.parcel_id]) {
            if (!sameParcel(s.seen['$' + record.parcel_id], record)) {
                s.notice = 'Rejected: conflicting reused parcel_id';
                node.warn(s.notice);
            }
            continue;
        }
        if (record.type === 'RESET' && s.resets['$' + record.reset_id]) continue;
        s.pending = { record, txn: txn(), stage: 'journal' };
        out[0] = { payload: JSON.stringify(record), _txn: s.pending.txn };
        break;
    }
}
try {
    if (msg._kind === 'storage_error') {
        throw Error('Storage error: ' + (msg.error && msg.error.message || msg.payload || 'unknown'));
    } else if (msg._kind === 'load') {
        if (!s.loaded) {
            const text = String(msg.payload || '');
            if (text && !text.endsWith('\n')) throw Error('Incomplete journal tail; restore/repair before counting');
            for (const line of text.split(/\r?\n/)) {
                if (!line) continue;
                const record = JSON.parse(line);
                if (typeof record.timestamp !== 'string' || !Number.isFinite(Date.parse(record.timestamp))) {
                    throw Error('Invalid journal timestamp');
                }
                apply(record);
            }
            s.loaded = true;
            s.pending = { restore: true, txn: txn(), stage: 'csv' };
            out[2] = { payload: csv(), _txn: s.pending.txn };
        }
    } else if (msg._kind === 'journal_done') {
        if (s.pending && s.pending.stage === 'journal' && msg._txn === s.pending.txn) {
            apply(s.pending.record);
            if (s.pending.record.type === 'SORTED') {
                s.currentBin = s.pending.record.bin;
                s.status = 'SORTED';
            }
            s.pending.stage = 'csv';
            out[2] = { payload: csv(), _txn: s.pending.txn };
        }
    } else if (msg._kind === 'csv_done') {
        if (s.pending && s.pending.stage === 'csv' && msg._txn === s.pending.txn) {
            if (s.pending.restore || (s.pending.record && s.pending.record.type === 'SORTED')) {
                out[3] = { topic: 'Weight', action: 'replace', payload: s.events.slice(-1000).map(e => ({
                    timestamp: Date.parse(e.timestamp), weight: e.weight
                })) };
            }
            s.pending = null;
            s.ready = true;
            s.notice = 'Ready (MINI 3-class): only unique completed events are counted';
        }
    } else if (msg.topic === 'parcel/reset_counters') {
        if (!msg.payload || msg.payload.confirm !== true || !idOK(msg.payload.request_id)) {
            s.notice = 'Reset rejected: explicit confirmation/request_id required';
        } else if (s.fault || !s.ready) {
            s.notice = 'Reset unavailable while storage is not ready';
        } else {
            s.queue.push({ type: 'RESET', reset_id: msg.payload.request_id, timestamp: stamp() });
        }
    } else if (msg.topic === 'group19/parcel/completed') {
        if (msg.retain === true) {
            s.notice = 'Retained completed event ignored';
        } else {
            let e = msg.payload;
            if (Buffer.isBuffer(e)) e = e.toString('utf8');
            if (typeof e === 'string') e = JSON.parse(e);
            validateEvent(e);
            if (!s.fault) s.queue.push({
                type: 'SORTED', event: 'SORTED', parcel_id: e.parcel_id, timestamp: stamp(),
                weight: e.weight, class: e.class, threshold: e.threshold, bin: e.bin
            });
        }
    } else if (msg.topic === 'group19/parcel/bin') {
        const bin = Number(msg.payload);
        if (Number.isInteger(bin) && bin >= 1 && bin <= 3) s.currentBin = bin;
    } else if (msg.topic === 'group19/parcel/status') {
        s.status = String(msg.payload);
        if (s.status === 'IDLE') s.currentBin = null;
    } else if (msg.topic === 'group19/parcel/weight' && msg.retain !== true) {
        const weight = Number(msg.payload);
        if (String(msg.payload).trim() !== '' && Number.isFinite(weight) && weight >= 0 && weight <= 0.30) {
            out[3] = { topic: 'Weight', payload: { timestamp: Date.now(), weight } };
        }
    }
    if (s.queue.length > 1000) throw Error('Queue limit reached; storage/publisher needs attention');
    pump();
} catch (err) {
    if (msg._kind || String(err.message).includes('Queue limit')) {
        s.fault = err.message;
        s.ready = false;
        node.error(s.fault);
    } else {
        s.notice = 'Rejected: ' + err.message;
        node.warn(s.notice);
    }
}
const total = Object.values(s.counts).reduce((a, b) => a + b, 0);
out[1] = { payload: {
    counts: { ...s.counts }, total, currentBin: s.currentBin === null ? '--' : s.currentBin,
    ready: s.ready && !s.fault, health: s.fault || s.notice
} };
node.status({ fill: s.fault ? 'red' : s.ready ? 'green' : 'yellow', shape: 'dot',
    text: s.fault ? 'Storage error - counting stopped' : s.ready ? 'MINI Total ' + total : 'Restoring history' });
context.set('parcelLedgerMini', s);
return out;
