'use strict';
// Launch the bounded engine review and click its actual CEF menu button once.
const fs=require('node:fs'),path=require('node:path'),{spawn}=require('node:child_process');
const [label,...flags]=process.argv.slice(2);if(!/^[A-Za-z0-9_-]+$/.test(label||''))throw Error('Expected result label');
const root=path.resolve(__dirname,'../..');
const dir=flags.includes('--package')?path.join(process.env.USERPROFILE,'MamaCityBlender/PackageReview',label,'Saved/Automation/Review/ServiceHubReview'):path.join(root,'Saved/Automation/Review/ServiceHubReview');
const begun=Date.now();let clicked=false,done=false;
const child=spawn('python',['Tools/run_review.py','repairsense',label,'--servicehub','--cef-debug',...flags],{cwd:root,stdio:'inherit',windowsHide:true});
child.on('exit',code=>{done=true;if(!clicked)console.error('CEF probe did not click the button');process.exitCode=code||(!clicked?1:0)});
function evaluate(url,expression){return new Promise((resolve,reject)=>{const socket=new WebSocket(url),timeout=setTimeout(()=>{socket.close();reject(Error('CDP timeout'))},2000);socket.onopen=()=>socket.send(JSON.stringify({id:1,method:'Runtime.evaluate',params:{expression,returnByValue:true}}));socket.onmessage=e=>{const r=JSON.parse(e.data);if(r.id===1){clearTimeout(timeout);socket.close();resolve(r.result?.result?.value)}};socket.onerror=()=>{clearTimeout(timeout);reject(Error('CDP unavailable'))}})}
(async()=>{while(!done&&!clicked){await new Promise(r=>setTimeout(r,500));try{const marker=path.join(dir,'cef-wait.txt');if(!fs.existsSync(marker)||fs.statSync(marker).mtimeMs<begun)continue;const targets=await(await fetch('http://127.0.0.1:9333/json')).json();for(const t of targets.filter(t=>t.url.includes('runtime=1')&&t.webSocketDebuggerUrl)){clicked=await evaluate(t.webSocketDebuggerUrl,`(()=>{const p=document.getElementById('abyss-admin'),b=p&&p.querySelector('[data-admin="refill"]');if(!p||p.hidden||!b)return false;b.click();return true})()`);if(clicked){console.log('CEF_BUTTON_CLICKED: visible F8 refill');break}}}catch{}}})();
