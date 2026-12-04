"""Generate an add-on import; never overwrite the running Node-RED flows.json."""
import copy
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SOURCE = Path('C:/Users/lequo/.node-red/flows.json')
raw = SOURCE.read_bytes()
expected = (ROOT / 'source.sha256').read_text().split()[0]
assert hashlib.sha256(raw).hexdigest() == expected, 'Source flow changed: review and back it up again first.'
original = json.loads(raw)
tab = next(n['id'] for n in original if n['type'] == 'tab')
group = next(n['id'] for n in original if n['type'] == 'ui-group')
broker = next(n['id'] for n in original if n['type'] == 'mqtt-broker')
nodes = []


def ident(key):
    return hashlib.sha256(('group19-parcel-v2-' + key).encode()).hexdigest()[:16]


def add(key, kind, x, y, wires=None, **props):
    n = dict(id=ident(key), type=kind, z=tab, name=key, x=x, y=y,
             wires=[[ident(k) for k in output] for output in (wires or [])])
    n.update(props)
    nodes.append(n)
    return n


def function(key, x, y, code, wires):
    return add(key, 'function', x, y, wires, func=code, outputs=len(wires), noerr=0,
               initialize='', finalize='', libs=[])


add('Parcel Dashboard v2 - ID ledger', 'comment', 250, 520,
    info='Import this add-on once. Existing broker/base/page/group are referenced, not duplicated. '
         'No counts from legacy SORTED. Publish a unique completed event; see DEPLOYMENT.txt.')
add('Parcel event subscription', 'mqtt in', 160, 620, [['Parcel ledger']],
    topic='group19/parcel/#', qos='1', datatype='auto-detect', broker=broker,
    nl=False, rap=True, rh=0, inputs=0)
manager = function('Parcel ledger', 650, 620, (ROOT / 'functions/parcel-ledger.js').read_text(),
                   [['Append durable journal'], ['Render counters'], ['Write parcel CSV'], ['Weight history']])
manager['initialize'] = "context.set('parcelLedger', undefined);"
function('Render counters', 990, 740, (ROOT / 'functions/render-counters.js').read_text(),
         [[name] for name in ['EMPTY Count', 'MEDIUM Count', 'HEAVY Count', 'OVERLOAD Count',
                             'Total Parcels', 'Current Bin', 'Counter integrity']])
for index, name in enumerate(['EMPTY Count', 'MEDIUM Count', 'HEAVY Count', 'OVERLOAD Count',
                            'Total Parcels', 'Current Bin', 'Counter integrity']):
    add(name, 'ui-text', 1290, 580 + index * 55, group=group, order=10 + index,
        width=6 if name in ['Total Parcels', 'Counter integrity'] else 3,
        height=2 if name == 'Counter integrity' else 1,
        label=name, format='{{msg.payload}}', layout='row-spread', style=False,
        font='', fontSize=16, color='#717171', wrapText=name == 'Counter integrity',
        className='', value='payload', valueType='msg')
add('Weight history', 'ui-chart', 990, 1030, [[]], group=group, order=17, width=6, height=4,
    label='Weight History Chart', chartType='line', category='topic', categoryType='msg',
    xAxisLabel='Time', xAxisProperty='timestamp', xAxisPropertyType='property', xAxisType='time',
    xAxisFormat='', xAxisFormatType='auto', xmin='', xmax='', yAxisLabel='Weight (kg)',
    yAxisProperty='weight', yAxisPropertyType='property', ymin='0', ymax='5', bins=10,
    action='append', stackSeries=False, pointShape='circle', pointRadius=3, showLegend=False,
    removeOlder=24, removeOlderUnit='3600', removeOlderPoints='1000', colors=['#0d74ce'],
    textColor=['#666666'], textColorDefault=True, gridColor=['#e5e5e5'], gridColorDefault=True,
    className='')
add('Reset Counters - confirmation', 'ui-template', 250, 800, [['Parcel ledger']],
    group=group, page='', ui='', order=18, width=6, height=1, head='',
    format=(ROOT / 'reset-counters.vue').read_text(), templateScope='local',
    storeOutMessages=False, passthru=False, resendOnRefresh=False, className='')

data = Path('C:/Users/lequo/.node-red/parcel-data')
journal = (data / 'parcel-events.jsonl').as_posix()
csv = (data / 'parcel-history.csv').as_posix()
add('Restore on start', 'inject', 160, 1020, [['Read durable journal']],
    props=[{'p': '_kind', 'v': 'load', 'vt': 'str'}, {'p': 'payload', 'v': '', 'vt': 'str'}],
    repeat='', crontab='', once=True, onceDelay=0.2, topic='')
add('Read durable journal', 'file in', 390, 1020, [['Parcel ledger']],
    filename=journal, filenameType='str', format='utf8', chunk=False,
    sendError=True, encoding='utf8', allProps=False)
add('Missing journal or read error', 'catch', 150, 1120, [['Handle journal read error']],
    scope=[ident('Read durable journal')], uncaught=False)
function('Handle journal read error', 410, 1120,
    "const text = String(msg.error && msg.error.message || '');\n"
    "if ((msg.error && msg.error.code === 'ENOENT') || /ENOENT/.test(text)) {\n"
    "  msg._kind = 'load'; msg.payload = ''; delete msg.error;\n"
    "} else { msg._kind = 'storage_error'; }\nreturn msg;",
    [['Parcel ledger']])
add('Append durable journal', 'file', 1000, 540, [['Journal written']],
    filename=journal, filenameType='str', appendNewline=True, createDir=True,
    overwriteFile='false', encoding='utf8')
add('Write parcel CSV', 'file', 1000, 940, [['CSV written']],
    filename=csv, filenameType='str', appendNewline=False, createDir=True,
    overwriteFile='true', encoding='utf8')
for label, tag, y in [('Journal written', 'journal_done', 480), ('CSV written', 'csv_done', 1150)]:
    add(label, 'change', 740, y, [['Parcel ledger']],
        rules=[{'t': 'set', 'p': '_kind', 'pt': 'msg', 'to': tag, 'tot': 'str'}],
        action='', property='', **{'from': '', 'to': '', 'reg': False})
add('Storage write errors', 'catch', 990, 1200, [['Fail closed on storage error']],
    scope=[ident('Append durable journal'), ident('Write parcel CSV')], uncaught=False)
function('Fail closed on storage error', 1250, 1200,
         "msg._kind = 'storage_error'; return msg;", [['Parcel ledger']])

old_ids = {n['id'] for n in original}
new_ids = {n['id'] for n in nodes}
assert len(new_ids) == len(nodes) and not old_ids.intersection(new_ids)
all_ids = old_ids | new_ids
for n in nodes:
    for output in n.get('wires', []):
        assert all(target in all_ids for target in output), n['name']
    for key in ['z', 'group', 'broker']:
        if n.get(key):
            assert n[key] in all_ids, (n['name'], key)
assert not any(n['type'] in ['ui-base', 'ui-page', 'ui-group'] for n in nodes)
for path, obj in [('dashboard-addon.import.json', nodes),
                  ('flows.upgraded.PREVIEW-ONLY.json', original + copy.deepcopy(nodes))]:
    (ROOT / path).write_text(json.dumps(obj, indent=2, ensure_ascii=False) + '\n', encoding='utf-8')
print('Generated', len(nodes), 'add-on nodes; zero duplicated dashboard config nodes.')
