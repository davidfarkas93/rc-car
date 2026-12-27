// Exercise the embedded browser script without a board/network or dependencies.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const source = fs.readFileSync(path.join(__dirname, '../rc_car_shield/DebugPage.h'), 'utf8');
const script = source.split('<script>')[1].split('</script>')[0];
const elements = new Map();
function element(id) {
  if (!elements.has(id)) elements.set(id, {textContent:'', value:0, files:[], width:1000, height:220, getContext:()=>({clearRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){},fillText(){}}), replaceChildren(...nodes) {this.children=nodes}});
  return elements.get(id);
}
let timer, fail = false, requests = [];
const state = {token:'session', version:'test', motorReady:1, motorsAllowed:1,
  connected:1, gamepad:1, armed:0, enabled:0, maintenance:0, hasReport:0,
  x:0, rt:0, lt:0, a:0, b:0, rb:0, reports:0, otherReports:0,
  gap:0, maxGap:0, maxLoop:2, uptime:1000, ip:'192.0.2.1', rssi:-50,
  heap:100000, resetReason:1, maxDrive:100, maxSteer:100,
  requestedDrive:100, appliedDrive:0, requestedSteer:-25, appliedSteer:-25,
  settings:{forward:100,reverse:100,steerMin:25,steerMax:100,triggerDeadzone:60,steerDeadzone:80,curve:0,mode:2,brake:50},
  defaults:{forward:100,reverse:100,steerMin:25,steerMax:100,triggerDeadzone:60,steerDeadzone:80,curve:0,mode:2,brake:50},
  battery:{valid:true,voltage:7.76,adcVoltage:1.94,percentage:88,timestampMs:800},
  requestedBrake:50,appliedBrake:50,lastStop:'BOOT',otaPending:0,canRollback:1};
const buttons = ['stop','disable','enable'].map(command=>({dataset:{command}}));
const context = {document:{getElementById:element, createElement:()=>({}), querySelectorAll:()=>buttons},
  Date, Math, Error, AbortSignal, URLSearchParams, confirm:()=>true,
  setTimeout:fn=>{timer=fn},
  fetch:async(url, options={})=>{requests.push([url,options]);if(fail)throw Error('offline');
    if(url==='/api/settings')state.settings=Object.fromEntries([...new URLSearchParams(options.body)].map(([k,v])=>[k,Number(v)]));
    return {ok:true,json:async()=>({...state}),text:async()=> 'accepted'}},
};
(async()=>{
  vm.runInNewContext(script,context);
  await new Promise(resolve=>setImmediate(resolve));
  assert.match(element('live').textContent,/Élő/);
  assert.equal(element('driveText').textContent,'100 / 0 %');
  assert.equal(element('drive').value,0);
  assert.equal(element('steer').value,25);
  assert.equal(element('brake').value,50);
  assert.equal(element('brakeText').textContent,'50 / 50 %');
  assert.equal(element('battery').children[1].textContent,'7.76 V');
  assert.equal(element('battery').children[3].textContent,'1.94 V');
  assert.equal(element('timing').children[3].textContent,'még nincs adat');
  await buttons[0].onclick();
  const [url,options] = requests.at(-1);
  assert.equal(url,'/api/stop');
  assert.equal(options.method,'POST');
  assert.equal(options.headers['X-RC-Token'],'session');
  state.armed=1; await timer();
  assert.match(element('events').textContent,/armed: igen/);
  assert.equal(element('setting-forward').value,100);
  element('setting-forward').value='12'; element('setting-forward').oninput();
  state.settings.forward=88; await timer();
  assert.equal(element('setting-forward').value,'12'); // Dirty form survives live updates.
  await element('saveSettings').onclick();
  assert.equal(state.settings.forward,12);
  assert.equal(requests.at(-1)[0],'/api/settings');
  assert.equal(new URLSearchParams(requests.at(-1)[1].body).get('forward'),'12');
  let count=requests.length;
  element('setting-forward').value='101'; await element('saveSettings').onclick();
  assert.equal(requests.length,count); // Invalid values rejected before POST.
  element('defaults').onclick();
  assert.equal(element('setting-forward').value,100);
  assert.equal(requests.length,count); // Defaults require explicit save.
  await element('rollback').onclick(); assert.equal(requests.at(-1)[0],'/api/rollback');
  state.otaPending=1; await timer();
  assert.equal(element('upload').disabled,true);
  assert.equal(element('rollback').disabled,true);
  assert.match(element('recoveryMessage').textContent,/30/);
  state.battery.valid=false; await timer();
  assert.match(element('battery').children[1].textContent,/érvényes mérés/);
  fail=true; await timer();
  assert.equal(element('live').textContent,'Nincs friss adat');
  console.log('Embedded debug page: telemetry, charts, dirty-form protection, settings validation/save, rollback and stale-data checks passed');
})().catch(error=>{console.error(error);process.exitCode=1});
