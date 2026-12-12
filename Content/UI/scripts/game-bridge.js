// AI 시작
// 역할 — 브라우저 UI와 언리얼 사이의 상태 및 입력 메시지를 연결한다.
 'use strict';
function sendAbyssAction(action, payload='') {
  console.log('ABYSS_ACTION:'+JSON.stringify({action,payload}));
}
(() => {
  if (new URLSearchParams(location.search).get('runtime') !== '1') return;
  const localMenuAction=menuAction;
  let snapshot=null,noticeSerial=-1;
  const checkQTE=new URLSearchParams(location.search).get('qtecheck')==='1';
  let qteChecked=false;
  let lastGameKey='';
  let firstStatePresented=false;
  document.body.classList.add('runtime');
  $('background').checked=false;
  syncBag=()=>{};
  saveRun=()=>false;
  readSavedRun=()=>snapshot?.hasSave ? {state:snapshot} : null;
  showMenu=()=>sendAbyssAction('menu');
  startNewRun=()=>sendAbyssAction('new');
  continueRun=()=>sendAbyssAction('continue');
  window.loadSavedPoint=id=>sendAbyssAction('loadpoint',id);
  menuAction=action=>{
    if(['help','settings','back','journal','saves'].includes(action)){localMenuAction(action);return;}
    sendAbyssAction(action);
  };
  action=key=>sendAbyssAction(key===' '?'space':key);
  moveCargo=(id,x,y)=>sendAbyssAction('cargo',JSON.stringify({id,x,y}));
  // Runtime state is owned by C++; the HTML preview must never drain oxygen,
  // award parts, finish salvage, or save a separate browser game.
  animate=now=>{
    for(let i=eventToasts.length-1;i>=0;i--)if(eventToasts[i].expires<=now){$('event-toast-'+eventToasts[i].id)?.remove?.();eventToasts.splice(i,1);}
    requestAnimationFrame(animate);
  };
  window.abyssRuntime=Object.freeze({receive(next,cargo){
    if(!next||!Array.isArray(cargo))return;
    if(window.abyssAdminUpdate)window.abyssAdminUpdate(next);
    const previousView=view;
    // Keep CSS animations and focused controls alive between identical menu snapshots.
    const sameMenu=next.menu&&view==='menu'&&snapshot?.hasSave===next.hasSave&&snapshot?.hasCheckpoint===next.hasCheckpoint&&snapshot?.noticeSerial===next.noticeSerial&&snapshot?.pauseMenu===next.pauseMenu&&snapshot?.saves?.auto?.savedAt===next.saves?.auto?.savedAt&&snapshot?.saves?.checkpoint?.savedAt===next.saves?.checkpoint?.savedAt;
    const stableSavePicker=menuPanel==='saves'&&(next.menu||next.ended)&&snapshot?.ended===next.ended&&snapshot?.menu===next.menu&&snapshot?.noticeSerial===next.noticeSerial&&snapshot?.saves?.auto?.savedAt===next.saves?.auto?.savedAt&&snapshot?.saves?.checkpoint?.savedAt===next.saves?.checkpoint?.savedAt;
    snapshot=next;
    const stableEscape=!next.menu&&view==='game'&&next.escapePhase>0&&next.escapePhase===state.escapePhase&&next.escapeCapturing===state.escapeCapturing;
    state={...base(),...next};phase=next.phase||0;
    if(typeof saveProblem!=='undefined'){
      if(!next.menu)saveProblem='';
      else if(next.noticeKind==='warning'&&/불러오|저장 실패|LOAD FAILED/.test(next.notice||''))saveProblem=next.notice;
    }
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
    const gameKey=JSON.stringify([{...state,elapsed:Math.floor(state.elapsed||0),repair:Math.floor((state.repair||0)*10)/10,phase:0,hurt:(state.hurt||0)>0,conditionRemaining:Math.ceil(state.conditionRemaining||0)},cargo,bag.selected]);
    const stableGame=previousView==='game'&&view==='game'&&gameKey===lastGameKey;
    const stableSurvey=next.mapOpen&&!next.menu&&!next.ended&&!next.escapePhase&&screen.className==='survey-screen';
    if(stableSurvey)updateSurveyMap(state);
    else if(!sameMenu&&!stableSavePicker&&!editingAudio&&!stableEscape&&!stableGame&&(!screen.querySelector('.dragging')||next.menu||!next.inventory)){render();lastGameKey=gameKey;}
    if(stableEscape){
      const fill=$('escape-fill'),pct=$('escape-percent'),time=$('escape-time');
      if(fill)fill.style.width=Math.max(0,Math.min(1,next.escapeProgress||0))*100+'%';
      if(pct)pct.textContent=Math.round((next.escapeProgress||0)*100)+'%';
      if(time)time.textContent=Math.ceil(next.escapeTime||0)+'초';
    }
    const marker=$('marker');if(marker)marker.style.left=Math.max(0,Math.min(1,phase))*100+'%';
    const zone=screen.querySelector('.zone');if(zone){zone.style.left=next.salvageTarget*100+'%';zone.style.width=next.salvageWindow*100+'%';}
    if(checkQTE&&next.salvage&&!qteChecked){
      qteChecked=true;
      requestAnimationFrame(()=>{
        const card=screen.querySelector('.salvage'),rect=card?.getBoundingClientRect();
        const children=card?Array.from(card.children):[];
        const ok=!!rect&&children.length===4&&rect.left>=0&&rect.top>=0&&rect.right<=innerWidth+1&&rect.bottom<=innerHeight+1&&children.every(n=>{const r=n.getBoundingClientRect();return r.left>=rect.left&&r.right<=rect.right+1&&r.top>=rect.top&&r.bottom<=rect.bottom-4&&n.scrollWidth<=n.clientWidth+1;});
        console.log('ABYSS_UI_CHECK: QTE_LAYOUT_CHECK '+(ok?'PASS':'FAIL')+' '+JSON.stringify({width:innerWidth,height:innerHeight,card:rect?{width:rect.width,height:rect.height}:null}));
      });
    }
    if(!firstStatePresented){firstStatePresented=true;requestAnimationFrame(()=>console.log('ABYSS_UI_PRESENTED'));}
  }});
  console.log('ABYSS_UI_READY');
  window.sendAudioSettings=settings=>sendAbyssAction('audio',JSON.stringify(settings));
  window.sendControlSettings=settings=>sendAbyssAction('controls',JSON.stringify(settings));
  if(typeof applyControlSettings==='function')applyControlSettings();
  if(typeof audioSettings!=='undefined')applyAudioSettings();
})();
// AI 끝

