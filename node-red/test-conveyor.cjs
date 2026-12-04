// Offline Function + Vue reducer/animation tests; does not run live Node-RED/MQTT.
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert/strict'),crypto=require('crypto');
const ROOT=__dirname;
const {parseDashboardTemplate}=require('./dashboard-template-loader.cjs');
const guardCode=fs.readFileSync(path.join(ROOT,'functions/conveyor-guard.js'),'utf8');
const vue=fs.readFileSync(path.join(ROOT,'conveyor.vue'),'utf8');
const script=vue.match(/<script>([\s\S]*?)<\/script>/)[1];
let clock=Date.now();
class TestDate extends Date{static now(){return clock;}}
const guardFn=vm.runInNewContext('(function(msg,context,node,Buffer){'+guardCode+'})',{Date:TestDate,Buffer});
const component=parseDashboardTemplate(script);
assert.equal(typeof component.data,'function');
assert.equal(typeof component.unmounted,'function');
assert.equal(component.js,undefined);
const model={makeConveyorModel:()=>component.data().model,
 reduceConveyor:(previous,e)=>component.methods.reduceConveyor.call(component.data(),previous,e)};
function receiver(){
 const data=new Map();return {input(msg){return guardFn(msg,{get:k=>data.get(k),set:(k,v)=>data.set(k,v)},
  {warn(){},error(e){throw Error(e)}},Buffer);}};
}
const events=process.argv[2]?JSON.parse(fs.readFileSync(process.argv[2],'utf8')):[];
if(events.length){
 const receiver1=receiver();let m=model.makeConveyorModel(),stageCount=0;
 receiver1.input({status:{fill:'green'}});
 for(const e of events){
  const out=receiver1.input({topic:'group19/parcel/visual',payload:e,retain:false});
  if(out){
   m=model.reduceConveyor(m,out.payload);stageCount++;
   if(m.visible&&m.phase==='SORTED'){assert.equal(e.completed,true);assert.ok(m.bin===4?m.x>900:m.y>=250);}
   if(m.visible&&m.phase==='MOVING'){assert.equal(m.confirmed,false);assert.ok(m.bin===4?m.x<900:m.y<250);}
  }
  assert.equal(receiver1.input({topic:'group19/parcel/visual',payload:e,retain:false}),null);
 }
 assert.ok(stageCount>15);
}
function frame(seq,event='SNAPSHOT',overrides={}){
 return {parcel_id:'boot-a-1',boot_id:'boot-a',seq,uptime_ms:seq*100,event,
  stage:'CLASSIFIED',state:'MOVING',class:'MEDIUM',bin:2,weight:.64,threshold:1,
  station:0,gate_active:false,completed:false,simulated:false,ready:false,
  ir:[false,false,false,false],reason:'',...overrides};
}
const r=receiver();let out=r.input({topic:'group19/parcel/visual',payload:frame(1)});
let m=model.reduceConveyor(model.makeConveyorModel(),out.payload);
assert.equal(m.phase,'MOVING');assert.ok(m.x<530&&m.y<250);
const before={...m};out=r.input({status:{fill:'red'}});m=model.reduceConveyor(m,out.payload);
assert.equal(m.synced,false);assert.equal(m.x,before.x);assert.equal(m.y,before.y);
out=r.input({topic:'group19/parcel/visual',payload:frame(3,'SERVO_RETURN',{stage:'SERVO_RETURN'})});
assert.equal(out.payload.synced,false); // After gap/disconnect, require a snapshot.
out=r.input({topic:'group19/parcel/visual',payload:frame(4,'SNAPSHOT',{stage:'SERVO_RETURN'})});
m=model.reduceConveyor(m,out.payload);assert.equal(m.synced,true);assert.ok(m.y<250);
out=r.input({topic:'group19/parcel/visual',payload:frame(5,'SORTED',{stage:'SORTED',state:'SORTED',completed:false})});
assert.equal(out.payload.kind,'link'); // Reject a fabricated/premature completion.
out=r.input({topic:'group19/parcel/visual',payload:frame(6,'SNAPSHOT',{stage:'SORTED',state:'SORTED',completed:true})});
m=model.reduceConveyor(m,out.payload);assert.equal(m.confirmed,true);assert.ok(m.y>=250);
clock+=7001;out=r.input({_visual_tick:true});assert.equal(out.payload.synced,false);
assert.equal(r.input({topic:'group19/parcel/visual',payload:frame(7),retain:true}),null);
out=r.input({topic:'group19/parcel/visual',payload:frame(1,'SNAPSHOT',{
 boot_id:'boot-b',parcel_id:'',stage:'IDLE',state:'IDLE',class:'UNKNOWN',bin:0,weight:null})});
assert.ok(out);assert.equal(r.input({topic:'group19/parcel/visual',payload:frame(999)}),null); // Retired boot.
// The renderer itself freezes its in-flight interpolation during ERROR/link loss.
const options=parseDashboardTemplate(script,{
 Date:TestDate,requestAnimationFrame(){return 1},cancelAnimationFrame(){},setInterval(){return 1},clearInterval(){}
});
const instance=options.data();for(const [name,fn]of Object.entries(options.methods))instance[name]=fn.bind(instance);
instance.consume({...frame(1,'IR_IN',{state:'WEIGHING',stage:'IR_IN',class:'UNKNOWN',bin:0,weight:null}),kind:'visual',synced:true,received_at:clock});
instance.consume({...frame(2,'CLASSIFIED'),kind:'visual',synced:true,received_at:clock});
instance.frame(100);instance.frame(400);const frozen={...instance.position};
assert.ok(frozen.x>80&&frozen.x<468);
instance.consume({kind:'link',reason:'MQTT disconnected'});instance.frame(1000);instance.frame(5000);
assert.equal(instance.position.x,frozen.x);assert.equal(instance.position.y,frozen.y);
instance.consume({...frame(3,'ERROR',{state:'ERROR',stage:'ERROR',reason:'TARGET IR TIMEOUT'}),kind:'visual',received_at:clock});
instance.frame(6000);assert.equal(instance.position.x,frozen.x);assert.equal(instance.position.y,frozen.y);
assert.equal(instance.model.phase,'ERROR');
assert.ok(!/this\.send\s*\(|\$socket\.emit\s*\(/.test(vue));
// Existing flow is a byte-preserving prefix of the preview. No counter/CSV rewiring.
const addon=JSON.parse(fs.readFileSync(path.join(ROOT,'conveyor-addon.import.json')));
const preview=JSON.parse(fs.readFileSync(path.join(ROOT,'flows.conveyor.PREVIEW-ONLY.json')));
const digest=fs.readFileSync(path.join(ROOT,'conveyor-source.sha256'),'utf8').split(/\s/)[0];
const backup=JSON.parse(fs.readFileSync(path.join(ROOT,'backups',`flows.before-conveyor-20261120-${digest.slice(0,12)}.json`)));
assert.deepEqual(preview.slice(0,backup.length),backup);
const ids=new Set(preview.map(n=>n.id));assert.equal(ids.size,preview.length);
for(const type of ['ui-base','ui-page','ui-group','mqtt-broker','mqtt out'])assert.equal(addon.filter(n=>n.type===type).length,0);
for(const n of addon){
 for(const key of ['z','group','broker'])if(n[key])assert.ok(ids.has(n[key]));
 for(const output of n.wires)for(const target of output)assert.ok(ids.has(target));
}
assert.equal(addon.find(n=>n.type==='ui-template').wires.length,0);
assert.equal(addon.find(n=>n.type==='function').func,guardCode);
assert.equal(addon.find(n=>n.type==='ui-template').format,vue);
const fixHashFile=path.join(ROOT,'conveyor-ui-fix-source.sha256');
const liveBaseline=fs.existsSync(fixHashFile)?fs.readFileSync(fixHashFile,'utf8').split(/\s/)[0]:digest;
assert.equal(crypto.createHash('sha256').update(fs.readFileSync('C:/Users/lequo/.node-red/flows.json')).digest('hex'),liveBaseline);
console.log('PASS: actual visual events, duplicate/order/reconnect/heartbeat guards, no premature bin arrival, renderer freeze, read-only add-on and all existing Node-RED nodes preserved.');
