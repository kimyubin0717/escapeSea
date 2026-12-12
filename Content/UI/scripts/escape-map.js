// AI 시작
'use strict';

function escapeShotHTML(s){
  if(s.escapePhase===4)return `<section class="escape-caption" role="status"><small>노틸러스 · 1인칭 운전석</small><h2>탑승 완료 · 출항 준비</h2><p>수리한 잠수함의 운전석입니다. [F]를 눌러 출항하세요.</p><button data-escape="escape_start">출항 · [F]</button><p>[A] / [D] 조타</p></section>`;
  const qte=s.escapePhase===2,crush=s.escapePhase===5,capture=s.escapePhase===1&&s.escapeCapturing;
  return `<div class="cinema-bars" aria-hidden="true"></div><section class="escape-caption ${qte||crush?'emergency':''}" role="status"><small>노틸러스 · ${s.escapePhase===1?(capture?'크라켄 포획':'출항'):s.escapePhase===3?'긴급 상승':crush?'선체 붕괴':'외부 공격 감지'}</small><h2>${qte?'무언가 선체를 움켜쥐었습니다':crush?'촉수가 선체를 짓누르고 있습니다':s.escapePhase===3?'촉수 분리 · 최대 출력으로 탈출':capture?'크라켄의 촉수가 선체를 감싸고 있습니다':'정비소 출항 · 수중 항로 진입'}</h2>${qte?`<p>핸들을 좌우로 빠르게 번갈아 꺾으세요</p><div class="steering-controls"><button data-escape="escape_left" aria-label="왼쪽으로 조타 (A)">[A]</button><div><strong id="escape-percent">${Math.round(s.escapeProgress*100)}%</strong><div class="escape-track"><i id="escape-fill" style="width:${s.escapeProgress*100}%"></i></div><small id="escape-time">${Math.ceil(s.escapeTime)}초</small></div><button data-escape="escape_right" aria-label="오른쪽으로 조타 (D)">[D]</button></div>`:crush?'<p>[SPACE] 장면 건너뛰기</p>':'<p>[SPACE] 장면 건너뛰기 · [ESC] 메뉴</p>'}</section>`;
}
document.addEventListener('keydown',e=>{
  if(typeof state==='undefined'||typeof view==='undefined'||view!=='game')return;
  if(state.escapePhase>0){
    if(e.key==='Escape')return;
    e.preventDefault();e.stopImmediatePropagation();if(e.repeat)return;
    if(e.key.toLowerCase()==='f')action('escape_start');
    if(['a','arrowleft'].includes(e.key.toLowerCase())){action('escape_left');pressEscape('escape_left');}
    if(['d','arrowright'].includes(e.key.toLowerCase())){action('escape_right');pressEscape('escape_right');}
    if(e.key===' ')action('space');return;
  }
  // 열린 지도에서 Tab과 단추 활성화는 브라우저 기본 동작을 사용한다.
  if(state.mapOpen){
    e.stopImmediatePropagation();
    const key=e.key.toLowerCase();
    if(key==='escape'||key==='m'){e.preventDefault();if(!e.repeat)action('map_close');}
    return;
  }
  if(!state.ended&&!state.inventory&&e.key.toLowerCase()==='m'){e.preventDefault();e.stopImmediatePropagation();if(!e.repeat)action('m');return;}
},true);
// 키보드로 조타해도 단추가 눌리는 모습을 보여 준다
function pressEscape(side){const b=document.querySelector(`[data-escape="${side}"]`);if(!b)return;b.classList.add('hit');setTimeout(()=>b.classList.remove('hit'),110);}
document.addEventListener('click',e=>{
  const steering=e.target.closest?.('[data-escape]');if(steering){action(steering.dataset.escape);return;}
  const command=e.target.closest?.('[data-survey-action]');
  if(command){action(command.dataset.surveyAction);return;}
  const building=e.target.closest?.('[data-survey-building]');
  if(building){sendAbyssAction('map_building',building.dataset.surveyBuilding);return;}
  const map=e.target.closest?.('#survey-target');
  if(map){
    const rect=map.getBoundingClientRect();
    sendAbyssAction('map_point',JSON.stringify({x:(e.clientX-rect.left)/rect.width,y:(e.clientY-rect.top)/rect.height}));
  }
});

function surveyMapHTML(){
  return '<section id="survey-map" aria-label="탐사 지도"><header class="survey-header"><div><h1>탐사 지도</h1><p id="survey-coverage"></p></div><div class="survey-air"><p id="survey-resources"></p><small>지도를 보는 동안에도 시간이 흐릅니다.</small></div><button data-survey-action="map_close">닫기 <kbd>M</kbd> <kbd>ESC</kbd></button></header><div id="survey-target" role="img" aria-label="해저 지도. 클릭한 좌표나 건물에 웨이포인트를 지정합니다."></div><aside class="survey-notes"><h2>웨이포인트</h2><p id="survey-waypoint" aria-live="polite"></p><button data-survey-action="map_clear" disabled>웨이포인트 해제</button><h2 id="survey-buildings-title">발견한 건물</h2><div id="survey-buildings" role="group" aria-labelledby="survey-buildings-title"></div></aside><p class="survey-hint">지도나 건물을 클릭해 웨이포인트를 지정하세요.</p></section>';
}

function updateSurveyMap(s){
  const buildings=s.mapBuildings||[],waypoint=s.mapWaypoint;
  const list=$('survey-buildings'),active=$('survey-waypoint');
  $('survey-coverage').textContent='탐지 반경 '+(s.mapRadius||0)+' m · 탐사율 '+(s.mapExplored||0).toFixed(1)+'%';
  const air=$('survey-resources');
  air.textContent='산소 '+Math.ceil(s.oxygen)+'% · 손전등 '+(s.mapBattery||0)+'%';
  air.classList.toggle('survey-low',s.oxygen<=30);
  const description=waypoint?waypoint.name+' · '+waypoint.distance+' m'+(waypoint.id<0?' · X '+waypoint.x+' / Y '+waypoint.y+' m':''):'지정된 웨이포인트 없음';
  if(active.textContent!==description)active.textContent=description;
  document.querySelector('[data-survey-action="map_clear"]').disabled=!waypoint;
  $('survey-buildings-title').textContent='발견한 건물 '+buildings.length+'곳';
  const key=JSON.stringify(buildings);
  if(list.dataset.key!==key){
    list.innerHTML=buildings.map(b=>'<button data-survey-building="'+b.id+'"><span>'+esc(b.name)+'</span><small>'+b.distance+' m</small></button>').join('');
    list.dataset.key=key;
  }
  for(const button of list.children)button.setAttribute('aria-pressed',String(Number(button.dataset.surveyBuilding)===waypoint?.id));
}
// AI 끝
