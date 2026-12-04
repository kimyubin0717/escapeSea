'use strict';
const fs=require('node:fs');
const path=require('node:path');
const vm=require('node:vm');
const assert=require('node:assert/strict');
const root=path.resolve(__dirname,'..');
const code=fs.readFileSync(path.join(root,'Content/UI/scripts/runtime.js'),'utf8');
function setup(runtime){
  const messages=[],nodes=new Map(),frames=[];
  const node=id=>{if(!nodes.has(id))nodes.set(id,{checked:true,style:{}});return nodes.get(id);};
  const ctx=vm.createContext({URLSearchParams,location:{search:runtime?'?runtime=1':''},console:{log:s=>messages.push(s)},document:{body:{classList:{add(){}}}},requestAnimationFrame(fn){frames.push(fn);},performance:{now:()=>0},render(){},notifyToast(){}});
  vm.runInContext(`
    let snapshotForTest=null,draggingForTest=false,rendersForTest=0;
    function render(){rendersForTest++;}
    let state={oxygen:100},phase=0,view='menu',menuPanel='',runActive=false,eventToasts=[],bag={selected:'a',items:[],definition:()=>({name:'item'})};
    const $=id=>getNode(id),screen={querySelector:selector=>selector==='.zone'?getNode('zone'):selector==='.dragging'&&draggingForTest?{}:null};
    const base=()=>({oxygen:100});
    let localCalls=0;
    function menuAction(){localCalls++;} function syncBag(){state.oxygen=-10;}
    function saveRun(){state.oxygen=-20;} function readSavedRun(){return null;}
    function showMenu(){} function startNewRun(){} function continueRun(){}
    function action(){} function moveCargo(){} function animate(){state.oxygen=-30;}
  `,Object.assign(ctx,{getNode:node}));
  ctx.window=ctx;vm.runInContext(code,ctx);
  return {ctx,messages,node,frames,run:s=>vm.runInContext(s,ctx)};
}
const preview=setup(false);
assert.equal(preview.ctx.abyssRuntime,undefined,'Preview must not install runtime bridge');
assert.equal(preview.messages.length,0);
const rt=setup(true);
assert.equal(rt.messages[0],'ABYSS_UI_READY');
rt.ctx.abyssRuntime.receive({oxygen:37,health:64,battery:9,elapsed:123,menu:false,hasSave:true,phase:.6,salvageTarget:.4,salvageWindow:.17},[{id:'a',kind:'tank',x:1,y:2}]);
assert.equal(rt.run('state.oxygen'),37);
assert.equal(rt.run('view'),'game');
assert.equal(rt.run('bag.selected'),'a');
assert.equal(rt.node('marker').style.left,'60%');
assert.equal(rt.node('zone').style.left,'40%');
assert.equal(rt.node('zone').style.width,'17%');
rt.run('syncBag();saveRun();animate(10)');
assert.equal(rt.run('state.oxygen'),37,'Preview simulation must not modify authoritative state');
assert.equal(rt.run('readSavedRun().state.elapsed'),123);
rt.run("action(' ');action('q');moveCargo('a',2,3);startNewRun();continueRun();showMenu();menuAction('help');menuAction('quit')");
const sent=rt.messages.slice(1).map(s=>JSON.parse(s.slice('ABYSS_ACTION:'.length)));
assert.deepEqual(sent.map(x=>x.action),['space','q','cargo','new','continue','menu','quit']);
assert.deepEqual(JSON.parse(sent[2].payload),{id:'a',x:2,y:3});
assert.equal(rt.run('localCalls'),1,'Help remains local; game actions go to C++');
rt.ctx.abyssRuntime.receive({oxygen:35,menu:true,hasSave:false,phase:0,salvageTarget:.4,salvageWindow:.17},[]);
assert.equal(rt.run('bag.selected'),null);
assert.equal(rt.run('readSavedRun()'),null);
assert.equal(rt.run('view'),'menu');
const menuRenders=rt.run('rendersForTest');
for(let i=0;i<20;i++)rt.ctx.abyssRuntime.receive({oxygen:35,menu:true,hasSave:false},[]);
assert.equal(rt.run('rendersForTest'),menuRenders,'Repeated menu state must not restart background animations');
rt.ctx.abyssRuntime.receive({oxygen:35,menu:true,hasSave:true},[]);
assert.equal(rt.run('rendersForTest'),menuRenders+1,'Continue availability must still refresh');
rt.run("menuPanel='settings';menuAction('settings')");
const settingsRenders=rt.run('rendersForTest');
rt.ctx.abyssRuntime.receive({oxygen:35,menu:true},[]);
assert.equal(rt.run('rendersForTest'),settingsRenders,'Runtime updates must preserve a slider being dragged');
rt.ctx.sendAudioSettings({music:25,effects:0});
assert.deepEqual(JSON.parse(JSON.parse(rt.messages.at(-1).slice('ABYSS_ACTION:'.length)).payload),{music:25,effects:0});
const rawState={oxygen:88.4624,battery:102.2495,health:64.9,guide:'부두 오리발을 [E]로 챙기세요 · 12m',menu:false,phase:0,salvageTarget:.4,salvageWindow:.17};
rt.ctx.abyssRuntime.receive({...rawState,hurt:1},[]);
assert.equal(rt.node('hitFeedback').style.opacity,'1','A hit activates the persistent red screen edge');
rt.ctx.abyssRuntime.receive({...rawState,hurt:1,menu:true},[]);
assert.equal(rt.node('hitFeedback').style.opacity,'0','Menu hides hit feedback');
rt.ctx.abyssRuntime.receive(rawState,[]);
assert.equal(rt.run('state.oxygen'),89);
assert.equal(rt.run('state.battery'),103);
assert.equal(rt.run('state.health'),65);
assert.equal(rt.run('state.guide'),rawState.guide,'First-dive guidance reaches the active UI');
assert.equal(rawState.oxygen,88.4624,'Display formatting must preserve incoming game data');
const renderCount=rt.run('rendersForTest');
rt.run('draggingForTest=true');
rt.ctx.abyssRuntime.receive({...rawState,inventory:true,oxygen:60},[]);
assert.equal(rt.run('rendersForTest'),renderCount,'Incoming state must keep the native drag source alive');
assert.equal(rt.run('state.oxygen'),60,'State remains authoritative while dragging');
rt.run('draggingForTest=false');
rt.ctx.abyssRuntime.receive({...rawState,inventory:true},[]);
assert.equal(rt.run('rendersForTest'),renderCount+1,'Rendering resumes when the drag ends');
const layout=fs.readFileSync(path.join(root,'Content/UI/scripts/app.js'),'utf8').match(/function fitScreen\(\)\{[\s\S]*?\n\}/)[0];
for(const [width,height] of [[1280,720],[720,1280],[2560,1080],[1280,800]]){
  const target={style:{}};
  vm.runInNewContext(layout+';fitScreen();',{screen:target,$:()=>({clientWidth:width,clientHeight:height})});
  const scale=Number(target.style.transform.slice(6,-1));
  assert.ok(1600*scale<=width && 900*scale<=height,'Inventory canvas fits both viewport dimensions');
  target.className='title-screen';
  vm.runInNewContext(layout+';fitScreen();',{screen:target,$:()=>({clientWidth:width,clientHeight:height})});
  assert.ok(Math.abs(parseFloat(target.style.width)*scale-width)<.001,'Title background fills viewport width');
  assert.ok(Math.abs(parseFloat(target.style.height)*scale-height)<.001,'Title background fills viewport height');
}
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
rt.ctx.abyssRuntime.receive({...rawState,drone:{aiming:true}},[]);
const aimRenders=rt.run('rendersForTest');
rt.ctx.abyssRuntime.receive({...rawState,drone:{aiming:true},notice:'지정 불가 · 평평한 지점을 선택하세요'},[]);
assert.equal(rt.run('rendersForTest'),aimRenders,'Targeting must preserve pointer elements between snapshots');
assert.equal(rt.node('drone-aim-notice').textContent,'지정 불가 · 평평한 지점을 선택하세요','Rejected target explains the failure without recreating the aim UI');
rt.ctx.abyssRuntime.receive({...rawState,drone:{aiming:false}},[]);
assert.equal(rt.run('rendersForTest'),aimRenders+1,'Closing targeting restores the normal HUD');
// [AI] 끝
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
const startup=setup(true);
startup.ctx.abyssRuntime.receive(null,[]);
assert.equal(startup.frames.length,0,'Invalid snapshots cannot finish loading');
startup.ctx.abyssRuntime.receive({menu:true,hasSave:false,hasCheckpoint:false},[]);
assert.deepEqual(startup.messages,['ABYSS_UI_READY'],'Loading stays active until the first UI frame');
assert.equal(startup.frames.length,1);
startup.frames.shift()();
assert.equal(startup.messages.at(-1),'ABYSS_UI_PRESENTED','First UI frame acknowledges that loading may finish');
startup.ctx.abyssRuntime.receive({menu:true,hasSave:false,hasCheckpoint:false},[]);
assert.equal(startup.frames.length,0,'Presented acknowledgement is sent only once');
const checkpointRenders=startup.run('rendersForTest');
startup.ctx.abyssRuntime.receive({menu:true,hasSave:false,hasCheckpoint:true},[]);
assert.equal(startup.run('rendersForTest'),checkpointRenders+1,'Checkpoint availability refreshes the menu');
startup.run("menuAction('checkpoint')");
assert.equal(JSON.parse(startup.messages.at(-1).slice('ABYSS_ACTION:'.length)).action,'checkpoint','Checkpoint load goes to C++');
// [AI] 끝
console.log('PASS: UI runtime, drone feedback, first-frame loading acknowledgement and checkpoint routing');
// [AI: ChatGPT] 시작 - HUD 재생성 절감 회귀 검사
const economical=setup(true),hud={menu:false,oxygen:90,battery:100,health:100,elapsed:5.1,drone:{cooldown:9.1,hurtAge:2.1,chaseAge:3.1}};
economical.ctx.abyssRuntime.receive(hud,[]);const initialHud= economical.run('rendersForTest');
for(let i=0;i<8;i++)economical.ctx.abyssRuntime.receive({...hud,elapsed:5.1+i*.1,drone:{cooldown:9.1,hurtAge:2.1+i,chaseAge:3.1+i}},[]);
assert.equal(economical.run('rendersForTest'),initialHud,'Invisible time fractions and recommendation history do not recreate the HUD');
economical.ctx.abyssRuntime.receive({...hud,oxygen:89},[]);
assert.equal(economical.run('rendersForTest'),initialHud+1,'A visible resource change still updates the HUD');
economical.ctx.abyssRuntime.receive({...hud,menu:true},[]);const paused= economical.run('rendersForTest');
economical.ctx.abyssRuntime.receive(hud,[]);
assert.equal(economical.run('rendersForTest'),paused+1,'Resume always replaces the menu with the HUD');
economical.ctx.abyssRuntime.receive({...hud,hurt:1,escapePhase:2},[]);
assert.equal(economical.node('hitFeedback').style.opacity,'0','Cinematic cabin warning does not retain a diver damage overlay');
console.log('PASS: unchanged HUD reuse, live resource changes, resume and cinematic hit-overlay isolation');
// [AI] 끝

// [AI: ChatGPT] 시작 - QTE 랜덤화·표시·판정 일치 회귀 검사
const qte=setup(true),qteState={menu:false,salvage:true,salvageTarget:.22,salvageWindow:.17,salvageSpeed:.8,phase:.1};
qte.ctx.abyssRuntime.receive(qteState,[]);const qteRenders=qte.run('rendersForTest');
for(let i=1;i<=12;i++)qte.ctx.abyssRuntime.receive({...qteState,phase:.1+i/30},[]);
assert.equal(qte.run('rendersForTest'),qteRenders,'30Hz QTE phase updates preserve the existing card');
assert.equal(qte.node('marker').style.left,'50%','Marker follows the authoritative game phase');
qte.ctx.abyssRuntime.receive({...qteState,salvageTarget:.68,salvageSpeed:1.5,phase:0},[]);
assert.equal(qte.node('zone').style.left,'68%');
assert.equal(qte.run('rendersForTest'),qteRenders+1,'A new target and speed refresh the visible attempt');
const app=fs.readFileSync(path.join(root,'Content/UI/scripts/app.js'),'utf8');
const previewQTE=vm.createContext({Math,performance:{now:()=>0},render(){},notifyToast(){}});
vm.runInContext('let state={parts:[0,0,0]},phase=0,salvageStart=0,bagMessage="";const bag={add:()=>true};'+
  app.slice(app.indexOf('let previewSalvageSpeed='),app.indexOf('let state = base()'))+
  app.match(/function salvageResult\(\)\{[\s\S]*?\n\}/)[0],previewQTE);
let previousSpeed=1,previousTarget=.45;
for(let i=0;i<1024;i++){
  vm.runInContext('beginPreviewSalvage()',previewQTE);
  const s=vm.runInContext('({...state})',previewQTE);
  assert(s.salvageSpeed>=.75&&s.salvageSpeed<=1.55);
  assert(s.salvageTarget>=.2&&s.salvageTarget<=.72&&s.salvageTarget+s.salvageWindow<1);
  assert(Math.abs(s.salvageSpeed-previousSpeed)>=.3-1e-9);
  assert(Math.abs(s.salvageTarget-previousTarget)>=.18-1e-9);
  previousSpeed=s.salvageSpeed;previousTarget=s.salvageTarget;
}
vm.runInContext('phase=state.salvageTarget+state.salvageWindow/2;salvageResult()',previewQTE);
assert.equal(vm.runInContext('state.parts[0]',previewQTE),1,'Visible random zone awards the item');
vm.runInContext('beginPreviewSalvage();phase=0;salvageResult()',previewQTE);
assert.equal(vm.runInContext('state.parts[0]',previewQTE),1,'Missing the zone cannot award a second item');
assert(vm.runInContext('state.chasing',previewQTE),'Failed preview keeps the noise consequence');
console.log('PASS: QTE target/speed separation across 1024 attempts, matching success/failure and 30Hz DOM reuse');
// [AI] 끝

