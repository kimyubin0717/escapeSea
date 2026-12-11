// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
'use strict';
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert/strict');
const events={},messages=[],sent=[],buttons=[0,1,2,3].map(i=>({tagName:'BUTTON',focus(){ctx.document.activeElement=this;},click(){sent.push(['button',i]);}}));
const pressed=new Set(),timers=[];
const ctx=vm.createContext({console:{log:x=>messages.push(x)},document:{activeElement:buttons[0],addEventListener:(n,fn,capture)=>events[n]=fn,querySelectorAll:()=>buttons},window:{abyssRuntime:{}},esc:x=>String(x).replace(/</g,'&lt;'),action:x=>sent.push(x),$:()=>({getBoundingClientRect:()=>({left:0,top:0,right:1280,bottom:720,width:1280,height:720})})});
ctx.document.querySelector=selector=>({classList:{add:name=>pressed.add(selector),remove:name=>pressed.delete(selector)}});
ctx.setTimeout=(fn,delay)=>{assert.equal(delay,110);timers.push(fn);};
vm.runInContext('let state={drone:{open:true,candidates:[0,2,4],reasons:["산소 5%","피격 기록","배터리"]}},view="game";',ctx);
vm.runInContext(fs.readFileSync(path.join(__dirname,'../Content/UI/scripts/drone.js'),'utf8'),ctx);
let checks=0;
const check=(ok,msg)=>{assert.ok(ok,msg);checks++;};
const key=(k,repeat=false)=>{const e={key:k,repeat,preventDefault(){this.prevented=true},stopImmediatePropagation(){this.stopped=true}};events.keydown(e);return e;};
const html=vm.runInContext('droneChoiceHTML(state.drone)',ctx);
check((html.match(/data-drone-choice=/g)||[]).length===3,'three feature cards');check(html.includes('변경할 수 없습니다')&&html.includes('월드·자원 소모가 멈춥니다'),'selection policy visible');
for(const k of ['w','e','q','f','r','x','ArrowLeft'])check(key(k).stopped,'modal consumes '+k);
check(messages.length===0&&sent.length===0,'no gameplay input leaks');key('2');check(JSON.parse(messages.at(-1).slice('ABYSS_ACTION:'.length)).payload==='2','number key picks actual offered feature ID');
const n=messages.length;key('2',true);check(messages.length===n,'held number key does not repeat choice');key('Tab');check(ctx.document.activeElement===buttons[1],'focus cycles inside modal');key('Enter');check(sent.at(-1)[0]==='button','Enter activates focused card');
key('Escape');check(sent.at(-1)==='drone_close','Escape defers same candidates');
vm.runInContext('state.drone={open:false,aiming:true};',ctx);const aim=key('e');check(aim.stopped,'aim mode consumes interaction');key('Escape');check(sent.at(-1)==='drone_close','aim cancel uses one close action');
events.click({clientX:640,clientY:360,target:{closest:()=>null}});const aimMessage=JSON.parse(messages.at(-1).slice('ABYSS_ACTION:'.length));check(aimMessage.action==='drone_deploy'&&JSON.parse(aimMessage.payload).u===.5,'target click sends normalized viewport point');
vm.runInContext('state={drone:{recovered:true,selected:3,cooldown:18,status:"복귀"}};',ctx);check(vm.runInContext('droneHUDHTML(state.drone)',ctx).includes('18초'),'cooldown is displayed');key('x');check(sent.at(-1)==='x','normal X enters targeting');key('g');check(sent.at(-1)==='g','normal G reopens candidates');
vm.runInContext('view="menu";',ctx);check(!key('e').stopped,'settings/menu retain their existing keys');
check(html.includes('산소 5%')&&html.includes('피격 기록')&&html.includes('배터리'),'each offered card presents its preserved recommendation reason');
check(vm.runInContext('escapeShotHTML({escapePhase:1,escapeCapturing:true})',ctx).includes('크라켄의 촉수가 선체를 감싸고 있습니다'),'capture caption follows runtime beat');
vm.runInContext('view="game";state={escapePhase:4,drone:{}};',ctx);key('f');check(sent.at(-1)==='escape_start','F launches from ready cockpit');check(vm.runInContext('escapeShotHTML(state)',ctx).includes('출항 · [F]'),'ready cockpit shows explicit departure key');
vm.runInContext('state={escapePhase:2,drone:{},escapeProgress:.5,escapeTime:8};',ctx);
for(const [k,side] of [['a','escape_left'],['ArrowRight','escape_right']]){
  key(k);check(sent.at(-1)===side&&pressed.has(`[data-escape="${side}"]`),'steering key sends action and presses physical button');
  const count=timers.length;key(k,true);check(timers.length===count,'held steering key does not repeat feedback');
  timers.shift()();check(pressed.size===0,'steering button releases after 110ms');
}
const steering=vm.runInContext('escapeShotHTML(state)',ctx);
check(steering.includes('aria-label="왼쪽으로 조타 (A)"')&&steering.includes('aria-label="오른쪽으로 조타 (D)"'),'physical steering buttons have accessible names');
console.log(`DRONE_UI ${checks} checks passed; no rendered/visual play review performed.`);
// [AI] 끝

