// Read-only visual stream guard for MINI 1-conveyor, 3-bin sorter.
// Never writes counters/CSV, never publishes MQTT.
const now = Date.now();
let s = context.get('conveyorStreamMini') || {
    boot: '', seq: 0, retired: [], lastAt: 0, awaitSnapshot: true, stale: false, broker: false
};
function save() { context.set('conveyorStreamMini', s); }
function link(reason) {
    save();
    return { payload: { kind: 'link', synced: false, broker_connected: s.broker,
        reason, received_at: now } };
}
if (msg.status) {
    s.broker = msg.status.fill === 'green';
    s.awaitSnapshot = true;
    return link(s.broker ? 'MQTT connected; waiting for ESP32 snapshot' : 'MQTT disconnected: animation frozen');
}
if (msg._visual_tick) {
    if (s.lastAt && now - s.lastAt > 7000 && !s.stale) {
        s.stale = true;
        s.awaitSnapshot = true;
        return link('No ESP32 heartbeat for 7s: synchronization lost');
    }
    return null;
}
if (msg.topic !== 'group19/parcel/visual') return null;
if (msg.retain === true) return null;
try {
    let e = msg.payload;
    if (Buffer.isBuffer(e)) e = e.toString('utf8');
    if (typeof e === 'string') e = JSON.parse(e);
    const events = ['SCALE_DETECT', 'CLASSIFIED', 'FEEDER_PUSH', 'FEEDER_RETURN',
        'BIN_ARRIVED', 'SERVO_PUSH', 'SERVO_RETURN', 'SORTED', 'ERROR', 'IDLE', 'SNAPSHOT', 'IR_PASS'];
    const stages = ['IDLE', 'SCALE_DETECT', 'CLASSIFIED', 'FEEDER_PUSH', 'FEEDER_RETURN',
        'BIN_ARRIVED', 'SERVO_PUSH', 'SERVO_RETURN', 'SORTED', 'ERROR', 'RECOVERING'];
    const states = ['IDLE', 'WEIGHING', 'FEEDING', 'SORTING', 'SORTED', 'ERROR'];
    const classes = { LIGHT: 1, NORMAL: 2, OVERLOAD: 3, UNKNOWN: 0 };
    const id = v => typeof v === 'string' && /^[A-Za-z0-9][A-Za-z0-9._:-]{0,159}$/.test(v);
    if (!e || typeof e !== 'object' || e.schema !== 'mini-3bin' ||
        !events.includes(e.event) || !stages.includes(e.stage) || !states.includes(e.state) ||
        !id(e.boot_id) || !(e.parcel_id === '' || id(e.parcel_id)) ||
        (e.parcel_id && !e.parcel_id.startsWith(e.boot_id + '-')) ||
        !Number.isInteger(e.seq) || e.seq < 1 || e.seq > 0xffffffff ||
        !Number.isInteger(e.uptime_ms) || e.uptime_ms < 0 ||
        !Object.prototype.hasOwnProperty.call(classes, e.class) || e.bin !== classes[e.class] ||
        !(e.weight === null || (typeof e.weight === 'number' && Number.isFinite(e.weight) && e.weight >= 0 && e.weight <= 0.30)) ||
        typeof e.threshold !== 'number' || !Number.isFinite(e.threshold) || e.threshold < 0.05 || e.threshold > 0.19 ||
        !Number.isInteger(e.station) || e.station < 0 || e.station > 3 ||
        !Array.isArray(e.ir) || e.ir.length !== 3 || e.ir.some(v => typeof v !== 'boolean') ||
        ['motor', 'feeder_active', 'gate_active', 'completed', 'ready'].some(k => typeof e[k] !== 'boolean') ||
        typeof e.reason !== 'string' || e.reason.length > 63) {
        throw Error('Invalid MINI visual schema');
    }
    if (['WEIGHING', 'FEEDING', 'SORTING'].includes(e.state) && !e.parcel_id) {
        throw Error('Active parcel has no ID');
    }
    // The belt may keep running after a parcel is sorted and while IDLE awaits the next one.
    // Completion describes the parcel, not whether the conveyor motor is powered.
    if (e.completed && (!e.parcel_id || e.bin < 1 || e.weight === null || e.weight < 0.03 ||
        !['SORTED', 'IDLE'].includes(e.state) || e.gate_active)) {
        throw Error('Completion is not confirmed by a finished ESP32 state');
    }
    if (e.event === 'SORTED' && (!e.completed || e.state !== 'SORTED' || e.stage !== 'SORTED')) {
        throw Error('Premature completion');
    }
    if (e.gate_active && (e.state !== 'SORTING' || e.bin < 1 || e.bin > 2)) {
        throw Error('Invalid diverter gate state');
    }
    if (s.retired.includes(e.boot_id)) return null;
    const newBoot = s.boot !== e.boot_id;
    if (newBoot) {
        if (s.boot) s.retired = [...s.retired, s.boot].slice(-32);
        s.boot = e.boot_id; s.seq = 0; s.awaitSnapshot = true;
    }
    if (e.seq <= s.seq) return null;
    const gap = s.seq !== 0 && e.seq > s.seq + 1;
    s.seq = e.seq;
    s.broker = true;
    s.lastAt = now;
    s.stale = false;
    const anchor = e.event === 'SNAPSHOT' || e.event === 'SCALE_DETECT';
    if ((gap || s.awaitSnapshot) && !anchor) {
        s.awaitSnapshot = true;
        return link('Missing visual stages; waiting for snapshot');
    }
    if (anchor) s.awaitSnapshot = false;
    save();
    return { payload: { ...e, kind: 'visual', synced: true, broker_connected: true,
        received_at: now, recovered: newBoot || gap } };
} catch (err) {
    s.awaitSnapshot = true;
    node.warn('Conveyor MINI: ' + err.message);
    return link('Invalid visual data; waiting for fresh ESP32 snapshot');
}
