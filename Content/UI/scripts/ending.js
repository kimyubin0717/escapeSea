// AI 시작
// 역할 — 탈출과 실패 결과에 맞춰 엔딩 영상을 재생한다.
'use strict';
// 결과 영상. 화면(#screen)은 상태가 바뀔 때마다 다시 그려지므로 영상은 그 바깥에 따로 둔다.
// 영상이 안 나오면(파일 없음·코덱 미지원·재생 거부) 기존 결과 화면을 바로 보여 준다.
const endingVideo={kind:'',element:null,timer:0};
function endingVideoDone(){
  clearTimeout(endingVideo.timer);
  document.body.classList.remove('ending-playing');
}
function endingVideoStop(){
  endingVideoDone();
  endingVideo.element?.remove();endingVideo.element=null;endingVideo.kind='';
  $('endingSkip')?.remove();
}
function updateEndingVideo(){
  // 크라켄에게 짓눌린 사망은 게임 안 연출이 끝이므로 다른 생물의 피격 영상을 붙이지 않는다.
  const crushed=!state.won&&/짓눌/.test(state.reason||'');
  const kind=view==='game'&&state.ended&&!crushed?(state.won?'win':/OXYGEN/.test(state.reason)?'drown':'hit'):'';
  if(kind===endingVideo.kind)return;
  endingVideoStop();
  if(!kind||matchMedia('(prefers-reduced-motion:reduce)').matches)return;
  endingVideo.kind=kind;
  const v=endingVideo.element=document.createElement('video');
  v.id='endingVideo';v.muted=true;v.playsInline=true;v.src=`videos/ending-${kind}.webm`; // 소리는 게임(escape·failure)이 낸다
  const finish=()=>{if(endingVideo.element!==v)return;endingVideoDone();$('endingSkip')?.remove();}; // 마지막 장면(검은 화면)은 뒤에 남긴다
  const fail=()=>{if(endingVideo.element!==v)return;endingVideoDone();$('endingSkip')?.remove();v.remove();};
  v.onended=finish;v.onerror=fail;
  v.ontimeupdate=()=>{if(v.currentTime>.1&&!v.dataset.checked){v.dataset.checked='1';console.log('ABYSS_UI_CHECK: ENDING_VIDEO_PLAYING '+kind+' '+v.videoWidth+'x'+v.videoHeight);}};
  const skip=document.createElement('button');
  skip.id='endingSkip';skip.innerHTML='<kbd>SPACE</kbd> 건너뛰기';
  skip.onclick=()=>{v.pause();if(Number.isFinite(v.duration))v.currentTime=Math.max(0,v.duration-.05);finish();};
  $('viewport').prepend(v);$('viewport').append(skip);
  document.body.classList.add('ending-playing');
  v.play().catch(fail);
  // 멈춘 채로 남지 않도록: 2초 안에 시작하지 못했거나 12초가 지나면 결과 화면으로 넘어간다
  endingVideo.timer=setTimeout(()=>{
    if(v.currentTime===0){fail();return;}
    endingVideo.timer=setTimeout(finish,10000);
  },2000);
}
addEventListener('keydown',e=>{
  if(!document.body.classList.contains('ending-playing')||e.key===undefined)return;
  if(e.key===' '||e.key==='Enter'||e.key==='Escape'){e.preventDefault();e.stopImmediatePropagation();$('endingSkip')?.click();}
},true);
const renderWithoutVideo=render;
render=()=>{renderWithoutVideo();updateEndingVideo();};
// AI 끝
