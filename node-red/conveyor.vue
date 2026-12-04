<template>
  <section class="parcel-conveyor" aria-label="Conveyor Simulation MINI">
    <header class="cv-header">
      <div><span class="cv-eyebrow">ESP32 MINI · 1 BELT · 3 BINS</span><h2>Conveyor Simulation</h2></div>
      <div class="cv-badges">
        <span class="cv-motor" :class="{ 'cv-motor-on': model.motor }">MOTOR: {{ model.motor ? 'ON' : 'OFF' }}</span>
        <span class="cv-status" :class="'cv-' + model.phase.toLowerCase()">{{ model.phase }}</span>
      </div>
    </header>
    <div class="cv-connection" :class="{ 'cv-offline': !model.synced }" role="status">
      <i></i>{{ model.synced ? 'Đồng bộ với ESP32 MINI' : 'MẤT ĐỒNG BỘ — ' + model.notice }}
    </div>
    <div v-if="model.phase === 'IDLE'" class="cv-waiting" role="status">WAITING FOR PARCEL (30g–300g)</div>
    <div class="cv-meta">
      <div><small>KHỐI LƯỢNG</small><strong>{{ model.weight === null ? '—' : (model.weight * 1000).toFixed(0) + ' g (' + model.weight.toFixed(3) + ' kg)' }}</strong></div>
      <div><small>PHÂN LOẠI / MÁNG</small><strong>{{ model.bin ? model.className + ' / MÁNG ' + model.bin : 'Chờ cân ổn định' }}</strong></div>
      <div class="cv-id"><small>{{ model.phase === 'IDLE' ? 'MÃ KIỆN CUỐI' : 'MÃ BƯU KIỆN' }}</small><span>{{ model.parcelId || 'Chưa có bưu kiện' }}</span></div>
    </div>
    <div v-if="model.phase === 'ERROR'" class="cv-warning" role="alert">DỪNG AN TOÀN · {{ model.notice || 'Kiểm tra cân / cảm biến IR' }}</div>
    <div class="cv-scroll">
      <svg viewBox="0 0 960 350" class="cv-scene" role="img" aria-label="Bàn cân độc lập, servo cấp liệu, 1 băng chuyền mini, 3 cảm biến IR và 3 máng">
        <defs>
          <linearGradient id="cv-belt" x2="0" y2="1"><stop stop-color="#64748b"/><stop offset="1" stop-color="#334155"/></linearGradient>
          <pattern id="cv-tread" width="32" height="70" patternUnits="userSpaceOnUse"><path d="M0 0V70" stroke="#94a3b8" stroke-width="2"/></pattern>
          <filter id="cv-shadow"><feDropShadow dx="0" dy="4" stdDeviation="5" flood-opacity=".12"/></filter>
        </defs>
        <!-- Independent Weighing Platform + Servo FEEDER -->
        <text x="95" y="40" text-anchor="middle" class="cv-station-title">BÀN CÂN ĐỘC LẬP</text>
        <rect x="26" y="108" width="138" height="82" rx="12" fill="#e0f2fe" stroke="#0284c7" stroke-width="2.5"/>
        <text x="95" y="214" text-anchor="middle" class="cv-sub-label">HX711 (5kg)</text>
        <g transform="translate(22, 149)">
          <circle r="12" fill="#e2e8f0" stroke="#475569" stroke-width="3"/>
          <g class="cv-arm" :style="{ transform: 'translateX(' + (model.feederActive ? 54 : 0) + 'px)', transitionDuration: model.phase === 'ERROR' || !model.synced ? '0s' : '.25s' }">
            <path d="M0 0H42" stroke="#0284c7" stroke-width="9" stroke-linecap="round"/>
            <rect x="38" y="-18" width="8" height="36" rx="3" fill="#0369a1"/>
          </g>
          <text x="14" y="-56" text-anchor="middle" class="cv-servo-label">FEEDER</text>
        </g>

        <!-- Single Mini Conveyor Belt -->
        <text x="515" y="40" text-anchor="middle" class="cv-station-title">BĂNG CHUYỀN MINI (1 MOTOR TT 5V)</text>
        <path d="M225 196V224M805 196V224" stroke="#94a3b8" stroke-width="8" stroke-linecap="round"/>
        <rect x="190" y="108" width="645" height="84" rx="42" fill="#cbd5e1"/>
        <rect x="201" y="119" width="623" height="62" rx="31" fill="url(#cv-belt)"/>
        <svg x="201" y="119" width="623" height="62" overflow="hidden">
          <g :class="['cv-treads', { 'cv-running': model.synced && model.motor && model.phase !== 'ERROR' }]">
            <rect x="-32" width="700" height="70" fill="url(#cv-tread)"/>
          </g>
        </svg>

        <!-- 3 IR Sensors: IR_BIN1, IR_BIN2, IR_BIN3 -->
        <g v-for="(x, i) in [355, 585, 790]" :key="'ir'+i">
          <text :x="x" y="78" text-anchor="middle" class="cv-ir-label">IR_BIN{{ i + 1 }}</text>
          <rect :x="x-13" y="87" width="26" height="15" rx="4" :fill="model.ir[i] ? '#ef4444' : '#0f766e'"/>
          <line :x1="x" :x2="x" y1="104" y2="191" :stroke="model.ir[i] ? '#ef4444' : '#5eead4'" stroke-dasharray="4 5" opacity=".7"/>
        </g>

        <!-- 2 Diverter Servos: S1 LIGHT (Bin 1) & S2 NORMAL (Bin 2) -->
        <g v-for="(cfg, idx) in [{bin:1,x:355,name:'S1 · LIGHT'},{bin:2,x:585,name:'S2 · NORMAL'}]" :key="'gate'+idx" :transform="'translate('+(cfg.x-26)+',102)'">
          <circle r="13" fill="#e2e8f0" stroke="#475569" stroke-width="3"/>
          <g class="cv-arm" :style="{ transform: 'rotate(' + (model.gateBin === cfg.bin ? 60 : 0) + 'deg)', transitionDuration: model.phase === 'ERROR' || !model.synced ? '0s' : '.2s' }">
            <path d="M0 0H70" stroke="#334155" stroke-width="10" stroke-linecap="round"/>
            <path d="M16 -2H64" stroke="#f8fafc" stroke-width="2" stroke-linecap="round"/>
          </g>
          <text x="20" y="-44" text-anchor="middle" class="cv-servo-label">{{ cfg.name }}</text>
        </g>

        <!-- Bin 1 (LIGHT) & Bin 2 (NORMAL) -->
        <g v-for="b in [{id:1,x:355,name:'LIGHT',fill:'#dcfce7',stroke:'#22c55e'},{id:2,x:585,name:'NORMAL',fill:'#fef9c3',stroke:'#eab308'}]" :key="'bin'+b.id">
          <path :d="'M'+(b.x-42)+' 194L'+(b.x-58)+' 246H'+(b.x+58)+'L'+(b.x+42)+' 194'" :fill="b.fill" opacity=".6"/>
          <rect :x="b.x-72" y="246" width="144" height="82" rx="12" :fill="b.fill" :stroke="b.stroke" stroke-width="2"/>
          <text :x="b.x" y="274" text-anchor="middle" class="cv-bin-number">MÁNG {{ b.id }}</text>
          <text :x="b.x" y="308" text-anchor="middle" class="cv-bin-name">{{ b.name }}</text>
        </g>

        <!-- Bin 3 (OVERLOAD - End of Belt, NO Servo) -->
        <path d="M835 119H940V205H852V181H835" fill="#fee2e2" stroke="#ef4444" stroke-width="2"/>
        <text x="892" y="246" text-anchor="middle" class="cv-bin-number">MÁNG 3</text>
        <text x="892" y="272" text-anchor="middle" class="cv-bin-name">OVERLOAD</text>
        <text x="892" y="294" text-anchor="middle" class="cv-sub-label">IR_BIN3 (NO SERVO)</text>

        <!-- Parcel Box -->
        <g v-if="model.visible" :transform="'translate('+position.x+','+position.y+')'" class="cv-box" filter="url(#cv-shadow)">
          <rect x="-22" y="-18" width="44" height="36" rx="3" fill="#b77943" stroke="#7c4a24" stroke-width="2"/>
          <path d="M-22 -18L-14 -26H30L22 -18Z" fill="#d6a16b" stroke="#7c4a24"/>
          <path d="M22 -18L30 -26V10L22 18Z" fill="#94602e" stroke="#7c4a24"/>
          <path d="M-4 -18H4V18H-4Z" fill="#efd0a3"/>
        </g>
      </svg>
    </div>
    <footer class="cv-footer">
      <span>{{ stageLabel }}</span>
      <span>Minh họa theo sự kiện ESP32 · IR xác nhận tại điểm gạt/cuối băng</span>
    </footer>
  </section>
</template>
<script>
export default {
  data() {
    return {
      model: {
        boot: '', seq: 0, phase: 'IDLE', stage: 'IDLE', parcelId: '', className: 'UNKNOWN',
        bin: 0, weight: null, confirmed: false, visible: false, motor: false,
        feederActive: false, gateBin: 0, synced: false, ready: false,
        notice: 'Chờ snapshot ESP32 MINI', ir: [false, false, false], x: 95, y: 149
      },
      position: { x: 95, y: 149 }, motion: null, lastVisualAt: 0,
      stationX: [95, 355, 585, 892]
    }
  },
  computed: {
    stageLabel() {
      if (!this.model.synced) return 'Đã đóng băng vị trí'
      if (this.model.phase === 'IDLE' && !this.model.ready) return 'Chờ bàn cân & 3 IR nhả sạch'
      const labels = {
        IDLE: 'Sẵn sàng (30g–300g)', SCALE_DETECT: 'Phát hiện hộp trên bàn cân',
        CLASSIFIED: 'Đã phân loại', FEEDER_PUSH: 'Servo FEEDER đang đẩy sang băng chuyền',
        FEEDER_RETURN: 'FEEDER trở về — đang vận chuyển', BIN_ARRIVED: 'Đã tới trạm đích',
        SERVO_PUSH: 'Đang gạt — chờ cảm biến nhả', SERVO_RETURN: 'Cần gạt trở về',
        SORTED: 'Hoàn tất chu trình (đã gửi completed)', ERROR: 'ERROR — dừng an toàn',
        RECOVERING: 'Khôi phục outbox NVS'
      }
      return labels[this.model.stage] || this.model.stage
    }
  },
  watch: { msg: function (msg) { this.handleMessage(msg) } },
  mounted() {
    this._cvRuntime = { active: true, frame: 0, timer: 0 }
    this._cvRuntime.timer = setInterval(() => this.checkConnection(), 1000)
    this.handleMessage(this.msg)
  },
  unmounted() {
    if (!this._cvRuntime) return
    this._cvRuntime.active = false
    cancelAnimationFrame(this._cvRuntime.frame)
    clearInterval(this._cvRuntime.timer)
  },
  methods: {
    handleMessage(msg) {
      if (!msg || typeof msg !== 'object' || msg.payload === undefined || msg.payload === null) return
      let payload = msg.payload
      if (typeof payload === 'string') {
        try { payload = JSON.parse(payload) } catch (_) { return }
      }
      this.consume(payload)
    },
    scheduleFrame() {
      const rt = this._cvRuntime
      if (!rt || !rt.active || rt.frame || !this.motion || !this.model.synced || this.model.phase === 'ERROR') return
      rt.frame = requestAnimationFrame(t => { rt.frame = 0; if (rt.active) this.frame(t) })
    },
    reduceConveyor(previous, e) {
      const X = this.stationX
      if (!e) return previous
      if (e.kind === 'link') return { ...previous, synced: false, notice: e.reason || 'Mất kết nối' }
      if (e.kind !== 'visual') return previous
      if (previous.boot === e.boot_id && e.seq <= previous.seq) return previous
      const m = {
        ...previous, boot: e.boot_id, seq: e.seq, phase: e.state, stage: e.stage,
        parcelId: e.parcel_id, className: e.class, bin: e.bin, weight: e.weight,
        confirmed: e.completed === true, synced: true, ready: e.ready,
        motor: e.motor, feederActive: e.feeder_active,
        notice: e.reason || '', ir: e.ir.slice(), gateBin: e.gate_active ? e.bin : 0
      }
      if (e.state === 'ERROR') { m.visible = Boolean(e.parcel_id); m.gateBin = 0; return m }
      m.visible = Boolean(e.parcel_id) && e.state !== 'IDLE'
      if (!m.visible) { m.gateBin = 0; return m }
      if (e.state === 'WEIGHING') { m.x = X[0]; m.y = 149; return m }
      if (e.state === 'FEEDING') { m.x = e.feeder_active ? 220 : 255; m.y = 149; return m }
      if (e.state === 'SORTED') {
        if (!e.completed || !e.bin) { m.visible = false; return m }
        m.x = X[e.bin]; m.y = e.bin === 3 ? 149 : 280; return m
      }
      if (e.bin === 3) { m.x = e.stage === 'BIN_ARRIVED' ? 790 : 720; m.y = 149; return m }
      if (e.stage === 'SERVO_PUSH' || e.stage === 'SERVO_RETURN') { m.x = X[e.bin]; m.y = 212 }
      else if (e.stage === 'BIN_ARRIVED') { m.x = X[e.bin]; m.y = 149 }
      else { m.x = X[e.bin] - 64; m.y = 149 }
      return m
    },
    consume(e) {
      if (!e || typeof e !== 'object' || Array.isArray(e) || !['visual', 'link'].includes(e.kind)) return
      if (e.kind === 'visual' && (!Array.isArray(e.ir) || e.ir.length !== 3 ||
          !['IDLE', 'WEIGHING', 'FEEDING', 'SORTING', 'SORTED', 'ERROR'].includes(e.state))) {
        this.model = this.reduceConveyor(this.model, { kind: 'link', reason: 'Dữ liệu visual không hợp lệ' })
        return
      }
      const old = this.model
      e = { ...e, reason: typeof e.reason === 'string' ? e.reason.slice(0, 240) : '' }
      const next = this.reduceConveyor(old, e)
      if (next === old) return
      this.model = next
      if (e.kind === 'visual') this.lastVisualAt = Date.now()
      if (!next.synced || next.phase === 'ERROR') return
      if (!next.visible) { this.motion = null; return }
      if (next.parcelId !== old.parcelId || next.boot !== old.boot) {
        this.position = e.event === 'SNAPSHOT' ? { x: next.x, y: next.y } : { x: 95, y: 149 }
        this.motion = null
      }
      if (next.x !== old.x || next.y !== old.y || !old.synced || next.parcelId !== old.parcelId) {
        this.motion = { from: { ...this.position }, to: { x: next.x, y: next.y }, started: 0,
          duration: next.phase === 'SORTED' ? 600 : 900 }
      }
      this.scheduleFrame()
    },
    frame(time) {
      if (this.motion && this.model.synced && this.model.phase !== 'ERROR') {
        const a = this.motion
        if (!a.started) a.started = time
        const p = Math.min(1, (time - a.started) / a.duration)
        const ease = 1 - Math.pow(1 - p, 3)
        this.position = { x: a.from.x + (a.to.x - a.from.x) * ease, y: a.from.y + (a.to.y - a.from.y) * ease }
        if (p === 1) this.motion = null
      }
      this.scheduleFrame()
    },
    checkConnection() {
      if (this.model.synced && Date.now() - this.lastVisualAt > 7000) {
        this.model = this.reduceConveyor(this.model, { kind: 'link', reason: 'Mất heartbeat ESP32 (>7s)' })
      }
    }
  }
}
</script>
<style>
.parcel-conveyor{font-family:system-ui,sans-serif;background:#fff;color:#0f172a;border:1px solid #e2e8f0;border-radius:16px;padding:18px;box-sizing:border-box;overflow:hidden}
.parcel-conveyor .cv-header{display:flex;justify-content:space-between;gap:10px;align-items:center}.parcel-conveyor h2{font-size:20px;font-weight:750;margin:2px 0 0}
.parcel-conveyor .cv-eyebrow{font-size:10px;font-weight:700;color:#64748b;letter-spacing:1.2px}
.parcel-conveyor .cv-badges{display:flex;gap:8px;align-items:center}
.parcel-conveyor .cv-motor{font-size:11px;font-weight:700;padding:6px 10px;border-radius:16px;background:#f1f5f9;color:#475569}
.parcel-conveyor .cv-motor-on{background:#dbeafe;color:#1d4ed8}
.parcel-conveyor .cv-status{font-size:11px;font-weight:800;padding:6px 11px;border-radius:16px;background:#f1f5f9;color:#475569}
.parcel-conveyor .cv-weighing{background:#fef3c7;color:#92400e}.parcel-conveyor .cv-feeding,.parcel-conveyor .cv-sorting{background:#dbeafe;color:#1d4ed8}.parcel-conveyor .cv-sorted{background:#dcfce7;color:#166534}.parcel-conveyor .cv-error{background:#fee2e2;color:#b91c1c}
.parcel-conveyor .cv-connection{font-size:12px;color:#0f766e;display:flex;align-items:center;gap:7px;margin-top:10px}.parcel-conveyor .cv-connection i{width:7px;height:7px;border-radius:50%;background:currentColor}.parcel-conveyor .cv-offline{color:#b45309}
.parcel-conveyor .cv-waiting{margin-top:10px;padding:8px 12px;border-radius:8px;background:#f1f5f9;color:#475569;font-size:12px;font-weight:700}
.parcel-conveyor .cv-meta{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:14px 0 8px}.parcel-conveyor .cv-meta>div{background:#f8fafc;border-radius:8px;padding:9px 11px}.parcel-conveyor .cv-meta small{display:block;font-size:9px;color:#64748b;font-weight:700;margin-bottom:3px}.parcel-conveyor .cv-meta strong{font-size:15px}.parcel-conveyor .cv-id{grid-column:1/-1}.parcel-conveyor .cv-id span{font-family:ui-monospace,monospace;font-size:10px;overflow-wrap:anywhere}
.parcel-conveyor .cv-warning{padding:8px 11px;border-radius:8px;margin-top:8px;font-size:12px;background:#fef2f2;color:#b91c1c;font-weight:600}
.parcel-conveyor .cv-scroll{overflow-x:auto;margin:6px -4px}.parcel-conveyor .cv-scene{width:100%;height:auto;aspect-ratio:960/350;display:block}
.parcel-conveyor .cv-station-title{font-size:13px;font-weight:700;fill:#64748b}.parcel-conveyor .cv-ir-label{font-size:14px;font-weight:700;fill:#0f766e}.parcel-conveyor .cv-servo-label{font-size:13px;font-weight:700;fill:#475569}.parcel-conveyor .cv-bin-number{font-size:14px;font-weight:700;fill:#64748b}.parcel-conveyor .cv-bin-name{font-size:17px;font-weight:800;fill:#334155}.parcel-conveyor .cv-sub-label{font-size:12px;font-weight:650;fill:#475569}
.parcel-conveyor .cv-arm{transition:transform .2s ease;transform-origin:0 0}.parcel-conveyor .cv-treads{animation:cv-belt-run 1.2s linear infinite;animation-play-state:paused}.parcel-conveyor .cv-treads.cv-running{animation-play-state:running}@keyframes cv-belt-run{to{transform:translateX(32px)}}
.parcel-conveyor .cv-footer{border-top:1px solid #f1f5f9;padding-top:8px;display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;font-size:10px;color:#64748b}.parcel-conveyor .cv-footer span:first-child{font-weight:700;color:#334155}
</style>
