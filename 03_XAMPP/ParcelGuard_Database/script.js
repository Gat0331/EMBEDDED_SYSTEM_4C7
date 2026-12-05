'use strict';
const PG_API_BASE=(location.hostname==='192.168.4.1')?'http://192.168.4.2/ParcelGuard_Database/':'./';
const PG_TOKEN_KEY='parcelguard_session_token';
const pgNativeFetch=window.fetch.bind(window);
window.fetch=function(input,options={}){
 const rawUrl=typeof input==='string'?input:(input&&input.url?input.url:'');
 let pathname='';
 try{pathname=new URL(rawUrl,location.href).pathname.split('/').pop();}catch(e){}
 const protectedEndpoint=/^(api_box|api_command|api_history|api_test_session|api_wifi|export|export_testing)\.php$/i.test(pathname);
 if(protectedEndpoint){
  const sourceHeaders=(typeof Request!=='undefined'&&input instanceof Request)?input.headers:{};
  const headers=new Headers(sourceHeaders);
  new Headers(options.headers||{}).forEach((v,k)=>headers.set(k,v));
  const token=localStorage.getItem(PG_TOKEN_KEY);
  if(token)headers.set('Authorization','Bearer '+token);
  options={...options,headers};
 }
 return pgNativeFetch(input,options);
};
const $=id=>document.getElementById(id),put=(id,v)=>{$(id).textContent=v;};
const pill=(id,v,t='muted')=>{put(id,v);$(id).className='pill '+t+'-pill';};
let busy=false,pending=false,state={},confirmedPIN='',generation=0,wakeUntil=0,lastDatabaseMeta={ok:false,message:'Waiting for first database sync.'};
const on=v=>v?'ON':'OFF', online=v=>v?'Online':'Error';
function clock(){const d=new Date();put('current-date',d.toLocaleDateString('en-PH',{timeZone:'Asia/Manila'}));put('current-time',d.toLocaleTimeString('en-PH',{timeZone:'Asia/Manila'}));}clock();setInterval(clock,1000);
$('theme-button').onclick=()=>put('theme-button',document.body.classList.toggle('light')?'Dark mode':'Light mode');
function render(s){state=s;put('esp-status',s.esp_reachable===true?'Connected':'Unreachable');put('db-status',s.database?.ok?'Connected':s.database?'Error':'Unknown');put('db-last',s.database?.last_saved||'—');put('db-note',s.database?.message||'Keep this dashboard open for automatic 3-minute logging.');const live=s.online===true&&!s.sleeping,t=live?s.telemetry:null;
 pill('connection-pill',live?'Nano online':s.sleeping?'Nano sleeping':'Nano offline',live?'green':s.sleeping?'amber':'muted');
 $('connection-notice').hidden=live;put('connection-notice',s.sleeping?'Nano asleep. Use WAKE to restore monitoring.':'No fresh readings. Check Nano power and UART.');
 if(wakeUntil){if(live){put('mode-message','Wake confirmed: live Nano readings received.');wakeUntil=0;}else if(Date.now()>wakeUntil){put('mode-message','Wake not confirmed. Check BC547 and UART.');wakeUntil=0;}}
 put('mode-reading',s.sleeping?'SLEEP':t?(t.mode===1?'MAINTENANCE':'AUTO'):'Unknown');
 const p=t?.box===2?'OCCUPIED':t?.box===1?'AVAILABLE':'Unknown';put('presence-title',p);pill('presence-pill',p,t?.box===2?'amber':t?.box===1?'green':'muted');
 put('presence-copy',t?.box===2?'IR or weight sensor detects a parcel.':t?.box===1?'Beam clear and weight below empty threshold.':'No confirmed occupancy.');
 const w=t?.grams??null;put('weight-reading',w===null?'—':(w/1000).toFixed(3));$('weight-progress').value=w===null?0:Math.max(0,w/1000);put('weight-detail',w===null?'Weight unavailable':`${w.toFixed(1)} g · ${t.cal?'Reference calibrated':'Estimated; calibration required'}`);
 put('door-reading',t?(t.door?'Closed':'Open'):'Unknown');put('lock-reading',t?(t.lock?'Energized':'OFF'):'Unknown');put('lock-detail','Electrical driver state, not bolt feedback');
 put('ir-reading',t?(t.ir?'Detected':'Clear'):'Unknown');put('rfid-reading',t?online(t.rfid):'Unknown');put('rfid-detail',t?`${t.cards}/2 master cards saved`:'No current reader status');put('keypad-reading',t?online(t.keypad):'Unknown');put('keypad-detail',t?.alarm?'Alarm active · scan owner RFID':'4 digits · # Enter · * Clear');
 put('last-update',live?`${Math.floor(s.age_ms/1000)}s ago`:'Not live');
 for(const id of ['tries','alarm','buzzer','green','red'])put(id,t?(id==='tries'?`${t.tries}/3`:on(t[id])):'—');
 put('lcd-status',t?(t.lcd?(t.lcdEnabled?'ON':'OFF'):'Error'):'—');put('hx-status',t?online(t.hx):'—');
 put('recommendation',!t?(s.sleeping?'Wake before accepting a delivery.':'Check the device connection.'):t.alarm?'Scan a saved owner RFID to clear the alarm.':!t.door?'Close the door.':!t.hx?'Check HX711 wiring.':!t.zero?'Keep platform empty during startup zero.':!t.cal?'Calibrate with a known weight for accurate measurements.':t.box===2?'Retrieve the parcel when convenient.':'Monitor parcel status.');
 $('maintenance').hidden=!(t&&t.mode===1);const safe=!!t&&!t.alarm&&!t.lock&&!pending;
 document.querySelectorAll('[data-cmd]').forEach(b=>{const c=b.dataset.cmd;b.disabled=c==='WAKE'?pending||live:c==='SOLENOID_OFF'?pending||!live:!safe||((c==='MODE_SLEEP'||c==='MODE_MAINTENANCE'||c==='SOLENOID_TEST')&&!t.door)|| (c==='REGISTER'&&t.cards>=2);});
 $('delivery-fields').disabled=!safe;$('revoke-code').disabled=!safe;$('owner-pin-form').querySelector('button').disabled=!safe;$('cal-form').querySelector('button').disabled=!safe||!t?.zero||!t?.hx;
 pill('code-status',!t?'Unknown':t.riderActive?'Active code':'No active code',t?.riderActive?'green':'muted');
 if(!t||!t.riderActive){confirmedPIN='';$('created-code-wrap').hidden=true;}
 const list=$('activity-list');if(list){list.replaceChildren();for(const e of s.events||[]){let el=document.createElement('p');el.className='activity-item';el.textContent=e;list.append(el);}if(!list.childNodes.length)list.textContent='No recent events. Events reset when ESP32 restarts.';}
}
async function syncDatabase(){
 try{
  // This PHP endpoint reads current ESP32/Nano telemetry and inserts one AUTO sample
  // only when LOG_INTERVAL (180 seconds) has elapsed.
  const r=await fetch(PG_API_BASE+'api_box.php',{cache:'no-store'});
  if(!r.ok)throw Error('Database sync HTTP '+r.status);
  const meta=await r.json();
  lastDatabaseMeta=meta.database||{ok:false,message:'Database status missing from PHP response.'};
  if(meta.runtime)state.runtime=meta.runtime;
  if(state&&state.telemetry){state.database=lastDatabaseMeta;render(state);}
 }catch(err){
  lastDatabaseMeta={ok:false,message:'Live sensors may still be working; database sync failed: '+(err.message||'unknown error')};
  if(state&&state.telemetry){state.database=lastDatabaseMeta;render(state);}
  console.error('ParcelGuard database sync failed:',err);
 }
}
async function refresh(){
 if(busy||pending)return;
 busy=true;const g=generation;
 try{
  let d=null;
  // On the ESP32-hosted dashboard, read live telemetry directly from the ESP32 API.
  // This avoids making live sensor display depend on PHP cURL/MySQL availability.
  if(location.hostname==='192.168.4.1'){
   const liveResponse=await fetch('/api/box',{cache:'no-store',credentials:'same-origin'});
   if(!liveResponse.ok)throw Error('ESP32 API HTTP '+liveResponse.status);
   d=await liveResponse.json();
   d.esp_reachable=true;
   // Keep live display independent from database logging; attach the latest DB sync result.
   d.database=lastDatabaseMeta;
   d.esp_reachable=true;
  }else{
   const r=await fetch(PG_API_BASE+'api_box.php',{cache:'no-store'});
   if(!r.ok)throw Error('PHP API HTTP '+r.status);
   d=await r.json();
  }
  if(g===generation&&!pending)render(d);
 }catch(err){
  if(g===generation&&!pending){
   render({online:false,sleeping:false,esp_reachable:false,events:[],database:{ok:false,message:err.message||'Unable to read ESP32 live telemetry.'}});
   console.error('ParcelGuard live sensor refresh failed:',err);
  }
 }finally{busy=false;}
}
async function cmd(c,where='mode-message',pin=''){if(pending)return;if(['MODE_SLEEP','SOLENOID_TEST','REGISTER'].includes(c)&&!confirm(c==='MODE_SLEEP'?'Sleep pauses local access. Continue?':c==='REGISTER'?'Enroll a card only while the owner is present. Continue?':'Energize the solenoid for up to five seconds?'))return;
 if(pin){confirmedPIN="";$("created-code-wrap").hidden=true;}generation++;pending=true;render(state);try{const r=await fetch(PG_API_BASE+'api_command.php',{method:'POST',headers:{'Content-Type':'text/plain','X-ParcelGuard':'1'},body:c});const d=await r.json();put(where,d.message);if(c==='WAKE'&&r.status===202)wakeUntil=Date.now()+12000;if(r.status===200&&pin){confirmedPIN=pin;put('created-code',pin);$('created-code-wrap').hidden=false;put(where,'Saved on Nano. Share this PIN with your rider.');}else if(c==='REVOKE_PIN'&&r.ok){confirmedPIN='';$('created-code-wrap').hidden=true;}else if(pin&&!r.ok){confirmedPIN='';$('created-code-wrap').hidden=true;}}catch{put(where,'Request failed. Change not confirmed.');if(pin){confirmedPIN='';$('created-code-wrap').hidden=true;}}finally{pending=false;refresh();}}
 document.querySelectorAll('[data-cmd]').forEach(b=>b.onclick=()=>cmd(b.dataset.cmd));$('refresh-button').onclick=refresh;
 $('generate-code').onclick=()=>{const a=new Uint32Array(1);do{crypto.getRandomValues(a);}while(a[0]>=4294960000);$('delivery-code').value=String(a[0]%10000).padStart(4,'0');};
 $('delivery-form').onsubmit=e=>{e.preventDefault();const p=$('delivery-code').value;if(/^\d{4}$/.test(p))cmd('SET_DELIVERY_PIN,'+p,'delivery-message',p);};
 $('owner-pin-form').onsubmit=e=>{e.preventDefault();const p=$('owner-pin').value;if(/^\d{4}$/.test(p)&&confirm('Change permanent owner PIN?')){cmd('SET_OWNER_PIN,'+p,'delivery-message');$('owner-pin').value='';}};
 $('revoke-code').onclick=()=>cmd('REVOKE_PIN','delivery-message');$('copy-code').onclick=()=>{if(confirmedPIN)window.prompt('Copy for rider:',`ParcelGuard delivery PIN: ${confirmedPIN}. Enter the four digits followed by #.`);};
 $('cal-form').onsubmit=e=>{e.preventDefault();if(confirm('Is the known reference weight on the platform?'))cmd('CAL,'+$('cal-weight').value);};
 function addRow(body,values){const tr=document.createElement('tr');for(const value of values){const td=document.createElement('td');td.textContent=value??'—';tr.append(td);}body.append(tr);}
async function history(){
 try{
  const r=await fetch(PG_API_BASE+'api_history.php',{cache:'no-store'});if(!r.ok){let detail='HTTP '+r.status;try{const e=await r.json();if(e.message)detail+=' — '+e.message;}catch(_){}throw Error(detail);}
  const d=await r.json();
  const body=$('box-history-body');
  const readings=d.readings||[];
  if(body){
   body.replaceChildren();
   for(const x of readings){
    addRow(body,[
     x.recorded_at||'—',
     x.weight_sensor||((x.grams===null||x.grams===undefined)?'Weight unavailable':(Number(x.grams)/1000).toFixed(3)+' kg / 5 kg'),
     x.ir||'Unknown',x.door_closed||'Unknown',x.box||'Unknown',x.lock_on||'Unknown',
     x.rfid||'Unknown',x.hx||'Unknown',x.keypad||'Unknown',x.lcd||'Unknown',
     x.green||'Unknown',x.red||'Unknown',x.buzzer||'Unknown',x.alarm||'Unknown'
    ]);
   }
   if(!readings.length)addRow(body,['No sensor readings saved yet.']);
  }
  put('box-history-note',`${readings.length} latest sensor records · Source: MySQL sensor_logs`);
  const tb=$('testing-session-body');if(tb){tb.replaceChildren();for(const x of d.testing_sessions||[])addRow(tb,[x.id,x.started_at,x.ended_at||'In progress',fmtDuration(Number(x.verified_seconds||0)),x.status]);if(!tb.childNodes.length)addRow(tb,['No testing sessions yet']);}
 }catch(err){const body=$('box-history-body');if(body){body.replaceChildren();addRow(body,['Could not load sensor_logs: '+(err.message||'request failed')]);}put('box-history-note','Check login session, API access and MySQL.');console.error('ParcelGuard history error:',err);}
}
if($('history-refresh'))$('history-refresh').onclick=history;
render({});refresh();syncDatabase();history();setInterval(refresh,1000);setInterval(syncDatabase,15000);setInterval(history,15000);

async function wifiStatus(){if(pending)return;try{const r=await fetch(PG_API_BASE+'api_wifi.php',{cache:'no-store'});if(!r.ok)throw Error();const w=await r.json();put('ap-ip',w.ap_connected?w.ap_ip:'Unavailable');put('sta-ip',w.sta_connected?w.sta_ip:'Not connected');}catch{put('ap-ip','Unknown');put('sta-ip','Unknown');}}
async function wifiStatus(){
 try{
  const url=location.hostname==='192.168.4.1'?'/api/wifi':PG_API_BASE+'api_wifi.php';
  const r=await fetch(url,{cache:'no-store'});if(!r.ok)throw Error('Wi-Fi API HTTP '+r.status);
  const w=await r.json();
  if($('ap-ip'))put('ap-ip',w.ap_connected?w.ap_ip:'Unavailable');
  if($('sta-ip'))put('sta-ip',w.sta_connected?w.sta_ip:'Not connected');
 }catch(e){if($('ap-ip'))put('ap-ip','Unknown');if($('sta-ip'))put('sta-ip','Unknown');console.error('Wi-Fi status:',e);}
}
wifiStatus();setInterval(wifiStatus,15000);


// 36-hour test tracking: the PHP server credits only verified live Nano intervals.
function fmtDuration(total){total=Math.max(0,Math.floor(total||0));const h=Math.floor(total/3600),m=Math.floor((total%3600)/60),s=total%60;return [h,m,s].map(v=>String(v).padStart(2,'0')).join(':');}
async function refreshTesting(){try{const r=await fetch(PG_API_BASE+'api_test_session.php',{cache:'no-store'});if(!r.ok)throw Error('Runtime status unavailable');const d=await r.json();const total=Number(d.total_verified_seconds||0),active=d.session_active===true;
 put('runtime-hours',(total/3600).toFixed(3)+' h');put('runtime-clock',fmtDuration(total));put('runtime-remaining',fmtDuration(Math.max(0,129600-total)));$('runtime-progress').value=Math.min(36,total/3600);
 const ss=d.active_session;put('session-clock',fmtDuration(Number(ss?.verified_seconds||0)));
 if(!active){pill('test-session-status','Not recording','muted');put('runtime-note','Start a session only when the Nano is online. Time is accumulated only from verified live AUTO or MAINTENANCE heartbeats. SLEEP, offline periods, and monitoring gaps are not counted.');}
 else if(d.monitoring){pill('test-session-status','Recording verified time','green');put('runtime-note','Active session. The Nano is currently online. Verified time is being accumulated; sensor snapshots are saved every 3 minutes in AUTO mode. Keep this dashboard and PC running.');}
 else{pill('test-session-status','Session paused','amber');put('runtime-note','The session remains open, but no time is credited without recent live Nano heartbeats. Reconnect the device and keep this dashboard open to resume verified counting.');}
 $('test-start').disabled=active;$('test-stop').disabled=!active;
 }catch(e){pill('test-session-status','Database unavailable','danger');put('runtime-note','Cannot read runtime totals. Check MySQL and import upgrade_v4_to_v5.sql.');}}
async function testSession(action){const btn=action==='start'?'test-start':'test-stop';$(btn).disabled=true;try{const body=new URLSearchParams({action});const r=await fetch(PG_API_BASE+'api_test_session.php',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});const d=await r.json();put('runtime-note',d.message||'Request completed.');if(!r.ok)throw Error(d.message||'Request failed');await refreshTesting();await history();}catch(e){put('runtime-note',e.message||'Testing session request failed.');await refreshTesting();}}
$('test-start')?.addEventListener('click',()=>{if(confirm('Start a new testing session? Only verified live Nano operating time will count.'))testSession('start');});
$('test-stop')?.addEventListener('click',()=>{if(confirm('Stop this testing session and save its verified duration?'))testSession('stop');});
$('testing-refresh')?.addEventListener('click',()=>{refreshTesting();history();});
refreshTesting();setInterval(refreshTesting,5000);

// Authentication layer added in V6.3.0. Existing dashboard and sensor logic is preserved.
const authView=$('auth-view'), dashboardView=$('dashboard-view');
const loginPanel=$('auth-login-panel'), registerPanel=$('auth-register-panel');
const authMessage=$('auth-message');
function authNotice(message,type=''){authMessage.textContent=message||'';authMessage.className='auth-message'+(type?' '+type:'');}
function showAuthPanel(which){
 const registering=which==='register';
 loginPanel.hidden=registering;registerPanel.hidden=!registering;
 $('auth-title').textContent=registering?'Create your account.':'Welcome to ParcelGuard.';
 authNotice('');
}
function showDashboard(user){
 authView.hidden=true;dashboardView.hidden=false;
 if(user&&user.name)put('owner-greeting',`Welcome, ${user.name}. Live monitoring and access management.`);
 refresh();history();wifiStatus();refreshTesting();
}
async function authCall(action,payload=null,token=''){
 const options={method:payload?'POST':'GET',cache:'no-store',headers:{}};
 if(payload){options.headers['Content-Type']='application/json';options.body=JSON.stringify(payload);}
 if(token)options.headers.Authorization='Bearer '+token;
 const response=await pgNativeFetch(PG_API_BASE+'auth.php?action='+encodeURIComponent(action),options);
 const data=await response.json().catch(()=>({message:'Invalid server response.'}));
 if(!response.ok)throw new Error(data.message||`Authentication failed (${response.status}).`);
 return data;
}
$('show-register').addEventListener('click',()=>showAuthPanel('register'));
$('show-login').addEventListener('click',()=>showAuthPanel('login'));
$('login-form').addEventListener('submit',async ev=>{
 ev.preventDefault();const form=ev.currentTarget,button=form.querySelector('button[type="submit"]');
 button.disabled=true;authNotice('Signing in...');
 try{
  const data=await authCall('login',{
   login:form.elements.login.value.trim(),
   password:form.elements.password.value
  });
  localStorage.setItem(PG_TOKEN_KEY,data.token);
  authNotice('Login successful.','success');
  showDashboard(data.user);
 }catch(error){authNotice(error.message||'Unable to log in.','error');}
 finally{button.disabled=false;}
});
$('register-form').addEventListener('submit',async ev=>{
 ev.preventDefault();const form=ev.currentTarget,button=form.querySelector('button[type="submit"]');
 const password=form.elements.password.value,confirm=form.elements.confirm_password.value;
 if(password!==confirm){authNotice('Password and Confirm Password do not match.','error');return;}
 button.disabled=true;authNotice('Creating your account...');
 try{
  const data=await authCall('register',{
   name:form.elements.name.value.trim(),
   surname:form.elements.surname.value.trim(),
   email:form.elements.email.value.trim(),
   username:form.elements.username.value.trim(),
   password,
   confirm_password:confirm
  });
  form.reset();showAuthPanel('login');
  $('login-form').elements.login.value=data.username||'';
  authNotice(data.message||'Registration successful. You can now log in.','success');
 }catch(error){authNotice(error.message||'Unable to register.','error');}
 finally{button.disabled=false;}
});
$('logout-button').addEventListener('click',async()=>{
 const token=localStorage.getItem(PG_TOKEN_KEY)||'';
 try{await authCall('logout',{},token);}catch(e){}
 localStorage.removeItem(PG_TOKEN_KEY);
 dashboardView.hidden=true;authView.hidden=false;
 $('login-form').reset();showAuthPanel('login');authNotice('You have been logged out.','success');
});
(async function authBootstrap(){
 const token=localStorage.getItem(PG_TOKEN_KEY);
 if(!token){authView.hidden=false;dashboardView.hidden=true;return;}
 try{
  const data=await authCall('me',null,token);
  showDashboard(data.user);
 }catch(error){
  localStorage.removeItem(PG_TOKEN_KEY);
  authView.hidden=false;dashboardView.hidden=true;
  authNotice('Your session expired. Please log in again.','error');
 }
})();
document.querySelectorAll('a[href="export.php"],a[href="export_testing.php"]').forEach(link=>{
 link.addEventListener('click',async ev=>{
  ev.preventDefault();
  try{
   const response=await fetch(link.getAttribute('href'),{cache:'no-store'});
   if(!response.ok)throw new Error('Export failed. Please sign in again.');
   const blob=await response.blob(),url=URL.createObjectURL(blob),a=document.createElement('a');
   a.href=url;a.download=link.getAttribute('href').includes('testing')?'parcelguard_testing_sessions.csv':'parcelguard_sensor_logs.csv';
   document.body.appendChild(a);a.click();a.remove();URL.revokeObjectURL(url);
  }catch(error){authNotice(error.message||'Unable to download export.','error');}
 });
});

