const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const code=fs.readFileSync('Content/UI/scripts/opening.js','utf8');
function setup(reduced=false){
  const nodes=new Map(),timers=new Map(),events={},actions=[];let serial=0;
  const viewport={append(...items){for(const item of items)nodes.set(item.id,item)}};
  const ctx=vm.createContext({console,matchMedia:()=>({matches:reduced}),menuAction:a=>actions.push(a),$:id=>id==='viewport'?viewport:nodes.get(id),addEventListener:(k,f)=>events[k]=f,setTimeout:(f,ms)=>{timers.set(++serial,{f,ms});return serial},clearTimeout:id=>timers.delete(id),document:{body:{classList:{add(){},remove(){}}},createElement:tag=>({tag,currentTime:0,play:()=>Promise.resolve(),remove(){nodes.delete(this.id)}})}});
  ctx.window=ctx;vm.runInContext(code,ctx);return {ctx,nodes,timers,events,actions};
}
const r=setup();r.ctx.menuAction('continue');r.ctx.menuAction('checkpoint');assert.deepEqual(r.actions,['continue','checkpoint']);
r.ctx.menuAction('new');const first=r.nodes.get('openingVideo');assert(first&&r.nodes.has('openingSkip'));assert.equal(r.actions.length,2);
r.ctx.menuAction('new');assert.equal(r.nodes.get('openingVideo'),first);
const blocked={key:'r',preventDefault(){this.prevented=true},stopImmediatePropagation(){this.stopped=true}};r.events.keydown(blocked);assert(blocked.prevented&&blocked.stopped&&r.nodes.has('openingVideo'));
r.events.keydown({key:' ',preventDefault(){},stopImmediatePropagation(){}});assert.equal(r.actions.at(-1),'new');assert.equal(r.nodes.size,0);
first.onended();assert.equal(r.actions.length,3,'stale completion cannot start a second game');
r.ctx.menuAction('new');const second=r.nodes.get('openingVideo');first.onerror();assert.equal(r.nodes.get('openingVideo'),second,'old video error cannot close a newer opening');
second.onended();assert.equal(r.actions.length,4);assert.equal(r.nodes.size,0);
r.ctx.menuAction('new');r.nodes.get('openingVideo').onerror();assert.equal(r.actions.length,5);assert.equal(r.nodes.size,0);
r.ctx.menuAction('new');const timer=[...r.timers.values()].at(-1);assert.equal(timer.ms,2000);timer.f();assert.equal(r.actions.length,6);assert.equal(r.nodes.size,0);
for(const key of ['Enter','Escape']){r.ctx.menuAction('new');r.events.keydown({key,preventDefault(){},stopImmediatePropagation(){}});assert.equal(r.nodes.size,0);}
const motion=setup(true);motion.ctx.menuAction('new');assert.deepEqual(motion.actions,['new']);assert.equal(motion.nodes.size,0);
console.log('OPENING_UI PASS: deferred new, duplicate click, end/skip/error/stall, stale callback isolation, continue/checkpoint and reduced-motion');
