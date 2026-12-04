// Real Edge + actual running Dashboard ui-template renderer. NO deploy, no MQTT
// publish, no backend flow edits. The source override exists in this private
// browser page only and disappears on refresh/close.
const fs=require('fs'),path=require('path'),assert=require('assert/strict');
const {chromium}=require(process.env.PLAYWRIGHT_MODULE||'playwright-core');
const ROOT=__dirname;
const widget=JSON.parse(fs.readFileSync(path.join(ROOT,'conveyor-widget.REPLACE.import.json')))[0];
async function access(page,action,data){
 return page.evaluate(({id,action,data})=>{
  const app=document.getElementById('app').__vue_app__,queue=[app._container._vnode],seen=new Set();
  while(queue.length){
   const v=queue.pop();if(!v||typeof v!=='object'||seen.has(v))continue;seen.add(v);
   if(v.component){
    const c=v.component;
    if(c.props.id===id){
     if(action==='patch'&&c.type.name==='DBUITemplate'){
      c.props.props.format=data;c.proxy.$forceUpdate();return true;
     }
     if(c.proxy&&typeof c.proxy.consume==='function'&&c.proxy.model){
      if(action==='event')c.proxy.consume({...data,received_at:Date.now()});
      return {model:JSON.parse(JSON.stringify(c.proxy.model)),position:{...c.proxy.position}};
     }
    }
    queue.push(c.subTree);
   }
   if(Array.isArray(v.children))queue.push(...v.children);
  }
  return null;
 },{id:widget.id,action,data});
}
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.EDGE_PATH||'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',headless:true});
 try{
  const page=await browser.newPage({viewport:{width:1400,height:1000}}),errors=[];
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,300));});
  page.on('pageerror',e=>errors.push(e.message));
  await page.goto(process.env.DASHBOARD_URL||'http://127.0.0.1:1880/dashboard/page1');
  await page.waitForTimeout(2200);
  const beforeText=await page.locator('body').innerText();
  const counts=t=>['EMPTY Count','MEDIUM Count','HEAVY Count','OVERLOAD Count','Total Parcels'].map(label=>{
   const match=t.match(new RegExp(label+'\\s+(\\d+)'));return match?match[1]:null;
  });
  console.log('Live renderer baseline:',JSON.stringify({widgetCount:await page.locator('.parcel-conveyor').count(),errors:[...errors]}));
  assert.ok(await access(page,'patch',widget.format));
  errors.length=0;await page.waitForTimeout(800);
  await page.locator('.parcel-conveyor').waitFor({state:'visible'});
  assert.equal(await page.locator('.parcel-conveyor').count(),1);
  assert.equal(await page.getByText('WAITING FOR PARCEL',{exact:true}).count(),1);
  assert.equal(await page.locator('.cv-servo-label').count(),3);
  assert.equal(await page.locator('.cv-ir-label').count(),4);
  assert.equal(await page.locator('.cv-bin-name').count(),4);
  assert.equal(await page.locator('.cv-box').count(),0);
  const dimensions=await page.locator('.cv-scroll').evaluate(el=>({width:el.clientWidth,scroll:el.scrollWidth,height:el.clientHeight}));
  assert.ok(dimensions.scroll<=dimensions.width+1,'All four bins must fit without clipping');
  assert.ok(dimensions.height>150);
  await page.locator('.parcel-conveyor').screenshot({path:path.join(ROOT,'conveyor-fixed-idle.png')});
  let seq=0;
  const event=(bin,stage,state,completed=false)=>({kind:'visual',boot_id:'browser-ui-test',parcel_id:'browser-ui-test-'+bin,seq:++seq,
   uptime_ms:seq*100,event:stage,stage,state,class:['UNKNOWN','EMPTY','MEDIUM','HEAVY','OVERLOAD'][bin],bin,
   weight:[null,.20,.64,2.01,4.07][bin],threshold:1,completed,simulated:bin===4,gate_active:stage==='SERVO_PUSH',
   station:Math.min(bin,3),ready:false,ir:[false,false,false,false],reason:''});
  for(let bin=1;bin<=4;++bin){
   await access(page,'event',event(bin,'IR_IN','WEIGHING'));
   const moving=event(bin,'CLASSIFIED','MOVING');await access(page,'event',moving);await access(page,'event',moving);
   await page.waitForTimeout(1200);assert.equal(await page.locator('.cv-box').count(),1);
   let value=await access(page,'read');assert.ok(bin===4?value.position.x<900:value.position.y<250);
   if(bin<4){await access(page,'event',event(bin,'SERVO_PUSH','MOVING'));await page.waitForTimeout(1150);
    value=await access(page,'read');assert.ok(value.position.y<250);}
   await access(page,'event',event(bin,'SORTED','SORTED',true));await page.waitForTimeout(800);
   value=await access(page,'read');assert.ok(bin===4?value.position.x>900:value.position.y>=250);
   assert.equal(await page.locator('.cv-box').count(),1);
  }
  await access(page,'event',event(3,'CLASSIFIED','MOVING'));await page.waitForTimeout(250);
  await access(page,'event',{kind:'link',reason:'Browser-only disconnect test'});
  const frozen=await access(page,'read');await page.waitForTimeout(350);
  let value=await access(page,'read');assert.equal(value.position.x,frozen.position.x);assert.equal(value.position.y,frozen.position.y);
  await access(page,'event',{...event(3,'ERROR','ERROR'),reason:'TARGET IR TIMEOUT'});
  await page.waitForTimeout(250);value=await access(page,'read');assert.equal(value.model.phase,'ERROR');
  assert.equal(value.position.x,frozen.position.x);assert.equal(value.position.y,frozen.position.y);
  assert.deepEqual(counts(await page.locator('body').innerText()),counts(beforeText));
  assert.deepEqual(errors,[]);
  console.log('PASS real Dashboard renderer: IDLE without MQTT, 3 servos/4 IR/4 bins visible, no clipping, four routes, duplicate packet one box, confirmed entry only, ERROR/link freeze, counters unchanged, no console errors.');
 }finally{await browser.close();}
})().catch(e=>{console.error(e.message);process.exitCode=1;});
