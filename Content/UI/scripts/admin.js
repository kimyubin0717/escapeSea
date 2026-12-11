'use strict';
(() => {
  if(new URLSearchParams(location.search).get('runtime')!=='1')return;
  let open=false;
  const send=(action,payload='')=>console.log('ABYSS_ACTION:'+JSON.stringify({action,payload}));
  const groups=[
    ['시간',[['time1','1배속'],['time2','2배속'],['time4','4배속'],['minute','1분 건너뛰기'],['day','1일 건너뛰기']]],
    ['잠수함 미션',[['stage0','수리 전'],['stage1','1단계 · 전력'],['stage2','2단계 · 선체'],['stage3','3단계 · 출항 준비']]],
    ['아이템 · 회복',[['item0','전력 부품 +1'],['item1','선체 부품 +1'],['item2','추진 부품 +1'],['item3','예비 산소통 +1'],['gear','용접기 · 오리발 60초'],['refill','산소·체력·배터리 회복'],['drops','도로 보급 재배치'],['bay','저장 단말기로 이동']]],
    ['회수 QTE',[['qte','미회수 아이템 QTE 시작'],['qtewin','현재 QTE 성공'],['qtefail','현재 QTE 실패']]],
    ['드론 기능 체험',[['drone0','보급'],['drone1','부품 탐색'],['drone2','위험 경보'],['drone3','소음 유인'],['drone4','보조광'],['drone5','레이더']]],
    ['상태이상',[['effect0','해제'],['effect1','암전'],['effect2','방향 감각 상실'],['effect3','과호흡'],['effect4','추위']]],
    ['최종 탈출 체험',[['escape','수리 완료 · 운전석 탑승'],['launch','잠수함 출항 · F'],['shot','현재 연출 건너뛰기'],['left','왼쪽 조타'],['right','오른쪽 조타'],['win','승리 화면'],['drown','산소 고갈 화면'],['hit','피격 사망 화면']]]
  ];
  const style=document.createElement('style');style.textContent=`
  #abyss-admin{position:fixed;inset:5vh 5vw;z-index:100000;background:#091c22f7;color:#e5f9f5;border:2px solid #62dcb8;border-radius:12px;padding:22px;overflow:auto;font:16px sans-serif;box-shadow:0 0 0 100vmax #0008;box-sizing:border-box}
  #abyss-admin[hidden],#safe-hub-banner[hidden]{display:none!important}#abyss-admin header{display:flex;justify-content:space-between;align-items:center}#abyss-admin h1{font-size:25px;margin:0 0 8px}#abyss-admin p{color:#acd7cf;margin:8px 0 16px}#abyss-admin .admin-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(245px,1fr));gap:14px}#abyss-admin section{padding:14px;background:#142d34;border:1px solid #37635e;border-radius:6px}#abyss-admin h2{font-size:18px;margin:0 0 10px}#abyss-admin button{font:inherit;padding:10px 13px;margin:4px;border:1px solid #65998e;border-radius:4px;background:#1c4547;color:#fff;cursor:pointer;min-height:40px}#abyss-admin button:hover,#abyss-admin button:focus{background:#287363;outline:2px solid #b5ffdc}#abyss-admin button:disabled{opacity:.35;cursor:default}
  #safe-hub-banner{position:fixed;top:72px;left:50%;transform:translateX(-50%);z-index:9000;padding:9px 20px;border:1px solid #73dec3;border-radius:4px;background:#082520d9;color:#c1ffe7;font:16px sans-serif;pointer-events:none;text-align:center}
  `;document.head.appendChild(style);
  const panel=document.createElement('aside');panel.id='abyss-admin';panel.hidden=true;panel.setAttribute('role','dialog');panel.setAttribute('aria-label','F8 관리자 디버그');
  panel.innerHTML='<header><h1>관리자 · 기능 체험</h1><button data-admin="close">닫기 [F8]</button></header><p>메뉴가 열린 동안 산소·AI·미션 시간은 멈춥니다. 닫으면 선택한 배속으로 진행합니다.</p><p id="admin-status"></p><div class="admin-grid">'+groups.map(([title,buttons])=>'<section><h2>'+title+'</h2>'+buttons.map(([id,label])=>'<button data-admin="'+id+'">'+label+'</button>').join('')+'</section>').join('')+'</div>';
  document.body.appendChild(panel);
  const banner=document.createElement('div');banner.id='safe-hub-banner';banner.hidden=true;banner.textContent='정비소 · 안전 구역  |  청록색 저장 단말기 · 드론 정비대';document.body.appendChild(banner);
  panel.addEventListener('click',e=>{const b=e.target.closest('button[data-admin]');if(!b||b.disabled)return;const a=b.dataset.admin;send(a==='close'?'admin_toggle':'admin',a==='close'?'':a);});
  document.addEventListener('keydown',e=>{
    if(e.key==='F8'||(open&&e.key==='Escape')){e.preventDefault();e.stopImmediatePropagation();if(!e.repeat)send('admin_toggle');return;}
    if(open)e.stopImmediatePropagation();
  },true);
  window.abyssAdminUpdate=s=>{
    open=!!s.adminOpen;panel.hidden=!open;
    banner.hidden=!s.safeBay||s.menu||s.ended||s.inventory||s.mapOpen||s.escapePhase>0||open;
    document.getElementById('admin-status').textContent=`${s.gameDay||1}일차 · 잠수 ${Math.floor(s.elapsed||0)}초 · ${s.adminTimeScale||1}배속 · 수리 ${(s.repaired||[]).filter(Boolean).length}/3 · 산소 ${Math.ceil(s.oxygen||0)}%`;
    for(const b of panel.querySelectorAll('[data-admin="qtewin"],[data-admin="qtefail"]'))b.disabled=!s.salvage;
  };
})();
