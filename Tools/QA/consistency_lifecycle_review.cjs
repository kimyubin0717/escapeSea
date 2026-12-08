// [AI: ChatGPT] 시작 - 정상 UI 브리지의 맵 재시작·리소스 반복 검수
'use strict';
const fs=require('node:fs'),path=require('node:path'),{spawn}=require('node:child_process');
const root=path.resolve(__dirname,'../..'),label=process.argv[2]||'consistency1203-lifecycle';
if(!/^[a-zA-Z0-9_-]+$/.test(label))throw Error('Invalid label');
const folder=path.join(root,'Saved/Automation/Review/Consistency20261203');
const child=spawn('python',['Tools/run_review.py','manual',label,'--cef-debug','--held-input','--fhd','--fps144','--lifecycle'],{cwd:root,windowsHide:true,stdio:'inherit'});
let done=false;child.on('exit',()=>done=true);const observations=[];
const pause=ms=>new Promise(r=>setTimeout(r,ms));
function request(url,method,params={}){return new Promise((resolve,reject)=>{const s=new WebSocket(url),timer=setTimeout(()=>{s.close();reject(Error('CDP timeout'))},4000);s.onopen=()=>s.send(JSON.stringify({id:1,method,params}));s.onmessage=e=>{const r=JSON.parse(e.data);if(r.id!==1)return;clearTimeout(timer);s.close();r.error?reject(Error(JSON.stringify(r.error))):resolve(r.result)};s.onerror=()=>{clearTimeout(timer);reject(Error('CDP connection'))}})}
async function evaluate(t,expression){const r=await request(t.webSocketDebuggerUrl,'Runtime.evaluate',{expression,returnByValue:true});if(r.exceptionDetails)throw Error('JS evaluation failed');return r.result?.value}
async function ready(previousId){const deadline=Date.now()+50000;while(Date.now()<deadline&&!done){try{const ts=await(await fetch('http://127.0.0.1:9333/json')).json();for(const t of ts.filter(t=>t.url.includes('runtime=1')&&t.webSocketDebuggerUrl&&t.id!==previousId)){const r=await evaluate(t,'typeof state!=="undefined"&&typeof menuAction==="function" ? {menu:state.menu,ended:state.ended,elapsed:state.elapsed,oxygen:state.oxygen,health:state.health}:null');if(r&&Number.isFinite(r.elapsed))return t;}}catch{}await pause(500)}throw Error('No fresh connected UI target')}
(async()=>{let t=await ready();observations.push({step:'initial menu',target:t.id,state:await evaluate(t,'({...state,drone:undefined,saves:undefined,journal:undefined})')});await evaluate(t,'menuAction("new")');
for(let cycle=0;cycle<3;cycle++){
 await pause(16000);t=await ready();const state=await evaluate(t,'({menu:state.menu,ended:state.ended,elapsed:state.elapsed,health:state.health,oxygen:state.oxygen,repaired:state.repaired,escapePhase:state.escapePhase})');observations.push({cycle,target:t.id,state,time:Date.now()});console.log('LIFECYCLE_SAMPLE',cycle,JSON.stringify(state));
 if(state.menu||state.ended||!Number.isFinite(state.elapsed))throw Error('Natural run did not reach active play');
 if(cycle<2){await evaluate(t,'menuAction("menu")');await pause(600);await evaluate(t,'menuAction("new")');t=await ready(t.id);}
}
await evaluate(t,'menuAction("quit")');fs.writeFileSync(path.join(folder,'lifecycle-driver.json'),JSON.stringify({status:'completed',route:'real UI bridge new -> playing -> pause -> new/OpenLevel twice -> quit; no admin or injected game state',observations},null,2));
})().catch(async e=>{fs.writeFileSync(path.join(folder,'lifecycle-driver.json'),JSON.stringify({status:'failed',error:String(e),observations},null,2));console.error(e);process.exitCode=1;try{const t=await ready();await evaluate(t,'menuAction("quit")')}catch{}});
// [AI] 끝
