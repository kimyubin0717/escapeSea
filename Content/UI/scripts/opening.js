// AI 시작
// 역할 — 새 게임 시작 전 오프닝 영상과 건너뛰기를 처리한다.
'use strict';
// 시작 영상: 시작 화면에서 "새 잠수 시작"을 누르면 먼저 보여 주고, 끝나거나 건너뛰면 원래대로 새 잠수를 시작한다.
// 재생할 수 없으면(파일 없음·코덱 미지원·재생 거부·2초 안에 시작 못 함) 바로 시작한다. R(다시 시작)·이어하기에는 나오지 않는다.
(()=>{
  const startNew=menuAction;
  let open=null;
  function finish(){
    if(!open)return;
    const o=open;open=null;clearTimeout(o.timer);o.video.remove();o.skip.remove();
    document.body.classList.remove('opening-playing');o.then();
  }
  function play(then){
    if(open)return;
    if(matchMedia('(prefers-reduced-motion:reduce)').matches){then();return;}
    const video=document.createElement('video'),skip=document.createElement('button');
    video.id='openingVideo';video.muted=true;video.playsInline=true;video.src='videos/opening.webm'; // 소리는 게임 배경음악을 그대로 둔다
    skip.id='openingSkip';skip.innerHTML='<kbd>SPACE</kbd> 건너뛰기';
    const current=open={video,skip,timer:0,then};
    const done=()=>{if(open===current)finish();};
    video.onended=done;video.onerror=done;skip.onclick=done;
    $('viewport').append(video,skip);document.body.classList.add('opening-playing');
    video.play().catch(done);
    current.timer=setTimeout(()=>{if(open===current&&video.currentTime===0)done();},2000);
  }
  window.playOpening=play;
  menuAction=action=>{if(action==='new')play(()=>startNew('new'));else startNew(action);};
  addEventListener('keydown',e=>{
    if(!open)return;
    e.preventDefault();e.stopImmediatePropagation();
    if(e.key===' '||e.key==='Enter'||e.key==='Escape')finish();
  },true);
})();
// AI 끝
