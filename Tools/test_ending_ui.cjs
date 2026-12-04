'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
let nodes=new Map(),classes=new Set(),timers=new Map(),next=1,events={},plays=0;
const viewport={prepend(v){nodes.set(v.id,v)},append(v){nodes.set(v.id,v)}};
const ctx=vm.createContext({console,Number,matchMedia:()=>({matches:false}),addEventListener:(k,f)=>events[k]=f,setTimeout:(f,ms)=>{timers.set(next,{f,ms});return next++},clearTimeout:id=>timers.delete(id),document:{body:{classList:{add:k=>classes.add(k),remove:k=>classes.delete(k),contains:k=>classes.has(k)}},createElement:tag=>({tag,dataset:{},currentTime:0,duration:5,videoWidth:1280,videoHeight:720,play(){plays++;return Promise.resolve()},pause(){this.paused=true},remove(){nodes.delete(this.id)}})},$:id=>id==='viewport'?viewport:nodes.get(id),render(){},state:{ended:true,won:true},view:'game'});
vm.runInContext(fs.readFileSync('Content/UI/scripts/ending.js','utf8'),ctx);
function update(){vm.runInContext('render()',ctx)}
update();assert.equal(nodes.get('endingVideo').src,'videos/ending-win.webm');assert(classes.has('ending-playing'));
update();assert.equal(plays,1,'Repeated state updates preserve the video element');
nodes.get('endingSkip').onclick();assert(!classes.has('ending-playing'));assert(!nodes.has('endingSkip'));assert(nodes.get('endingVideo').paused);
ctx.state={ended:false};update();assert(!nodes.has('endingVideo'));
for(const [reason,kind] of [['OXYGEN depleted','drown'],['attack','hit']]){
 ctx.state={ended:true,won:false,reason};update();assert(nodes.get('endingVideo').src.includes(kind));nodes.get('endingVideo').onended();assert(!classes.has('ending-playing'));ctx.state={ended:false};update();
}
ctx.state={ended:true,won:true};update();nodes.get('endingVideo').onerror();assert(!nodes.has('endingVideo'));assert(!classes.has('ending-playing'));
ctx.state={ended:false};update();ctx.state={ended:true,won:true};update();[...timers.values()].find(t=>t.ms===2000).f();assert(!classes.has('ending-playing'),'A stalled video falls back to results');
console.log('ENDING_UI: win/drown/hit, stable playback, skip, cleanup, codec error and stalled-start fallback passed');
