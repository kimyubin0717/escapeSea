 'use strict';
(() => {
  if (new URLSearchParams(location.search).get('runtime') !== '1') return;
  const send=(action,payload='')=>console.log('ABYSS_ACTION:'+JSON.stringify({action,payload}));
  const localMenuAction=menuAction;
  let snapshot=null,noticeSerial=-1;
  // [AI: ChatGPT] 시작 - QTE 실제 CEF 카드 잘림 회귀 검사
  const checkQTE=new URLSearchParams(location.search).get('qtecheck')==='1';
  let qteChecked=false;
  // [AI] 끝
// [AI: ChatGPT] 시작 - 동일 HUD 상태의 DOM 재생성 절감
  let lastGameKey='';
// [AI] 끝
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
  let firstStatePresented=false;
// [AI] 끝
  document.body.classList.add('runtime');
  $('background').checked=false;
  syncBag=()=>{};
  saveRun=()=>false;
  readSavedRun=()=>snapshot?.hasSave ? {state:snapshot} : null;
  showMenu=()=>send('menu');
  startNewRun=()=>send('new');
  continueRun=()=>send('continue');
  window.loadSavedPoint=id=>send('loadpoint',id);
  menuAction=action=>{
    if(['help','settings','back','journal','saves'].includes(action)){localMenuAction(action);return;}
    send(action);
  };
  action=key=>send(key===' '?'space':key);
  moveCargo=(id,x,y)=>send('cargo',JSON.stringify({id,x,y}));
  // Runtime state is owned by C++; the HTML preview must never drain oxygen,
  // award parts, finish salvage, or save a separate browser game.
  animate=now=>{
// [AI: ChatGPT] 시작 - 동일 HUD 상태의 DOM 재생성 절감
    for(let i=eventToasts.length-1;i>=0;i--)if(eventToasts[i].expires<=now){$('event-toast-'+eventToasts[i].id)?.remove?.();eventToasts.splice(i,1);}
// [AI] 끝
    requestAnimationFrame(animate);
  };
  window.abyssRuntime=Object.freeze({receive(next,cargo){
    if(!next||!Array.isArray(cargo))return;
    if(window.abyssAdminUpdate)window.abyssAdminUpdate(next);
// [AI: ChatGPT] 시작 - 동일 HUD 상태의 DOM 재생성 절감
    const previousView=view;
// [AI] 끝
    // Keep CSS animations and focused controls alive between identical menu snapshots.
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    const sameMenu=next.menu&&view==='menu'&&snapshot?.hasSave===next.hasSave&&snapshot?.hasCheckpoint===next.hasCheckpoint&&snapshot?.noticeSerial===next.noticeSerial&&snapshot?.pauseMenu===next.pauseMenu&&snapshot?.saves?.auto?.savedAt===next.saves?.auto?.savedAt&&snapshot?.saves?.checkpoint?.savedAt===next.saves?.checkpoint?.savedAt;
// [AI] 끝
    const stableSavePicker=menuPanel==='saves'&&(next.menu||next.ended)&&snapshot?.ended===next.ended&&snapshot?.menu===next.menu&&snapshot?.noticeSerial===next.noticeSerial&&snapshot?.saves?.auto?.savedAt===next.saves?.auto?.savedAt&&snapshot?.saves?.checkpoint?.savedAt===next.saves?.checkpoint?.savedAt;
    snapshot=next;
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    const stableDrone=!next.menu&&view==='game'&&((next.drone?.open&&state.drone?.open)||(next.drone?.aiming&&state.drone?.aiming));
    const stableEscape=!next.menu&&view==='game'&&next.escapePhase>0&&next.escapePhase===state.escapePhase&&next.escapeCapturing===state.escapeCapturing;
// [AI] 끝
    state={...base(),...next};phase=next.phase||0;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(typeof saveProblem!=='undefined'){
      if(!next.menu)saveProblem='';
      else if(next.noticeKind==='warning'&&/불러오|저장 실패|LOAD FAILED/.test(next.notice||''))saveProblem=next.notice;
    }
// [AI] 끝
    if(typeof setCinematicAudio==='function')setCinematicAudio(next.escapePhase>0);
    const hit=$('hitFeedback');
    if(hit){
      hit.style.opacity=next.menu||next.ended||next.escapePhase>0 ? '0' : String(Math.max(0,Math.min(1,next.hurt||0)));
      hit.className=!next.menu&&!next.ended&&!(next.escapePhase>0)&&next.hurt>0 ? 'hurt' : '';
    }
    // Display whole units without changing authoritative C++ values.
    for(const key of ["oxygen","battery","health"])if(Number.isFinite(state[key]))state[key]=Math.ceil(state[key]);
    const editingAudio=view==='menu'&&next.menu&&menuPanel==='settings';
    if(view!==(next.menu?'menu':'game'))menuPanel='';
    view=next.menu?'menu':'game';runActive=false;
    const selected=bag.selected;
    bag.items=cargo.map(i=>({...bag.definition(i.kind),...i}));
    bag.selected=cargo.some(i=>i.id===selected)?selected:null;
    if(next.notice && next.noticeSerial!==noticeSerial){
      noticeSerial=next.noticeSerial;
      if(next.noticeKind)notifyToast(next.notice,next.noticeKind);
    }
    // Keep the captured pointer's element alive until drop or cancellation.
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
// [AI: ChatGPT] 시작 - 동일 HUD 상태의 DOM 재생성 절감
    const drone=state.drone?{...state.drone,cooldown:Math.ceil(state.drone.cooldown||0),hurtAge:undefined,chaseAge:undefined}:undefined;
    const gameKey=JSON.stringify([{...state,elapsed:Math.floor(state.elapsed||0),repair:Math.floor((state.repair||0)*10)/10,phase:0,hurt:(state.hurt||0)>0,conditionRemaining:Math.ceil(state.conditionRemaining||0),drone},cargo,bag.selected]);
    const stableGame=previousView==='game'&&view==='game'&&gameKey===lastGameKey;
    if(!sameMenu&&!stableSavePicker&&!editingAudio&&!stableDrone&&!stableEscape&&!stableGame&&(!screen.querySelector('.dragging')||next.menu||!next.inventory)){render();lastGameKey=gameKey;}
// [AI] 끝
    if(stableEscape){
      const fill=$('escape-fill'),pct=$('escape-percent'),time=$('escape-time');
      if(fill)fill.style.width=Math.max(0,Math.min(1,next.escapeProgress||0))*100+'%';
      if(pct)pct.textContent=Math.round((next.escapeProgress||0)*100)+'%';
      if(time)time.textContent=Math.ceil(next.escapeTime||0)+'초';
    }
    if(next.drone?.aiming){const notice=$('drone-aim-notice');if(notice)notice.textContent=next.notice||'';}
// [AI] 끝
    const marker=$('marker');if(marker)marker.style.left=Math.max(0,Math.min(1,phase))*100+'%';
    const zone=screen.querySelector('.zone');if(zone){zone.style.left=next.salvageTarget*100+'%';zone.style.width=next.salvageWindow*100+'%';}
    // [AI: ChatGPT] 시작 - QTE 한글 안내와 게이지의 카드 내부 배치 확인
    if(checkQTE&&next.salvage&&!qteChecked){
      qteChecked=true;
      requestAnimationFrame(()=>{
        const card=screen.querySelector('.salvage'),rect=card?.getBoundingClientRect();
        const children=card?Array.from(card.children):[];
        const ok=!!rect&&children.length===4&&rect.left>=0&&rect.top>=0&&rect.right<=innerWidth+1&&rect.bottom<=innerHeight+1&&children.every(n=>{const r=n.getBoundingClientRect();return r.left>=rect.left&&r.right<=rect.right+1&&r.top>=rect.top&&r.bottom<=rect.bottom-4&&n.scrollWidth<=n.clientWidth+1;});
        console.log('ABYSS_UI_CHECK: QTE_LAYOUT_CHECK '+(ok?'PASS':'FAIL')+' '+JSON.stringify({width:innerWidth,height:innerHeight,card:rect?{width:rect.width,height:rect.height}:null}));
      });
    }
    // [AI] 끝
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(!firstStatePresented){firstStatePresented=true;requestAnimationFrame(()=>console.log('ABYSS_UI_PRESENTED'));}
// [AI] 끝
  }});
  console.log('ABYSS_UI_READY');
  window.sendAudioSettings=settings=>send('audio',JSON.stringify(settings));
  window.sendControlSettings=settings=>send('controls',JSON.stringify(settings));
  if(typeof applyControlSettings==='function')applyControlSettings();
  if(typeof audioSettings!=='undefined')applyAudioSettings();
})();

