// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
'use strict';
const droneNames=['보급 탐색','부품 탐색','위험 경보','소음 유인','보조 조명','레이더 확장'];
const droneEffects=[
  '35m 안에서 부족한 산소 또는 배터리 보급을 안내합니다. 사용한 보급은 제외합니다.',
  '35m 안에서 다음 수리에 부족한 부품을 실제로 주는 미개봉 보급함·회수 지점을 안내합니다.',
  '드론 12m 안에서 벽에 가리지 않은 적을 빛·소리로 경고합니다. 재경고 간격 8초.',
  '[X]로 14m 안의 보이는 지점을 지정합니다. 6초간 소음으로 유인한 뒤 복귀합니다. 재사용 25초. 플레이어를 보는 적은 유인에 반응하지 않습니다.',
  '배터리를 소모하지 않는 약한 보조광입니다. 손전등을 꺼도 가까운 적의 빛 감지 거리가 늘어납니다. 은신 중에는 자동 소등됩니다.',
  '지도 탐지 반경이 50m에서 100m로 넓어집니다. 한 번 탐지된 지역과 건물은 [M] 지도에 계속 남습니다.'
];
function droneChoiceHTML(d){
  return `<div class="drone-shade"></div><section class="frame drone-choice" role="dialog" aria-modal="true" aria-labelledby="drone-title"><div class="title">탐사 드론 · 복구 모듈 선택</div><h2 id="drone-title">드론 기능 선택</h2><p>회수 순간의 상태로 제안한 3개입니다. <b>선택 후 변경할 수 없습니다.</b><br>선택하는 동안 월드·자원 소모가 멈춥니다.</p><div class="drone-cards">${d.candidates.map((id,i)=>`<button data-drone-choice="${id}"><small>[${i+1}] ${i===0?'지금 가장 필요한 기능':'다른 선택'}</small><strong>${droneNames[id]}</strong><span>${droneEffects[id]}</span><em>${esc(d.reasons[i]||'')}</em><b>이 기능으로 복구</b></button>`).join('')}</div><footer><button data-drone-close>나중에 선택 · [ESC]</button><span>후보는 유지됩니다. [G]로 다시 열기</span></footer></section>`;
}
function droneHUDHTML(d){
  if(!d?.recovered)return '';
  if(d.selected<0)return '<div class="drone-hud">탐사 드론 잔해 회수 완료 · [G] 기능 선택</div>';
  return `<div class="drone-hud"><strong>탐사 드론 · ${droneNames[d.selected]}</strong><span>${esc(d.status||'대기')}</span><p>${esc(d.guidance||'')}</p>${d.selected===3?`<small>[X] 소음 지점 지정 · ${d.cooldown>0?'재사용 '+Math.ceil(d.cooldown)+'초':'준비 완료'}</small>`:d.selected===4?'<small>보조광 노출 · 은신 중 자동 소등</small>':''}</div>`;
}
function escapeShotHTML(s){
  if(s.escapePhase===4)return `<section class="escape-caption" role="status"><small>노틸러스 · 1인칭 운전석</small><h2>탑승 완료 · 출항 준비</h2><p>수리한 잠수함의 운전석입니다. [F]를 눌러 출항하세요.</p><button data-escape="escape_start">출항 · [F]</button><p>[A] / [D] 조타</p></section>`;
  const qte=s.escapePhase===2,crush=s.escapePhase===5,capture=s.escapePhase===1&&s.escapeCapturing;
  return `<div class="cinema-bars" aria-hidden="true"></div><section class="escape-caption ${qte||crush?'emergency':''}" role="status"><small>노틸러스 · ${s.escapePhase===1?(capture?'크라켄 포획':'출항'):s.escapePhase===3?'긴급 상승':crush?'선체 붕괴':'외부 공격 감지'}</small><h2>${qte?'무언가 선체를 움켜쥐었습니다':crush?'촉수가 선체를 짓누르고 있습니다':s.escapePhase===3?'촉수 분리 · 최대 출력으로 탈출':capture?'크라켄의 촉수가 선체를 감싸고 있습니다':'정비소 출항 · 수중 항로 진입'}</h2>${qte?`<p>핸들을 좌우로 빠르게 번갈아 꺾으세요</p><div class="steering-controls"><button data-escape="escape_left" aria-label="왼쪽으로 조타 (A)">[A]</button><div><strong id="escape-percent">${Math.round(s.escapeProgress*100)}%</strong><div class="escape-track"><i id="escape-fill" style="width:${s.escapeProgress*100}%"></i></div><small id="escape-time">${Math.ceil(s.escapeTime)}초</small></div><button data-escape="escape_right" aria-label="오른쪽으로 조타 (D)">[D]</button></div>`:crush?'<p>[SPACE] 장면 건너뛰기</p>':'<p>[SPACE] 장면 건너뛰기 · [ESC] 메뉴</p>'}</section>`;
}
document.addEventListener('keydown',e=>{
  if(typeof state==='undefined'||typeof view==='undefined'||view!=='game')return;
  const d=state.drone;
  if(d?.open||d?.aiming){
    e.preventDefault();e.stopImmediatePropagation();
    if(e.repeat)return;
    if(e.key==='Escape'||(d.aiming&&e.key.toLowerCase()==='x'))action('drone_close');
    if(d.open&&['1','2','3'].includes(e.key))droneAction('drone_choose',String(d.candidates[Number(e.key)-1]));
    if(d.open&&e.key==='Tab'){
      const buttons=[...document.querySelectorAll('.drone-choice button')];const i=buttons.indexOf(document.activeElement);
      buttons[(i+(e.shiftKey?-1:1)+buttons.length)%buttons.length]?.focus();
    }
    if(d.open&&(e.key==='Enter'||e.key===' ')&&document.activeElement?.tagName==='BUTTON')document.activeElement.click();
    return;
  }
  if(state.escapePhase>0){
    if(e.key==='Escape')return;
    e.preventDefault();e.stopImmediatePropagation();if(e.repeat)return;
    if(e.key.toLowerCase()==='f')action('escape_start');
    if(['a','arrowleft'].includes(e.key.toLowerCase())){action('escape_left');pressEscape('escape_left');}
    if(['d','arrowright'].includes(e.key.toLowerCase())){action('escape_right');pressEscape('escape_right');}
    if(e.key===' ')action('space');return;
  }
  // ST-059 탐사 지도: [M] 열기·닫기, 열린 동안 ↑↓/W·S 선택, Enter/E 웨이포인트, ESC 닫기
  if(state.mapOpen){
    const k=e.key.toLowerCase();const map={escape:'map_close',m:'map_close',arrowup:'map_up',w:'map_up',arrowdown:'map_down',s:'map_down',enter:'map_set',e:'map_set'}[k];
    if(map){e.preventDefault();e.stopImmediatePropagation();if(!e.repeat)action(map);}
    return;
  }
  if(!state.ended&&!state.inventory&&e.key.toLowerCase()==='m'){e.preventDefault();e.stopImmediatePropagation();if(!e.repeat)action('m');return;}
  if(!state.ended&&!state.inventory&&['g','x'].includes(e.key.toLowerCase())){e.preventDefault();e.stopImmediatePropagation();if(!e.repeat)action(e.key.toLowerCase());}
},true);
// 키보드로 조타해도 단추가 눌리는 모습을 보여 준다
function pressEscape(side){const b=document.querySelector(`[data-escape="${side}"]`);if(!b)return;b.classList.add('hit');setTimeout(()=>b.classList.remove('hit'),110);}
function droneAction(name,payload=''){
  if(window.abyssRuntime)console.log('ABYSS_ACTION:'+JSON.stringify({action:name,payload}));
}
document.addEventListener('click',e=>{
  const choice=e.target.closest?.('[data-drone-choice]');if(choice){droneAction('drone_choose',choice.dataset.droneChoice);return;}
  if(e.target.closest?.('[data-drone-close]')){action('drone_close');return;}
  const steering=e.target.closest?.('[data-escape]');if(steering){action(steering.dataset.escape);return;}
  if(state?.drone?.aiming&&view==='game'){
    const rect=$('viewport').getBoundingClientRect();
    if(e.clientX<rect.left||e.clientX>rect.right||e.clientY<rect.top||e.clientY>rect.bottom)return;
    droneAction('drone_deploy',JSON.stringify({u:(e.clientX-rect.left)/rect.width,v:(e.clientY-rect.top)/rect.height}));
  }
});
// [AI] 끝
