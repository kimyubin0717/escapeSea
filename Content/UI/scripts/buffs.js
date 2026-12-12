// AI 시작
// 역할 — 버프와 상태이상의 효과 및 남은 시간을 표시한다.
'use strict';
// 상태이상·버프 아이콘(왼쪽 하단). 게임 버프 아이콘처럼 그림 타일 + 남은 시간 원형 표시 + 초 단위 숫자.
// 그림은 모두 이 파일의 SVG로 그려 해상도와 무관하게 선명하다. state: condition(1~4)·conditionWarning·
// conditionRemaining·conditionDuration·fins(오리발 남은 초).
const BUFF_ICONS={
  // 1 암전: 꺼져 가는 손전등과 눈을 가린 어둠
  darkness:`<circle cx="32" cy="32" r="21" fill="#0b0f14" stroke="#5d6b7c" stroke-width="2"/><path d="M14 32c6-9 12-13 18-13s12 4 18 13c-6 9-12 13-18 13S20 41 14 32z" fill="#1c2633" stroke="#9fb1c4" stroke-width="2.4"/><circle cx="32" cy="32" r="6" fill="#9fb1c4"/><circle cx="34" cy="30" r="2" fill="#e8f1ff"/><path d="M15 49 49 15" stroke="#e45b4f" stroke-width="4.5" stroke-linecap="round"/><path d="M15 49 49 15" stroke="#ffb0a6" stroke-width="1.4" stroke-linecap="round"/>`,
  // 2 심해 공포증: 소용돌이와 반대로 꺾인 화살표
  panic:`<path d="M32 32m0-3a3 3 0 1 1-3 3c0-6 5-10 10-9 7 1 10 8 8 14-3 8-12 11-19 8-9-4-12-14-8-22 4-9 15-13 24-9" fill="none" stroke="#b78cff" stroke-width="3.4" stroke-linecap="round"/><path d="M50 12l1 9-9-1" fill="none" stroke="#f0e2ff" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/><path d="M13 50l-1-9 9 1" fill="none" stroke="#f0e2ff" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>`,
  // 3 과호흡: 부풀어 오른 폐와 새어 나가는 기포
  breath:`<path d="M30 14v14c-3-2-6-3-9-2-7 3-10 14-8 22 1 5 5 6 9 4 4-2 8-6 8-12V28" fill="#7a2c2c" stroke="#ff8a7a" stroke-width="2.4" stroke-linejoin="round"/><path d="M34 14v14c3-2 6-3 9-2 7 3 10 14 8 22-1 5-5 6-9 4-4-2-8-6-8-12V28" fill="#7a2c2c" stroke="#ff8a7a" stroke-width="2.4" stroke-linejoin="round"/><path d="M32 10v14" stroke="#ffd2c8" stroke-width="3" stroke-linecap="round"/><circle cx="48" cy="12" r="3.2" fill="none" stroke="#bfe9ff" stroke-width="1.8"/><circle cx="54" cy="21" r="2.2" fill="none" stroke="#bfe9ff" stroke-width="1.6"/><circle cx="44" cy="5" r="1.8" fill="none" stroke="#bfe9ff" stroke-width="1.4"/>`,
  // 4 저수온: 얼음 결정과 내려간 온도계
  cold:`<g stroke="#bfe9ff" stroke-width="3" stroke-linecap="round"><path d="M26 10v44M8 32h36M13 19l26 26M39 19 13 45"/><path d="M21 13l5 4 5-4M21 51l5-4 5 4M11 27l4 5-4 5M41 27l-4 5 4 5"/></g><rect x="47" y="12" width="7" height="30" rx="3.5" fill="#0f2a3a" stroke="#e8f6ff" stroke-width="2"/><circle cx="50.5" cy="47" r="6" fill="#5ab8ff" stroke="#e8f6ff" stroke-width="2"/><rect x="49" y="32" width="3" height="12" fill="#5ab8ff"/>`,
  // 버프 · 오리발: 물갈퀴와 위로 가속 화살표
  fins:`<path d="M20 52c-4-10-4-22 2-32 2-3 6-3 8 0 4 7 6 15 6 24 0 5-2 8-6 9-4 1-8 1-10-1z" fill="#1f6f6a" stroke="#8ff0d8" stroke-width="2.4" stroke-linejoin="round"/><path d="M22 24c2 8 3 17 2 27M28 22c2 9 3 19 2 30" stroke="#8ff0d8" stroke-width="1.4" opacity=".7"/><path d="M42 44V16M34 24l8-9 8 9" fill="none" stroke="#f4ffd6" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"/>`
};
function buffTile(kind,name,effect,remaining,duration,debuff,warning){
  const left=Math.max(0,remaining||0),ratio=duration>0?Math.min(1,left/duration):0;
  return `<div class="buff ${debuff?'debuff':'boon'} ${warning?'pending':''}" data-buff="${kind}" style="--left:${(ratio*360).toFixed(1)}deg">`+
    `<div class="buff-face"><svg viewBox="0 0 64 64" aria-hidden="true">${BUFF_ICONS[kind]}</svg><i class="buff-sweep"></i>`+
    `<b>${warning?'!':Math.ceil(left)}</b></div><span class="buff-name">${name}</span><span class="buff-tip">${effect}</span></div>`;
}
function buffTray(s){
  const tiles=[];
  if(s.condition){
    const info=[null,['darkness','암전','시야가 어두워짐 · 손전등으로 확인'],['panic','심해 공포증','이동 방향 반전'],['breath','과호흡','산소 소모 증가'],['cold','저수온','이동속도 감소']][s.condition];
    if(info)tiles.push(buffTile(info[0],info[1],s.conditionWarning?`곧 발생 · ${Math.ceil(s.conditionRemaining||0)}초 후`:info[2],s.conditionRemaining,s.conditionDuration||15,true,!!s.conditionWarning));
  }
  if((s.fins||0)>0)tiles.push(buffTile('fins','오리발','수영 속도 +50%',s.fins,60,false,false));
  return tiles.length?`<div class="buff-tray" role="status" aria-label="상태 효과">${tiles.join('')}</div>`:'';
}
// AI 끝
