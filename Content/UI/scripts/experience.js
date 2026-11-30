// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
'use strict';
const controlSettings={sensitivity:100,invertY:false,shake:100,darkLighting:true};
try{
  const saved=JSON.parse(localStorage.getItem('escape-sea-controls-v1')||'null');
  if(Number.isFinite(saved?.sensitivity))controlSettings.sensitivity=Math.max(25,Math.min(200,saved.sensitivity));
  if(Number.isFinite(saved?.shake))controlSettings.shake=Math.max(0,Math.min(100,saved.shake));
  if(typeof saved?.invertY==='boolean')controlSettings.invertY=saved.invertY;
  if(typeof saved?.darkLighting==='boolean')controlSettings.darkLighting=saved.darkLighting;
}catch{}
function applyControlSettings(){if(typeof window.sendControlSettings==='function')window.sendControlSettings(controlSettings);}
function setControlValue(input,value){
  const key=input.dataset.control;if(!Object.hasOwn(controlSettings,key))return;
  controlSettings[key]=key==='darkLighting'?value==='dark':key==='invertY'?input.checked:Math.max(key==='sensitivity'?25:0,Math.min(key==='sensitivity'?200:100,Number(value)||0));
  const output=document.getElementById('control-'+key+'-value');if(output)output.textContent=controlSettings[key]+'%';
  try{localStorage.setItem('escape-sea-controls-v1',JSON.stringify(controlSettings));}catch{}
  applyControlSettings();
}
document.addEventListener('input',e=>{if(e.target.dataset?.control)setControlValue(e.target,e.target.value);});
let controlDrag=null;
function dragControl(e){
  if(!controlDrag||e.pointerId!==controlDrag.pointer)return;
  const input=controlDrag.input,rect=input.getBoundingClientRect(),min=Number(input.min),max=Number(input.max);
  const value=Math.round(min+(max-min)*Math.max(0,Math.min(1,(e.clientX-rect.left)/rect.width)));
  input.value=value;setControlValue(input,value);
}
document.addEventListener('pointerdown',e=>{
  if(!e.target.dataset?.control||e.target.type!=='range')return;
  e.preventDefault();e.target.focus();controlDrag={input:e.target,pointer:e.pointerId};e.target.setPointerCapture(e.pointerId);dragControl(e);
});
document.addEventListener('pointermove',dragControl);
document.addEventListener('pointerup',e=>{
  if(!controlDrag||e.pointerId!==controlDrag.pointer)return;dragControl(e);
  const input=controlDrag.input;controlDrag=null;if(input.hasPointerCapture(e.pointerId))input.releasePointerCapture(e.pointerId);
});
document.addEventListener('pointercancel',()=>{controlDrag=null;});window.addEventListener('blur',()=>{controlDrag=null;});

function saveSummaryHTML(info,label){
  if(!info?.available)return `<article class="save-summary"><small>${label}</small><strong>저장 기록 없음</strong><p>${label.includes('잠수함')?'잠수함의 SAVE 지점에서 [E]로 저장하세요.':'새 잠수를 시작하면 자동 저장됩니다.'}</p></article>`;
  const date=new Date(info.savedAt),stamp=Number.isNaN(date.getTime())?'이전 저장':date.toLocaleString('ko-KR',{month:'short',day:'numeric',hour:'2-digit',minute:'2-digit',second:'2-digit'});
  return `<article class="save-summary"><small>${label} · ${esc(stamp)}</small><strong>잠수함 수리 ${info.repaired||0} / 3</strong><i class="save-steps s${info.repaired||0}" aria-hidden="true"></i><p>${esc(info.area||'침수 도시')} · 잠수 ${time(info.elapsed||0)}</p><div>전력 ${info.parts?.[0]||0} · 선체 ${info.parts?.[1]||0} · 추진 ${info.parts?.[2]||0}</div></article>`;
}
function repairReadout(s){return `<div class="repair-readout" aria-label="잠수함 수리 상태">${['전력','선체','추진'].map((name,i)=>`<span class="${s.repaired[i]?'online':''}">${s.repaired[i]?'●':'○'} ${name}</span>`).join('')}</div>`;}
function vitalBar(r){return `<div class="meter" style="--color:var(--${r<=.3?"red":"teal"})"><div class="fill" style="width:${Math.max(0,Math.min(100,r*100))}%"></div></div>`;}
function experienceHUD(s){
  if(s.ended||s.escapePhase>0)return '';
  const critical=s.hurt>0||s.oxygen<=15;
  return `<aside class="place-banner"><strong>${esc(s.area||'침수 도시')}</strong><small>${esc(s.roomStatus||'')}</small></aside>${!s.inventory?`<div class="experience-vitals ${s.oxygen<=30?'low':''}"><div class="air-dial"><svg viewBox="0 0 120 120" aria-hidden="true"><g transform="rotate(135 60 60)"><circle class="t" cx="60" cy="60" r="50" pathLength="100" stroke-dasharray="75 100"/><circle class="z" cx="60" cy="60" r="50" pathLength="100" stroke-dasharray="22.5 100"/><circle class="f" cx="60" cy="60" r="50" pathLength="100" stroke-dasharray="${Math.max(0,Math.min(100,s.oxygen))*.75} 100"/></g></svg><i class="needle" style="transform:rotate(${-135+Math.max(0,Math.min(100,s.oxygen))*2.7}deg)"></i><b>${Math.ceil(s.oxygen)}</b><span>산소 %</span></div><div class="vital ${s.health<=30?'bad':''}"><span>체력</span>${vitalBar(s.health/100)}<b>${Math.ceil(s.health)}</b></div><div class="vital ${s.battery<=20?'bad':''}"><span>손전등</span>${vitalBar(s.battery/120)}<b>${Math.ceil(s.battery/120*100)}%</b></div><small>[Q] 산소통 ${s.tanks||0} · [TAB] 장비 · [ESC] 메뉴</small></div>${!s.condition&&s.landmarks?.length?`<aside class="landmark-signs"><small>가까운 곳 · 직선 거리</small>${s.landmarks.map(x=>`<span>${esc(x)}</span>`).join('')}</aside>`:''}`:''}${s.tutorial&&!critical&&!s.inventory?`<aside class="tutorial-card" role="status"><small>잠수 안내 · [H] 숨기기</small><p>${esc(s.tutorial)}</p></aside>`:''}`;
}
const oldMenuPanelHTML=menuPanelHTML;
menuHTML=()=>{
  const s=state;
  if(s.pauseMenu)return `<div class="pause-shade"></div><div class="pause-wreck" aria-hidden="true"></div><section class="pause-menu frame" aria-label="일시정지 메뉴" ${menuPanel?"inert":""}><header><small>잠수 일시정지</small><h1>숨을 참는 중</h1><p>월드·산소·추격은 멈춰 있습니다.</p></header><div class="pause-columns"><nav><button data-menu="resume" autofocus>게임 계속하기 <small>ESC</small></button><button data-menu="saves">저장 시점 선택</button><button data-menu="settings">설정</button><button data-menu="help">조작법·잠수 안내</button><button data-menu="journal">탐사 기록</button><button data-menu="home">시작 화면으로</button><button data-menu="quit">게임 종료</button></nav><div class="pause-status"><h2>${esc(s.area||'침수 도시')}</h2>${repairReadout(s)}<p>잠수 시간 ${time(s.elapsed)} · 산소 ${Math.ceil(s.oxygen)}% · 체력 ${Math.ceil(s.health)}</p>${saveSummaryHTML(s.saves?.auto,'최근 자동 저장')}${saveSummaryHTML(s.saves?.checkpoint,'잠수함 중간 저장')}</div></div></section>${menuPanelHTML()}`;
  const saved=readSavedRun();
  return `${oceanHTML()}<section class="experience-title" aria-label="시작 메뉴" ${menuPanel?"inert":""}><small>수심 84m · 지상 신호 없음</small><h1>Escape<br>Sea</h1><p>도시는 가라앉았고, 아래에는 아직 무언가 있습니다.</p><nav>${saved?'':'<button data-menu="new">새 잠수 시작</button>'}<button data-menu="continue" ${saved?'':'disabled'}>최근 자동 저장 이어하기</button>${saved?'<button data-menu="new">새 잠수 시작</button>':''}${new URLSearchParams(location.search).get('runtime')==='1'?`<button data-menu="checkpoint" ${s.hasCheckpoint?'':'disabled'}>잠수함 저장 불러오기</button>`:''}<button data-menu="saves">저장 시점 선택</button><button data-menu="settings">설정</button><button data-menu="help">조작법·잠수 안내</button><button data-menu="quit">게임 종료</button></nav><p class="title-note">${esc(saveProblem||'조작은 잠수하면서 하나씩 알려 드립니다.')}</p></section><aside class="title-saves">${saveSummaryHTML(s.saves?.auto,'최근 자동 저장')}${saveSummaryHTML(s.saves?.checkpoint,'잠수함 중간 저장')}</aside>${menuPanelHTML()}`;
};
function controlSlider(key,label,min,max){return `<label>${label}<output id="control-${key}-value">${controlSettings[key]}%</output><input data-control="${key}" type="range" min="${min}" max="${max}" step="1" value="${controlSettings[key]}"></label>`;}
let helpTab='basics';
menuPanelHTML=()=>{
  const back='<button id="menuBack" data-menu="back" class="panel-back">돌아가기 · ESC</button>';
  if(menuPanel==='settings')return `<div class="menu-modal-shade"></div><section class="frame readable-modal" role="dialog" aria-modal="true" aria-label="설정"><header><small>설정</small><h2>시야와 소리</h2><p>변경은 즉시 적용되고 다음 실행에도 유지됩니다.</p></header><div class="settings-columns"><section><h3>소리</h3>${[['music','배경음악'],['effects','효과음']].map(([key,label])=>`<label>${label}<output id="audio-${key}-value">${audioSettings[key]}%</output><input id="audio-${key}" data-audio="${key}" type="range" min="0" max="100" value="${audioSettings[key]}"></label>`).join('')}<p>0%는 음소거입니다.</p><h3>관리자 설정</h3><p>월드 밝기</p><label class="checkbox-control"><input type="radio" name="world-lighting" data-control="darkLighting" value="dark" ${controlSettings.darkLighting?'checked':''}> 어두운 심해 (기본)</label><label class="checkbox-control"><input type="radio" name="world-lighting" data-control="darkLighting" value="original" ${!controlSettings.darkLighting?'checked':''}> 기존 밝기</label><p>손전등은 두 버전 모두 넓고 강한 빛을 사용합니다.</p></section><section><h3>시점·화면</h3>${controlSlider('sensitivity','마우스 감도',25,200)}<label class="checkbox-control"><input data-control="invertY" type="checkbox" ${controlSettings.invertY?'checked':''}> 마우스 상하 반전</label>${controlSlider('shake','탈출 연출 흔들림',0,100)}<p>0%로 설정하면 조타 연출의 선체 흔들림을 끕니다.</p></section></div>${back}</section>`;
  if(menuPanel==='saves'){
    const rows=savedPointRows(state.saves);
    return `<div class="menu-modal-shade"></div><section class="frame readable-modal" role="dialog" aria-modal="true" aria-label="저장 시점 선택"><header><small>저장 시점</small><h2>어디로 돌아갈까요</h2><p>최근 기록 10개와 최신 자동·잠수함 저장을 선택할 수 있습니다.</p>${state.notice?`<p role="status">${esc(state.notice)}</p>`:''}</header><div class="journal-list">${rows.length?rows.map(row=>`<div class="save-point">${saveSummaryHTML(row,row.kind==='checkpoint'?'잠수함 저장':'자동 저장')}<button data-savepoint="${esc(row.id)}">이 시점으로 불러오기</button></div>`).join(''):'<p>저장된 기록이 없습니다. 처음부터 다시 시작해 주세요.</p><button data-menu="new">처음부터 다시 시작</button>'}</div>${back}</section>`;
  }
  if(menuPanel==='journal')return `<div class="menu-modal-shade"></div><section class="frame readable-modal" role="dialog" aria-modal="true" aria-label="탐사 기록"><header><small>탐사 기록</small><h2>불이 꺼진 곳들</h2><p>들어갔던 건물과 보급함 확인 상태입니다.</p></header><div class="journal-list">${state.journal?.length?state.journal.map(x=>`<p>${esc(x)}</p>`).join(''):'<p>아직 기록한 건물이 없습니다. 건물 안에 들어가면 기록됩니다.</p>'}</div>${back}</section>`;
  if(menuPanel==='help'){
    const groups={basics:[['W A S D / SHIFT','이동 / 빠른 이동. 달리면 산소와 소음이 늘어납니다.'],['마우스 / V','주변 살피기 / 시점 전환. 설정에서 감도를 바꿀 수 있습니다.'],['E / SPACE','강조된 대상에 상호작용 / 회수 중 녹색 구간에 타이밍 맞추기.'],['TAB / ESC','인벤토리 / 일시정지 메뉴. 메뉴에서 계속하기로 바로 돌아옵니다.']],survival:[['Q','예비 산소통 사용. 산소가 가득 차면 소비하지 않습니다.'],['F','손전등 켜기·끄기. 빛은 시야를 돕지만 적에게 노출됩니다.'],['은신 / 피난처','해초의 [E] 은신과 건물 피난처를 활용하세요. 모든 실내가 안전한 것은 아닙니다.'],['G / X','미선택 드론 기능 제안 다시 열기 / 소음 유인 기능의 목표 지점 지정.']],progress:[['탐험','건물의 보급함을 열고 종류별 부품 2개를 모으세요. 상자 안의 소리와 움직임에 주의하세요.'],['수리','용접기를 챙기고 선체 가까이에서 [E]로 수리를 시작하세요. 전력 → 선체 → 추진 순서로 각 4초 동안 머무르세요.'],['SAVE / E','잠수함의 중간 저장은 자동 저장과 별도입니다. 시작 메뉴에서 어느 저장을 불러올지 고를 수 있습니다.'],['탈출 / A D','모든 수리를 마친 뒤 탑승하세요. 공격받으면 좌우를 빠르게 번갈아 조작합니다.']]};
    return `<div class="menu-modal-shade"></div><section class="frame readable-modal" role="dialog" aria-modal="true" aria-label="조작법"><header><small>조작법·잠수 안내</small><h2>살아남는 법</h2></header><nav class="help-tabs">${[['basics','기본 조작'],['survival','생존·장비'],['progress','탐색·진행']].map(([id,label])=>`<button data-help-tab="${id}" aria-selected="${helpTab===id}">${label}</button>`).join('')}</nav><dl class="readable-help">${groups[helpTab].map(([key,detail])=>`<div><dt>${key}</dt><dd>${detail}</dd></div>`).join('')}</dl><div class="tutorial-options"><button data-experience="tutorial_enable">상황별 안내 켜기</button><button data-experience="tutorial_restart">안내 처음부터 보기</button><small>게임 진행과 획득한 아이템은 바뀌지 않습니다.</small></div>${back}</section>`;
  }
  return oldMenuPanelHTML();
};
document.addEventListener('click',e=>{
  const tab=e.target.closest?.('[data-help-tab]');if(tab){helpTab=tab.dataset.helpTab;render();return;}
  const command=e.target.closest?.('[data-experience]');if(command)action(command.dataset.experience);
});
document.addEventListener('keydown',e=>{
  if(typeof state==='undefined'||typeof view==='undefined'||view!=='game'||state.ended||state.drone?.open||state.drone?.aiming)return;
  if(e.key.toLowerCase()==='h'&&!e.repeat){e.preventDefault();e.stopImmediatePropagation();action('tutorial_skip');}
},true);
// [AI] 끝

function savedPointRows(saves){
  const rows=(saves?.history||[]).filter(r=>r.available).map(r=>({...r}));
  for(const [id,kind] of [['auto','auto'],['checkpoint','checkpoint']]){
    const row=saves?.[id];
    if(row?.available&&!rows.some(r=>r.savedAt===row.savedAt&&r.kind===kind))rows.push({...row,id,kind});
  }
  return rows.sort((a,b)=>String(b.savedAt).localeCompare(String(a.savedAt)));
}
document.addEventListener('click',e=>{
  const target=e.target.closest?.('[data-savepoint]');if(!target)return;
  const id=target.dataset.savepoint;
  if(!savedPointRows(state.saves).some(r=>r.id===id))return;
  window.loadSavedPoint?.(id);
});
