// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
'use strict';
const fs=require('node:fs'),vm=require('node:vm'),path=require('node:path'),assert=require('node:assert/strict');
const events={},sent=[];
const ctx=vm.createContext({URLSearchParams,location:{search:'?runtime=1'},localStorage:{getItem:()=>null,setItem(){}},window:{addEventListener(){}},document:{addEventListener:(name,fn)=>events[name]=fn,getElementById:()=>null},Date,Number,JSON,Math,menuPanelHTML:()=>'',menuHTML:()=>'',esc:String,time:String,readSavedRun:()=>({state:{}}),oceanHTML:()=>'',action:x=>sent.push(x),render(){},audioSettings:{music:25,effects:70},menuPanel:'',state:{pauseMenu:true,repaired:[true,false,false],oxygen:80,health:90,elapsed:40}});
ctx.saveProblem=''; // The runtime bridge owns this value in the real UI.
vm.runInContext(fs.readFileSync(path.join(__dirname,'../Content/UI/scripts/experience.js'),'utf8'),ctx);
let html=vm.runInContext('menuHTML()',ctx);assert.ok(html.includes('data-menu="resume"'));assert.ok(html.includes('data-menu="settings"')&&html.includes('data-menu="help"')&&html.includes('data-menu="journal"'));
assert.ok(html.includes('월드·산소·추격은 멈춰 있습니다'));
ctx.menuPanel='settings';html=vm.runInContext('menuPanelHTML()',ctx);assert.ok(html.includes('data-control="sensitivity"')&&html.includes('data-control="invertY"')&&html.includes('data-control="shake"'));assert.ok(vm.runInContext('menuHTML()',ctx).includes('inert'));
ctx.menuPanel='help';html=vm.runInContext('menuPanelHTML()',ctx);assert.ok(html.includes('data-help-tab="basics"'));assert.ok(html.includes('tutorial_restart'));assert.ok(html.includes('마우스 / F5')&&html.includes('1인칭·쿼터뷰 시점 전환'));
const snapshot=vm.runInContext('saveSummaryHTML({available:true,savedAt:"2026-11-28T01:00:00Z",elapsed:120,repaired:2,parts:[1,2,3]},"잠수함 중간 저장")',ctx);assert.ok(snapshot.includes('2 / 3')&&snapshot.includes('전력 1')&&snapshot.includes('선체 2')&&snapshot.includes('추진 3'));
ctx.state.journal=['은행 · 보급함 1/1 · 확인 완료'];ctx.menuPanel='journal';assert.ok(vm.runInContext('menuPanelHTML()',ctx).includes('확인 완료'));
ctx.menuPanel='';ctx.state.pauseMenu=false;ctx.state.hasCheckpoint=false;assert.match(vm.runInContext('menuHTML()',ctx),/data-menu="checkpoint" disabled/);
ctx.state.hasCheckpoint=true;assert.ok(!vm.runInContext('menuHTML()',ctx).includes('data-menu="checkpoint" disabled'));
// [AI: ChatGPT] 시작 - 상태이상 안내와 표지 겹침 방지 검사
const hud={oxygen:80,battery:100,health:100,landmarks:['은행 · 9m'],condition:1};
assert.ok(!vm.runInContext('experienceHUD('+JSON.stringify(hud)+')',ctx).includes('landmark-signs'));
hud.condition=0;assert.ok(vm.runInContext('experienceHUD('+JSON.stringify(hud)+')',ctx).includes('landmark-signs'));
// [AI] 끝
console.log('EXPERIENCE_UI: pause actions, modal focus isolation, settings, tutorial help, save metadata, journal and warning priority passed');
// [AI] 끝
