"""Create a read-only Conveyor Simulation add-on; do not deploy or edit live flows."""
import copy
import hashlib
import json
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SOURCE = Path('C:/Users/lequo/.node-red/flows.json')
raw = SOURCE.read_bytes()
digest = hashlib.sha256(raw).hexdigest()
backup = ROOT / 'backups' / f'flows.before-conveyor-20261120-{digest[:12]}.json'
backup.parent.mkdir(exist_ok=True)
if not backup.exists():
    shutil.copy2(SOURCE, backup)
assert backup.read_bytes() == raw
original = json.loads(raw)
ledger = next(n for n in original if n.get('name') == 'Parcel ledger')
tab = ledger['z']
group = next(n['group'] for n in original if n.get('name') == 'Total Parcels')
broker = next(n['id'] for n in original if n['type'] == 'mqtt-broker' and n['broker'] == 'broker.emqx.io')
ids = {n['id'] for n in original}
nodes = []


def ident(key):
    return hashlib.sha256(('parcel-conveyor-v1-' + key).encode()).hexdigest()[:16]


def add(key, kind, x, y, wires=None, **props):
    assert ident(key) not in ids, 'Conveyor add-on already present: update matching nodes, do not clone.'
    n = dict(id=ident(key), type=kind, z=tab, name=key, x=x, y=y,
             wires=[[ident(target) for target in targets] for targets in (wires or [])])
    n.update(props)
    nodes.append(n)


add('Conveyor visual MQTT', 'mqtt in', 210, 1420, [['Conveyor stream guard']],
    topic='group19/parcel/visual', qos='0', datatype='auto-detect', broker=broker,
    nl=False, rap=True, rh=0, inputs=0)
add('Conveyor stream guard', 'function', 640, 1420, [['Conveyor Simulation']],
    func=(ROOT / 'functions/conveyor-guard.js').read_text(encoding='utf-8'), outputs=1,
    noerr=0, initialize="context.set('conveyorStream', undefined);", finalize='', libs=[])
add('Conveyor MQTT connection', 'status', 230, 1510, [['Conveyor stream guard']],
    scope=[ident('Conveyor visual MQTT')])
add('Conveyor heartbeat watchdog', 'inject', 240, 1600, [['Conveyor stream guard']],
    props=[{'p': '_visual_tick', 'v': 'true', 'vt': 'bool'}], repeat='1', crontab='',
    once=True, onceDelay=0.5, topic='')
add('Conveyor Simulation', 'ui-template', 1000, 1420, [], group=group, page='', ui='',
    order=19, width=6, height=12, head='', format=(ROOT / 'conveyor.vue').read_text(encoding='utf-8'),
    storeOutMessages=False, passthru=False, resendOnRefresh=True, templateScope='local', className='')
add('Conveyor is read-only; counters remain on completed', 'comment', 510, 1330,
    info='MQTT visual events only. No outgoing MQTT, no wires to Parcel ledger, no actuator commands. '
         'Import once into the existing flow; see CONVEYOR.txt. Existing dashboard configuration is reused.')

all_ids = ids | {n['id'] for n in nodes}
assert len(all_ids) == len(original) + len(nodes)
for n in nodes:
    for links in n['wires']:
        assert all(target in all_ids for target in links)
    for field in ['z', 'group', 'broker']:
        if n.get(field):
            assert n[field] in all_ids
assert not any(n['type'] in ['ui-base', 'ui-page', 'ui-group', 'mqtt out'] for n in nodes)
(ROOT / 'conveyor-addon.import.json').write_text(json.dumps(nodes, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
(ROOT / 'flows.conveyor.PREVIEW-ONLY.json').write_text(json.dumps(original + copy.deepcopy(nodes), ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
(ROOT / 'conveyor-source.sha256').write_text(digest + '  C:/Users/lequo/.node-red/flows.json\n')
print('Generated 6 read-only add-on nodes; original flow/config/counter/CSV nodes unchanged.')
