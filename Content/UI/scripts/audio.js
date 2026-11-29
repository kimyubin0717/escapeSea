'use strict';
const AUDIO_SETTINGS_KEY='escape-sea-audio-v1';
const audioSettings={music:25,effects:70};
let cinematicDuck=1;
function setCinematicAudio(active){cinematicDuck=active ? 0.4 : 1;backgroundMusic.volume=audioSettings.music/100*cinematicDuck;}
try{
  const saved=JSON.parse(localStorage.getItem(AUDIO_SETTINGS_KEY)||'null');
  for(const key of Object.keys(audioSettings)){
    if(Number.isFinite(saved?.[key]))audioSettings[key]=Math.max(0,Math.min(100,saved[key]));
  }
}catch{}
// WAV also works in the editor's embedded Chromium without proprietary codecs.
const backgroundMusic=new Audio('../Audio/EscapeSea/Source/escape-sea-bgm.wav');
backgroundMusic.loop=true;
backgroundMusic.preload='auto';
backgroundMusic.volume=audioSettings.music/100;
const menuSound=new Audio('../Audio/EscapeSea/Source/ui_confirm.wav');
menuSound.preload='auto';
function playMenuSound(){
  if(audioSettings.effects===0)return;
  menuSound.volume=audioSettings.effects/100;
  menuSound.currentTime=0;
  menuSound.play().catch(()=>{});
}
document.addEventListener('click',event=>{
  if(event.target.closest?.('[data-menu]'))playMenuSound();
});
function startBackgroundMusic(){
  if(audioSettings.music>0&&backgroundMusic.paused)backgroundMusic.play().catch(()=>{});
}
function applyAudioSettings(){
  backgroundMusic.volume=audioSettings.music/100*cinematicDuck;
  if(audioSettings.music===0)backgroundMusic.pause();
  else startBackgroundMusic();
  if(typeof window.sendAudioSettings==='function')window.sendAudioSettings(audioSettings);
}
document.addEventListener('pointerdown',startBackgroundMusic);
document.addEventListener('keydown',startBackgroundMusic);
function setAudioVolume(key,value){
  if(!Object.hasOwn(audioSettings,key))return;
  value=Number(value);
  if(!Number.isFinite(value))return;
  audioSettings[key]=Math.max(0,Math.min(100,value));
  const output=document.getElementById('audio-'+key+'-value');
  if(output)output.textContent=audioSettings[key]+'%';
  try{localStorage.setItem(AUDIO_SETTINGS_KEY,JSON.stringify(audioSettings));}catch{}
  applyAudioSettings();
}
document.addEventListener('input',event=>setAudioVolume(event.target.dataset?.audio,event.target.value));
let audioDrag=null;
function dragAudioVolume(event){
  if(!audioDrag||event.pointerId!==audioDrag.pointer)return;
  const rect=audioDrag.input.getBoundingClientRect();
  const value=Math.round(100*Math.max(0,Math.min(1,(event.clientX-rect.left)/rect.width)));
  audioDrag.input.value=value;
  setAudioVolume(audioDrag.key,value);
}
document.addEventListener('pointerdown',event=>{
  const key=event.target.dataset?.audio;
  if(!Object.hasOwn(audioSettings,key))return;
  event.preventDefault();event.target.focus();
  audioDrag={input:event.target,key,pointer:event.pointerId};
  event.target.setPointerCapture(event.pointerId);
  dragAudioVolume(event);
});
document.addEventListener('pointermove',dragAudioVolume);
document.addEventListener('pointerup',event=>{
  if(!audioDrag||event.pointerId!==audioDrag.pointer)return;
  dragAudioVolume(event);
  const input=audioDrag.input;audioDrag=null;
  if(input.hasPointerCapture(event.pointerId))input.releasePointerCapture(event.pointerId);
});
document.addEventListener('pointercancel',()=>{audioDrag=null;});
window.addEventListener('pagehide',()=>backgroundMusic.pause());
