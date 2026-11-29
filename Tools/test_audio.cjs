'use strict';
const fs=require('node:fs');
const path=require('node:path');
const vm=require('node:vm');
const assert=require('node:assert/strict');
const code=fs.readFileSync(path.join(__dirname,'../Content/UI/scripts/audio.js'),'utf8');
function setup(saved){
  const listeners={},messages=[],output={textContent:''};
  let stored=saved;
  class Audio{
    constructor(src){this.src=src;this.paused=true;this.plays=0;}
    play(){this.paused=false;this.plays++;return Promise.resolve();}
    pause(){this.paused=true;}
  }
  const context=vm.createContext({Audio,localStorage:{getItem:()=>stored,setItem:(key,value)=>{stored=value;}},
    document:{addEventListener:(key,fn)=>(listeners[key]??=[]).push(fn),getElementById:()=>output},
    window:{addEventListener(){},sendAudioSettings:value=>messages.push({...value})}});
  vm.runInContext(code,context);
  return {run:s=>vm.runInContext(s,context),messages,output,stored:()=>stored,
    pointer:(kind,event)=>listeners[kind].forEach(fn=>fn(event)),
    input:(key,value)=>listeners.input.forEach(fn=>fn({target:{dataset:{audio:key},value}})),
    gesture:()=>listeners.pointerdown.forEach(fn=>fn({target:{dataset:{}}}))};
}
const fresh=setup(null);
assert.equal(fresh.run('backgroundMusic.volume'),.25);
assert.equal(fresh.run('backgroundMusic.loop'),true);
assert.equal(fresh.run('backgroundMusic.plays'),0,'Music waits for interaction');
fresh.gesture();assert.equal(fresh.run('backgroundMusic.plays'),1);
fresh.input('music','0');assert.equal(fresh.run('backgroundMusic.paused'),true);
assert.equal(fresh.output.textContent,'0%');
fresh.input('music','42');assert.equal(fresh.run('backgroundMusic.volume'),.42);
fresh.input('effects','0');assert.equal(fresh.messages.at(-1).effects,0,'Mute reaches Unreal');
fresh.run('playMenuSound()');assert.equal(fresh.run('menuSound.plays'),0);
fresh.input('effects','35');fresh.run('playMenuSound()');
assert.equal(fresh.run('menuSound.volume'),.35);
fresh.input('effects','0');
const restored=setup(fresh.stored());
assert.equal(restored.run('audioSettings.music'),42);
assert.equal(restored.run('audioSettings.effects'),0);
const invalid=setup('{"music":1000,"effects":"loud"}');
assert.equal(invalid.run('audioSettings.music'),100);
assert.equal(invalid.run('audioSettings.effects'),70);
invalid.input('music','NaN');assert.equal(invalid.run('audioSettings.music'),100);
assert.equal(setup('broken json').run('audioSettings.music'),25);
const dragging=setup(null);
let captured=false;
const range={dataset:{audio:'music'},value:25,focus(){},getBoundingClientRect:()=>({left:20,width:200}),setPointerCapture(){captured=true;},hasPointerCapture:()=>captured,releasePointerCapture(){captured=false;}};
dragging.pointer('pointerdown',{target:range,pointerId:4,clientX:70,preventDefault(){}});
dragging.pointer('pointerup',{target:range,pointerId:4,clientX:220});
assert.equal(dragging.run('audioSettings.music'),100,'CEF release position updates volume even when pointermove is omitted');
assert.equal(captured,false);
console.log('PASS: music playback, independent volume, mute, persistence, clamping and malformed storage');
