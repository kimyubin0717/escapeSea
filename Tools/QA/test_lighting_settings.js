'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const source=fs.readFileSync('Content/UI/scripts/experience.js','utf8');
function context(saved){
  const data=new Map(saved?[['escape-sea-controls-v1',JSON.stringify(saved)]]:[]),sent=[];
  const ctx=vm.createContext({document:{addEventListener(){},getElementById(){return null;}},
    localStorage:{getItem:k=>data.get(k),setItem:(k,v)=>data.set(k,v)},
    window:{addEventListener(){},sendControlSettings:s=>sent.push({...s})},menuPanel:'settings',menuPanelHTML(){return '';},menuHTML(){return '';},audioSettings:{music:50,effects:50},esc:s=>s});
  vm.runInContext(source,ctx);return {ctx,data,sent};
}
let run=context({sensitivity:75,invertY:true,shake:50});
assert.equal(vm.runInContext('controlSettings.darkLighting',run.ctx),true);
const html=vm.runInContext('menuPanelHTML()',run.ctx);
assert.equal((html.match(/name="world-lighting"/g)||[]).length,2);assert.ok(!html.includes('<select'));
assert.match(html,/data-control="darkLighting"/);
vm.runInContext('setControlValue({dataset:{control:"darkLighting"}},"original")',run.ctx);
assert.equal(run.sent.at(-1).darkLighting,false);
const stored=JSON.parse(run.data.get('escape-sea-controls-v1'));
assert.equal(stored.sensitivity,75);assert.equal(stored.invertY,true);assert.equal(stored.shake,50);
run=context(stored);assert.equal(vm.runInContext('controlSettings.darkLighting',run.ctx),false);
vm.runInContext('setControlValue({dataset:{control:"darkLighting"}},"dark")',run.ctx);
assert.equal(run.sent.at(-1).darkLighting,true);
console.log('LIGHTING_SETTINGS_CHECK PASS default, menu, bridge, persistence, existing controls');
