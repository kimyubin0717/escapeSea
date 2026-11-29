// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
'use strict';
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm'),assert=require('node:assert/strict');
const code=fs.readFileSync(path.join(__dirname,'../Content/UI/scripts/menu.js'),'utf8');
function menu(runtime,hasCheckpoint){
  const ctx=vm.createContext({URLSearchParams,location:{search:runtime?'?runtime=1':''},state:{hasCheckpoint},localStorage:{getItem:()=>null},esc:String,time:String});
  vm.runInContext(code,ctx);return vm.runInContext('menuHTML()',ctx);
}
assert.match(menu(true,false),/data-menu="checkpoint" disabled/,'Unavailable checkpoints remain disabled');
assert.match(menu(true,true),/data-menu="checkpoint" ><span>잠수함 저장 불러오기/,'Available checkpoint has its own load button');
assert.ok(!menu(false,true).includes('data-menu="checkpoint"'),'HTML preview must not claim a native checkpoint exists');
console.log('CHECKPOINT_MENU: availability, separate native load action and preview isolation passed');
// [AI] 끝
