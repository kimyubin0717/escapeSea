'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const handlers=[],loaded=[];
const point={id:'0123456789abcdef0123456789abcdef',available:true,savedAt:'2026-11-29T12:00:00Z',elapsed:100,kind:'auto',repaired:1};
const state={ended:true,won:false,saves:{history:[point],auto:{...point},checkpoint:{available:true,savedAt:'2026-11-29T11:00:00Z',elapsed:20,kind:'checkpoint'}}};
const ctx=vm.createContext({state,menuPanel:'saves',menuPanelHTML(){return '';},menuHTML(){return '';},
  document:{addEventListener:(name,fn)=>handlers.push({name,fn}),getElementById(){return null;}},
  window:{addEventListener(){},loadSavedPoint:id=>loaded.push(id)},localStorage:{getItem(){return null;}},esc:String,time:String});
vm.runInContext(fs.readFileSync('Content/UI/scripts/experience.js','utf8'),ctx);
assert.equal(vm.runInContext('savedPointRows(state.saves).length',ctx),2);
const html=vm.runInContext('menuPanelHTML()',ctx);
assert.ok(html.includes(`data-savepoint="${point.id}"`));assert.ok(html.includes('data-savepoint="checkpoint"'));
for(const id of [point.id,'../Run'])for(const h of handlers.filter(h=>h.name==='click'))h.fn({target:{closest:s=>s==='[data-savepoint]'?{dataset:{savepoint:id}}:null}});
assert.deepEqual(loaded,[point.id]);
const app=fs.readFileSync('Content/UI/scripts/app.js','utf8'),runtime=fs.readFileSync('Content/UI/scripts/runtime.js','utf8');
assert.ok(app.includes('if(s.ended&&menuPanel===\'saves\')html+=menuPanelHTML()'));
assert.ok(runtime.includes("window.loadSavedPoint=id=>send('loadpoint',id)"));
state.saves={};
assert.equal(vm.runInContext('savedPointRows(state.saves).length',ctx),0);
const empty=vm.runInContext('menuPanelHTML()',ctx);
assert.ok(empty.includes('저장된 기록이 없습니다.'));
assert.ok(empty.includes('<button data-menu="new">처음부터 다시 시작</button>'));
assert.ok(app.includes('savedPointRows(s.saves).length?'));
console.log('SAVEPOINT_MENU_CHECK PASS death picker, legacy slots, duplicate removal, selected id routing');
