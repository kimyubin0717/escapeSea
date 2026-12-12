// AI 시작
'use strict';
// 역할 — 음량과 시점 설정 슬라이더의 포인터 드래그를 처리한다.
function bindSettingsRange(matches, applyValue, cancelOnBlur=false) {
  let drag=null;
  function update(event) {
    const input=drag.input;
    const {left,width}=input.getBoundingClientRect();
    const min=Number(input.min),max=Number(input.max);
    const ratio=Math.max(0,Math.min(1,(event.clientX-left)/width));
    const value=Math.round(min+(max-min)*ratio);
    input.value=value;
    applyValue(input,value);
  }
  document.addEventListener('pointerdown',event=>{
    const input=event.target;
    if(!matches(input))return;
    event.preventDefault();
    input.focus();
    drag={input,pointer:event.pointerId};
    input.setPointerCapture(event.pointerId);
    update(event);
  });
  document.addEventListener('pointermove',event=>{
    if(drag&&drag.pointer===event.pointerId)update(event);
  });
  document.addEventListener('pointerup',event=>{
    if(!drag||drag.pointer!==event.pointerId)return;
    update(event);
    const {input}=drag;
    drag=null;
    if(input.hasPointerCapture(event.pointerId))input.releasePointerCapture(event.pointerId);
  });
  const cancel=()=>{drag=null;};
  document.addEventListener('pointercancel',cancel);
  if(cancelOnBlur)window.addEventListener('blur',cancel);
}
// AI 끝
