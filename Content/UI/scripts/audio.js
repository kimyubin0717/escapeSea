// AI 시작
// 역할 — 배경음악과 메뉴 효과음을 재생하고 음량을 저장한다.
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
bindSettingsRange(input=>Object.hasOwn(audioSettings,input.dataset?.audio),
  (input,value)=>setAudioVolume(input.dataset.audio,value));
window.addEventListener('pagehide',()=>backgroundMusic.pause());
// AI 끝
