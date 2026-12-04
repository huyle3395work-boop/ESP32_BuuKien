"""Build complete MINI 3-class Node-RED flow (1 conveyor, 3 bins: LIGHT / NORMAL / OVERLOAD).
Reuses the exact existing tab, mqtt-broker, ui-base, ui-theme, ui-page, and ui-group IDs
from backups/pre-mini-redesign-20261124/flows.live-backup.json to prevent duplicate config nodes.
Preserves legacy 4-class CSV (parcel-history.csv) untouched by writing to parcel-history-mini.csv.
Never modifies settings.js or Node-RED user credentials.
"""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BACKUP_FLOW = ROOT.parent / "backups" / "pre-mini-redesign-20261124" / "flows.live-backup.json"
OUT_MINI = ROOT / "flows.mini.json"
LIVE_FLOW = Path("C:/Users/lequo/.node-red/flows.json")

orig = json.loads(BACKUP_FLOW.read_text(encoding="utf-8"))

# Keep exact config/base/page/group/broker/tab nodes + original live telemetry widgets
keep_types = {"tab", "mqtt-broker", "ui-base", "ui-theme", "ui-page", "ui-group"}
base_nodes = [n for n in orig if n["type"] in keep_types]

tab = next(n["id"] for n in base_nodes if n["type"] == "tab")
broker = next(n["id"] for n in base_nodes if n["type"] == "mqtt-broker")
group = next(n["id"] for n in base_nodes if n["type"] == "ui-group")

nodes = list(base_nodes)


def ident(key):
    return hashlib.sha256(("group19-mini-3class-" + key).encode()).hexdigest()[:16]


def add(key, kind, x, y, wires=None, **props):
    n = dict(
        id=ident(key), type=kind, z=tab, name=key, x=x, y=y,
        wires=[[ident(k) for k in output] for output in (wires or [])],
    )
    n.update(props)
    nodes.append(n)
    return n


def fn(key, x, y, code, wires, init=""):
    return add(key, "function", x, y, wires, func=code, outputs=len(wires),
               noerr=0, initialize=init, finalize="", libs=[])


# 1. Live Telemetry & Set Threshold (MINI 0.05..0.19 kg)
add("MQTT Live Telemetry", "mqtt in", 150, 180, [["Route Telemetry"]],
    topic="group19/parcel/#", qos="0", datatype="auto-detect", broker=broker,
    nl=False, rap=True, rh=0, inputs=0)
add("Route Telemetry", "switch", 390, 180,
    [["Weight Gauge"], ["Classification"], ["Threshold Display", "Set Threshold (LIGHT max)"], ["Status Display"]],
    property="topic", propertyType="msg",
    rules=[
        {"t": "eq", "v": "group19/parcel/weight", "vt": "str"},
        {"t": "eq", "v": "group19/parcel/class", "vt": "str"},
        {"t": "eq", "v": "group19/parcel/threshold", "vt": "str"},
        {"t": "eq", "v": "group19/parcel/status", "vt": "str"},
    ],
    checkall="true", repair=False, outputs=4)
add("Weight Gauge", "ui-gauge", 680, 80, [[]], group=group, order=1, width=3, height=3,
    value="payload", valueType="msg", gtype="gauge-half", gstyle="needle",
    title="Weight (0–0.30 kg)", alwaysShowTitle=True, floatingTitlePosition="top-left",
    units="kg", icon="", prefix="", suffix="",
    segments=[
        {"from": "0", "color": "#22c55e", "text": "LIGHT", "textType": "label"},
        {"from": "0.10", "color": "#eab308", "text": "NORMAL", "textType": "label"},
        {"from": "0.20", "color": "#ef4444", "text": "OVERLOAD", "textType": "label"},
    ],
    min=0, max="0.30", sizeThickness=16, sizeGap=4, sizeKeyThickness=8,
    styleRounded=True, styleGlow=False, className="")
for order_i, (name, y) in enumerate([
    ("Classification", 140), ("Threshold Display", 190), ("Status Display", 240)
], start=2):
    add(name, "ui-text", 680, y, group=group, order=order_i, width=3, height=1,
        label=name.replace(" Display", ""), format="{{msg.payload}}", layout="row-spread",
        style=False, font="", fontSize=16, color="#717171", wrapText=False,
        className="", value="payload", valueType="msg")

add("Set Threshold (LIGHT max)", "ui-number-input", 430, 320, [["Publish Threshold"]],
    group=group, order=5, width=6, height=1, label="Set Threshold LIGHT max (0.05–0.19 kg)",
    topic="topic", topicType="msg", min="0.05", max="0.19", step="0.01",
    tooltip="LIGHT: 0.03..T | NORMAL: T..0.20 | OVERLOAD: 0.20..0.30 kg",
    delay=300, passthru=False, sendOnDelay=False, sendOnBlur=True, sendOnEnter=True,
    className="", clearable=False, icon="", iconPosition="left", iconInnerPosition="inside",
    spinner="default")
add("Publish Threshold", "mqtt out", 710, 320, [],
    topic="group19/parcel/set_threshold", qos="0", retain="false", broker=broker)

# 2. MINI 3-Class Ledger, Counters, Weight History Chart & Separate CSV
add("MINI 3-Class Ledger (Legacy CSV Archived)", "comment", 260, 460,
    info="Counts LIGHT, NORMAL, OVERLOAD via unique parcel_id on group19/parcel/completed. "
         "Writes to parcel-events-mini.jsonl and parcel-history-mini.csv, preserving legacy parcel-history.csv.")
add("Parcel Event Sub", "mqtt in", 150, 560, [["Parcel Ledger MINI"]],
    topic="group19/parcel/#", qos="1", datatype="auto-detect", broker=broker,
    nl=False, rap=True, rh=0, inputs=0)
fn("Parcel Ledger MINI", 520, 560,
   (ROOT / "functions/parcel-ledger.js").read_text(encoding="utf-8"),
   [["Append MINI Journal"], ["Render MINI Counters"], ["Write MINI CSV"], ["Weight History"]],
   init="context.set('parcelLedgerMini', undefined);")
fn("Render MINI Counters", 840, 660,
   (ROOT / "functions/render-counters.js").read_text(encoding="utf-8"),
   [[k] for k in ["LIGHT Count", "NORMAL Count", "OVERLOAD Count", "Total Parcels", "Current Bin", "Counter integrity"]])

for idx, name in enumerate([
    "LIGHT Count", "NORMAL Count", "OVERLOAD Count", "Total Parcels", "Current Bin", "Counter integrity"
]):
    add(name, "ui-text", 1140, 520 + idx * 55, group=group, order=10 + idx,
        width=6 if name in ("Total Parcels", "Counter integrity") else 2,
        height=2 if name == "Counter integrity" else 1,
        label=name, format="{{msg.payload}}", layout="row-spread", style=False,
        font="", fontSize=16, color="#717171", wrapText=(name == "Counter integrity"),
        className="", value="payload", valueType="msg")

add("Weight History", "ui-chart", 840, 960, [[]], group=group, order=17, width=6, height=4,
    label="Weight History Chart (0–0.30 kg)", chartType="line", category="topic", categoryType="msg",
    xAxisLabel="Time", xAxisProperty="timestamp", xAxisPropertyType="property", xAxisType="time",
    xAxisFormat="", xAxisFormatType="auto", xmin="", xmax="", yAxisLabel="Weight (kg)",
    yAxisProperty="weight", yAxisPropertyType="property", ymin="0", ymax="0.30", bins=10,
    action="append", stackSeries=False, pointShape="circle", pointRadius=3, showLegend=False,
    removeOlder=24, removeOlderUnit="3600", removeOlderPoints="1000", colors=["#0d74ce"],
    textColor=["#666666"], textColorDefault=True, gridColor=["#e5e5e5"], gridColorDefault=True, className="")

add("Reset Counters", "ui-template", 220, 740, [["Parcel Ledger MINI"]],
    group=group, page="", ui="", order=18, width=6, height=1, head="",
    format=(ROOT / "reset-counters.vue").read_text(encoding="utf-8"),
    templateScope="local", storeOutMessages=False, passthru=False, resendOnRefresh=False, className="")

data_dir = Path("C:/Users/lequo/.node-red/parcel-data")
journal_path = (data_dir / "parcel-events-mini.jsonl").as_posix()
csv_path = (data_dir / "parcel-history-mini.csv").as_posix()

add("Restore MINI Start", "inject", 150, 940, [["Read MINI Journal"]],
    props=[{"p": "_kind", "v": "load", "vt": "str"}, {"p": "payload", "v": "", "vt": "str"}],
    repeat="", crontab="", once=True, onceDelay=0.2, topic="")
add("Read MINI Journal", "file in", 360, 940, [["Parcel Ledger MINI"]],
    filename=journal_path, filenameType="str", format="utf8", chunk=False,
    sendError=True, encoding="utf8", allProps=False)
add("Catch Read Error", "catch", 150, 1040, [["Handle Read Error"]],
    scope=[ident("Read MINI Journal")], uncaught=False)
fn("Handle Read Error", 380, 1040,
   "const text = String(msg.error && msg.error.message || '');\n"
   "if ((msg.error && msg.error.code === 'ENOENT') || /ENOENT/.test(text)) {\n"
   "  msg._kind = 'load'; msg.payload = ''; delete msg.error;\n"
   "} else { msg._kind = 'storage_error'; }\nreturn msg;",
   [["Parcel Ledger MINI"]])
add("Append MINI Journal", "file", 840, 480, [["Journal Written"]],
    filename=journal_path, filenameType="str", appendNewline=True, createDir=True,
    overwriteFile="false", encoding="utf8")
add("Write MINI CSV", "file", 840, 860, [["CSV Written"]],
    filename=csv_path, filenameType="str", appendNewline=False, createDir=True,
    overwriteFile="true", encoding="utf8")
for label, tag, y in [("Journal Written", "journal_done", 420), ("CSV Written", "csv_done", 1080)]:
    add(label, "change", 620, y, [["Parcel Ledger MINI"]],
        rules=[{"t": "set", "p": "_kind", "pt": "msg", "to": tag, "tot": "str"}],
        action="", property="", **{"from": "", "to": "", "reg": False})
add("Catch Storage Error", "catch", 840, 1140, [["Fail Closed"]],
    scope=[ident("Append MINI Journal"), ident("Write MINI CSV")], uncaught=False)
fn("Fail Closed", 1080, 1140, "msg._kind = 'storage_error'; return msg;", [["Parcel Ledger MINI"]])

# 3. Conveyor Simulation MINI (1 Conveyor, 3 Bins, Read-only)
add("Conveyor Visual MQTT", "mqtt in", 150, 1300, [["Conveyor Guard MINI"]],
    topic="group19/parcel/visual", qos="0", datatype="auto-detect", broker=broker,
    nl=False, rap=True, rh=0, inputs=0)
fn("Conveyor Guard MINI", 520, 1300,
   (ROOT / "functions/conveyor-guard.js").read_text(encoding="utf-8"),
   [["Conveyor Simulation MINI"]],
   init="context.set('conveyorStreamMini', undefined);")
add("Conveyor MQTT Status", "status", 150, 1380, [["Conveyor Guard MINI"]],
    scope=[ident("Conveyor Visual MQTT")])
add("Conveyor Watchdog", "inject", 150, 1460, [["Conveyor Guard MINI"]],
    props=[{"p": "_visual_tick", "v": "true", "vt": "bool"}], repeat="1", crontab="",
    once=True, onceDelay=0.5, topic="")
add("Conveyor Simulation MINI", "ui-template", 860, 1300, [],
    group=group, page="", ui="", order=19, width=6, height=12, head="",
    format=(ROOT / "conveyor.vue").read_text(encoding="utf-8"),
    storeOutMessages=False, passthru=False, resendOnRefresh=True, templateScope="local", className="")

# Validate IDs & wiring
ids = {n["id"] for n in nodes}
assert len(ids) == len(nodes), "Duplicate node ID!"
for n in nodes:
    for links in n.get("wires", []):
        assert all(t in ids for t in links), f"Dangling wire in {n['name']}"
    for ref in ("z", "group", "broker"):
        if ref == "broker" and n["type"] == "mqtt-broker":
            continue
        if n.get(ref):
            assert n[ref] in ids, f"Missing ref {ref} in {n.get('name', n['id'])}"

payload_text = json.dumps(nodes, ensure_ascii=False, indent=2) + "\n"
OUT_MINI.write_text(payload_text, encoding="utf-8")
LIVE_FLOW.write_text(payload_text, encoding="utf-8")
print(f"SUCCESS: Generated {len(nodes)} nodes -> {OUT_MINI} and updated {LIVE_FLOW} (settings.js & legacy CSV untouched).")
