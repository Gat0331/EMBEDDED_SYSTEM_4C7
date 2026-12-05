#pragma once
#include <Arduino.h>
const char INDEX_ASSET[] PROGMEM = R"PGHTML(<!DOCTYPE html>

<html lang="en">
<head>
<meta charset="utf-8"/><meta content="width=device-width, initial-scale=1" name="viewport"/>
<meta content="#09130f" name="theme-color"/><meta content="Owner access and monitoring for one smart parcel receiving box." name="description"/>
<title>ParcelGuard · Your parcel box</title>
<link href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Crect width='64' height='64' rx='16' fill='%2310231b'/%3E%3Cpath d='m14 21 18-8 18 8v22l-18 8-18-8V21Zm0 0 18 8 18-8M32 29v22' fill='none' stroke='%23a3e5b0' stroke-width='3'/%3E%3C/svg%3E" rel="icon"/><link href="style.css" rel="stylesheet"/>
<script data-cfasync="false" defer="" src="script.js?v=9"></script>
</head>
<body>
<svg aria-hidden="true" class="svg-defs" xmlns="http://www.w3.org/2000/svg"><defs>
<symbol id="i-box" viewbox="0 0 24 24"><path d="m3 7 9-4 9 4v10l-9 4-9-4V7Zm0 0 9 4 9-4M12 11v10M7.5 5l9 4"></path></symbol>
<symbol id="i-lock" viewbox="0 0 24 24"><rect height="11" rx="2" width="14" x="5" y="10"></rect><path d="M8 10V7a4 4 0 0 1 8 0v3M12 14v3"></path></symbol>
<symbol id="i-door" viewbox="0 0 24 24"><path d="M4 21h16M6 21V3h12v18M14 12h1"></path></symbol>
<symbol id="i-weight" viewbox="0 0 24 24"><path d="M5 8h14l2 13H3L5 8Z"></path><circle cx="12" cy="5" r="3"></circle></symbol>
<symbol id="i-beam" viewbox="0 0 24 24"><path d="M3 7h4v10H3zM17 7h4v10h-4zM9 12h2m2 0h2M11 4l2 3m-2 10 2 3"></path></symbol>
<symbol id="i-card" viewbox="0 0 24 24"><rect height="14" rx="2" width="18" x="3" y="5"></rect><path d="M6 10h3v4H6zM14 9a4 4 0 0 1 0 6m3-8a7 7 0 0 1 0 10"></path></symbol>
<symbol id="i-keypad" viewbox="0 0 24 24"><rect height="20" rx="2" width="14" x="5" y="2"></rect><path d="M8 6h8M8 10h1m2 0h1m3 0h1M8 14h1m2 0h1m3 0h1M8 18h1m2 0h1m3 0h1"></path></symbol>
<symbol id="i-screen" viewbox="0 0 24 24"><rect height="14" rx="2" width="20" x="2" y="4"></rect><path d="M8 22h8M12 18v4M6 9h5M6 13h12"></path></symbol>
<symbol id="i-check" viewbox="0 0 24 24"><path d="m5 12 4 4L19 6"></path></symbol>
</defs></svg>


<section class="auth-screen" id="auth-view" aria-labelledby="auth-title">
 <div class="auth-card">
  <div class="auth-brand"><span class="auth-brand-mark">PG</span><span>ParcelGuard<small>YOUR PARCEL BOX</small></span></div>
  <p class="eyebrow">OWNER ACCESS</p>
  <h1 id="auth-title">Welcome to ParcelGuard.</h1>
  <p class="auth-intro">Sign in to access your parcel box dashboard.</p>
  <div id="auth-login-panel">
   <form id="login-form" class="auth-form">
    <label>Username or email<input name="login" type="text" autocomplete="username" required maxlength="190" placeholder="Enter username or email"/></label>
    <label>Password<input name="password" type="password" autocomplete="current-password" required placeholder="Enter your password"/></label>
    <button class="primary auth-submit" type="submit">Log in</button>
   </form>
   <p class="auth-switch">Don't have an account? <button type="button" class="text-button" id="show-register">Register</button></p>
  </div>
  <div id="auth-register-panel" hidden>
   <form id="register-form" class="auth-form">
    <div class="auth-grid">
     <label>Name<input name="name" type="text" autocomplete="given-name" required maxlength="80" placeholder="First name"/></label>
     <label>Surname<input name="surname" type="text" autocomplete="family-name" required maxlength="80" placeholder="Last name"/></label>
    </div>
    <label>Email<input name="email" type="email" autocomplete="email" required maxlength="190" placeholder="name@example.com"/></label>
    <label>Username<input name="username" type="text" autocomplete="username" required minlength="3" maxlength="32" pattern="[A-Za-z0-9_.-]+" placeholder="Choose a username"/></label>
    <div class="auth-grid">
     <label>Password<input name="password" type="password" autocomplete="new-password" required minlength="8" placeholder="At least 8 characters"/></label>
     <label>Confirm password<input name="confirm_password" type="password" autocomplete="new-password" required minlength="8" placeholder="Re-enter password"/></label>
    </div>
    <button class="primary auth-submit" type="submit">Create account</button>
   </form>
   <p class="auth-switch">Already have an account? <button type="button" class="text-button" id="show-login">Log in</button></p>
  </div>
  <p class="auth-message" id="auth-message" role="status" aria-live="polite"></p>
 </div>
</section>

<div class="app-shell" id="dashboard-view" hidden>
<header class="topbar">
<a class="brand" href="#dashboard"><span class="brand-mark"><svg><use href="#i-box"></use></svg></span><span>ParcelGuard<small>YOUR PARCEL BOX</small></span></a>
<div class="topbar-actions"><span class="pill muted-pill" id="connection-pill">Waiting for device</span><button aria-label="Switch color theme" class="secondary small" id="theme-button" type="button">Light mode</button><button class="secondary small" id="logout-button" type="button">Log out</button></div>
</header>
<main>
<div class="welcome"><div><p class="eyebrow">PARCEL BOX DASHBOARD</p><h1>Your parcel box.</h1><p class="muted" id="owner-greeting">Live monitoring and access management.</p></div><div class="clock"><time id="current-date"></time><strong id="current-time"></strong></div></div>
<section class="panel" style="margin-bottom:20px"><h2>Connection and database</h2><div class="pg-status"><span>ESP32: <b id="esp-status">Checking...</b></span><span>AP IP: <b id="ap-ip">—</b></span><span>Router IP: <b id="sta-ip">—</b></span><span>MySQL: <b id="db-status">Checking...</b></span><span>Last stored: <b id="db-last">—</b></span></div><p class="field-help" id="db-note">Keep this dashboard open to collect automatic three-minute readings.</p></section><div class="notice" id="connection-notice" role="status">Waiting for live readings from Arduino Nano.</div>
<section class="panel runtime-panel" style="margin:20px 0"><div class="panel-heading"><div><p class="eyebrow">36-HOUR TESTING REQUIREMENT</p><h2>Verified device operating time</h2></div><span class="pill muted-pill" id="test-session-status">Not started</span></div>
<div class="runtime-total"><strong id="runtime-hours">0.000 h</strong><span> / 36.000 hours required</span></div>
<progress id="runtime-progress" max="36" value="0"></progress>
<div class="pg-status"><span>Verified total: <b id="runtime-clock">00:00:00</b></span><span>Remaining: <b id="runtime-remaining">36:00:00</b></span><span>Current session: <b id="session-clock">00:00:00</b></span></div>
<div class="pg-controls"><button class="primary" id="test-start" type="button">Start testing session</button><button class="secondary" id="test-stop" type="button" disabled>Stop testing session</button><a class="secondary small" href="export_testing.php">Export testing sessions CSV</a></div>
<p class="field-help" id="runtime-note">Start a session only when the Nano is online. Time is accumulated only from verified live AUTO or MAINTENANCE heartbeats. SLEEP, offline periods, and monitoring gaps are not counted.</p></section>
<section class="panel" style="margin-bottom:20px"><div class="panel-heading"><div><p class="eyebrow">SYSTEM CONTROL</p><h2 id="mode-reading">Waiting for Nano</h2></div></div><div class="pg-controls"><button data-cmd="MODE_AUTO">AUTO</button><button data-cmd="MODE_MAINTENANCE">MAINTENANCE</button><button data-cmd="MODE_SLEEP">SLEEP</button><button data-cmd="WAKE">WAKE</button></div><p class="field-help">AUTO monitors the box. Maintenance enables manual testing. Sleep pauses local access until hardware wake.</p><p id="mode-message"></p><p class="notice" id="recommendation">Waiting for readings.</p><div hidden="" id="maintenance"><h3>Maintenance controls</h3><div class="pg-controls"><button data-cmd="SENSOR_CHECK">Sensor check</button><button data-cmd="GREEN_ON">Green ON</button><button data-cmd="GREEN_OFF">Green OFF</button><button data-cmd="RED_ON">Red ON</button><button data-cmd="RED_OFF">Red OFF</button><button data-cmd="BUZZER_TEST">Test buzzer</button><button data-cmd="BUZZER_OFF">Buzzer OFF</button><button data-cmd="LCD_TEST">Test LCD</button><button data-cmd="LCD_ON">LCD ON</button><button data-cmd="LCD_OFF">LCD OFF</button><button data-cmd="SOLENOID_TEST">Test solenoid</button><button data-cmd="SOLENOID_OFF">Solenoid OFF</button><button data-cmd="REGISTER">Enroll RFID</button><button data-cmd="CANCEL_REGISTER">Cancel enrollment</button></div><form id="cal-form"><label for="cal-weight">Known reference weight (g)</label><input id="cal-weight" max="5000" min="1" required="" type="number" value="500"/><button class="secondary">Calibrate weight</button></form><p class="field-help">Start empty for auto-zero. Place the known weight before calibration. Enroll RFID only when the owner is present.</p></div></section><div class="overview-grid">
<section aria-labelledby="box-title" class="panel box-panel">
<div class="panel-heading"><div><p class="eyebrow">ONE CONNECTED BOX</p><h2 id="box-title">Parcel overview</h2></div><span class="pill muted-pill" id="presence-pill">Unknown</span></div>
<div class="box-overview">
<div class="box-summary"><span class="muted">Parcel status</span><h3 id="presence-title">Waiting for device</h3><p id="presence-copy">Connect the box to see its contents.</p><dl class="summary-list"><div><dt>Last reading</dt><dd id="last-update">Not received</dd></div></dl><p class="field-help" id="command-status">Green = available · Red = occupied.</p></div>
</div>
</section>
<section aria-labelledby="delivery-title" class="panel delivery-panel">
<div class="panel-heading"><div><p class="eyebrow">DELIVERY RIDER ACCESS</p><h2 id="delivery-title">Delivery PIN</h2></div><svg class="panel-icon"><use href="#i-keypad"></use></svg></div>
<p class="muted">Share a one-use code with your rider. They enter it on the parcel box keypad.</p>
<div class="code-status-row"><span class="pill muted-pill" id="code-status">No active code</span></div>
<p class="access-note" id="owner-access-notice">Owner access is protected by ESP32 login. Share only a confirmed rider PIN.</p>
<form id="delivery-form"><fieldset disabled="" id="delivery-fields">
<label for="delivery-code">Four-digit delivery PIN</label><input aria-describedby="delivery-message" autocomplete="off" class="code-input" id="delivery-code" inputmode="numeric" maxlength="4" pattern="[0-9]{4}" placeholder="0000"/>
<div class="inline-controls"><button class="secondary" id="generate-code" type="button">Generate PIN</button><button class="primary" type="submit">Save PIN</button></div>
</fieldset></form>
<div class="created-code" hidden="" id="created-code-wrap"><div><small>Share this code with your rider</small><strong id="created-code"></strong></div><button class="secondary small" id="copy-code" type="button">Copy</button></div>
<p class="form-message" id="delivery-message" role="status"></p>
<button class="text-button danger-text" disabled="" id="revoke-code" type="button">Revoke active code</button><hr/><h3>Change owner keypad PIN</h3><form id="owner-pin-form"><label for="owner-pin">New four-digit PIN</label><input id="owner-pin" inputmode="numeric" maxlength="4" pattern="[0-9]{4}" required="" type="password"/><button class="secondary" type="submit">Save owner PIN</button></form>
</section>
</div>
<section class="panel" style="margin-top:20px"><h2>Security and outputs</h2><div class="pg-status"><span>Attempts: <b id="tries">—</b></span><span>Alarm: <b id="alarm">—</b></span><span>Buzzer: <b id="buzzer">—</b></span><span>Green LED: <b id="green">—</b></span><span>Red LED: <b id="red">—</b></span><span>LCD: <b id="lcd-status">—</b></span><span>HX711: <b id="hx-status">—</b></span></div></section><div class="section-heading"><div><p class="eyebrow">INSIDE YOUR PARCEL BOX</p><h2>Components</h2></div><span class="section-meta">Arduino Nano + ESP32 · 5 kg capacity</span></div>
<section aria-label="Parcel box components" class="components-grid">
<article class="component panel"><div class="component-heading"><span class="component-icon"><svg><use href="#i-weight"></use></svg></span><span class="component-label">WEIGHT SENSOR</span></div><div class="component-reading"><strong id="weight-reading">—</strong><span>kg / 5 kg</span></div><progress aria-label="Parcel weight out of 5 kg" id="weight-progress" max="5" value="0"></progress><p id="weight-detail">Waiting for a calibrated reading</p></article>
<article class="component panel"><div class="component-heading"><span class="component-icon"><svg><use href="#i-door"></use></svg></span><span class="component-label">MAGNETIC REED SWITCH</span></div><strong class="component-value" id="door-reading">Unknown</strong><p id="door-detail">Door position has not been received</p></article>
<article class="component panel"><div class="component-heading"><span class="component-icon"><svg><use href="#i-beam"></use></svg></span><span class="component-label">IR BREAK BEAM</span></div><strong class="component-value" id="ir-reading">Unknown</strong><p id="ir-detail">Waiting for the beam sensor</p></article>
<article class="component panel"><div class="component-heading"><span class="component-icon"><svg><use href="#i-card"></use></svg></span><span class="component-label">OWNER RFID</span></div><strong class="component-value" id="rfid-reading">No master card</strong><p id="rfid-detail">Up to two owner cards stored on Nano.</p></article>
<article class="component panel"><div class="component-heading"><span class="component-icon"><svg><use href="#i-lock"></use></svg></span><span class="component-label">SOLENOID LOCK</span></div><strong class="component-value" id="lock-reading">Unknown</strong><p id="lock-detail">Unlocks after a valid code or owner RFID</p></article>
<article class="component panel"><div class="component-heading"><span class="component-icon"><svg><use href="#i-keypad"></use></svg></span><span class="component-label">4 × 4 KEYPAD</span></div><strong class="component-value" id="keypad-reading">Unknown</strong><p id="keypad-detail">4 digits only · # Enter · * Clear</p></article>
</section>
<section class="panel activity-panel"><div class="panel-heading"><div><p class="eyebrow">LIVE DEVICE EVENTS</p><h2>Current ESP32 activity</h2></div><button class="secondary small" id="refresh-button" type="button">Refresh device</button></div><div id="activity-list"><p class="empty-state">No live events yet.</p></div></section>
<section aria-labelledby="activity-title" class="panel activity-panel">
 <div class="panel-heading">
  <div><p class="eyebrow">BOX HISTORY</p><h2 id="activity-title">Saved sensor readings</h2></div>
  <button class="secondary small" id="history-refresh" type="button">Refresh history</button>
 </div>
 <div class="db-scroll"><table class="db-table">
  <thead><tr><th>Date / time</th><th>Weight</th><th>IR beam</th><th>Door</th><th>Parcel</th><th>Solenoid lock</th><th>RFID</th><th>HX711</th><th>Keypad</th><th>LCD</th><th>Green LED</th><th>Red LED</th><th>Buzzer</th><th>Alarm</th></tr></thead>
  <tbody id="box-history-body"><tr><td colspan="14">Waiting for saved sensor readings...</td></tr></tbody>
 </table></div>
 <p class="field-help" id="box-history-note">Latest 100 records from MySQL sensor_logs.</p>
</section>
<section class="panel activity-panel"><div class="panel-heading"><h2>Testing session history</h2><button class="secondary small" id="testing-refresh" type="button">Refresh sessions</button></div><div class="db-scroll"><table class="db-table"><thead><tr><th>Session</th><th>Started</th><th>Stopped</th><th>Verified operating time</th><th>Status</th></tr></thead><tbody id="testing-session-body"></tbody></table></div><p class="field-help">Each session is stored in MySQL. The total above is the sum of verified operating seconds across all completed and active sessions.</p></section>
<section class="panel activity-panel"><h2>Observed sleep history</h2><div class="db-scroll"><table class="db-table"><thead><tr><th>Observed start</th><th>Observed wake</th><th>Duration (s)</th><th>Status</th></tr></thead><tbody id="sleep-body"></tbody></table></div><p class="field-help">Times are observed by PHP during polling, not exact hardware timestamps. Sleep periods missed while the page is closed cannot be reconstructed.</p></section><section class="panel activity-panel"><div class="panel-heading"><h2>Observed mode and connection history</h2><a class="secondary small" href="export.php">Download sensor CSV</a></div><div class="db-scroll"><table class="db-table"><thead><tr><th>Observed time</th><th>State</th></tr></thead><tbody id="state-body"></tbody></table></div><p class="field-help">Changes detected by the open dashboard, not an exhaustive hardware event log.</p></section></main>
<footer><span>ParcelGuard · One parcel box. One owner.</span><span>Local time · Asia/Manila</span></footer>
</div>
<div aria-live="polite" class="toast" id="toast" role="status"></div>
<noscript><p class="notice">Enable JavaScript to use the account forms and live updates.</p></noscript>
</body>
</html>
)PGHTML";
const char STYLE_ASSET[] PROGMEM = R"PGCSS(:root{color-scheme:dark;--bg:#09130f;--surface:#101e17;--surface2:#16271e;--line:#294034;--text:#edf4ed;--muted:#a0b3a5;--green:#b2edba;--green-text:#b2edba;--ink:#132b1a;--soft:#203d2a;--amber:#f2cf81;--danger:#ff9c9c;--radius:18px}
*{box-sizing:border-box}body{margin:0;min-width:320px;background:var(--bg);color:var(--text);font-family:Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif;font-size:16px;line-height:1.55}button,input,select{font:inherit}button,a,input,select,summary{-webkit-tap-highlight-color:transparent}button{cursor:pointer}button:disabled{opacity:.45;cursor:not-allowed}button,a,input,select,summary{outline-offset:4px}button:focus-visible,a:focus-visible,summary:focus-visible{outline:2px solid var(--green-text)}svg{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:1.6;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0}.svg-defs{position:absolute;width:0;height:0;overflow:hidden}[hidden]{display:none!important}h1,h2,h3,p{margin:0}h1,h2,h3{line-height:1.2;letter-spacing:-.035em}h1{font-size:clamp(2rem,4vw,2.9rem);font-weight:650}h2{font-size:1.25rem;font-weight:650}h3{font-size:1.5rem}.muted{color:var(--muted)}.eyebrow{font-size:.75rem;letter-spacing:.15em;font-weight:650;color:var(--green-text);margin-bottom:9px}.field-help{color:var(--muted);font-size:.8125rem;margin-top:7px;line-height:1.5}.form-message{font-size:.875rem;margin-top:12px;min-height:1.4em;overflow-wrap:anywhere}.form-message.error{color:var(--danger)}.form-message.success{color:var(--green-text)}.loading{padding:40px;color:var(--muted)}.primary,.secondary{border-radius:9px;padding:11px 17px;font-weight:650;font-size:.875rem;border:1px solid transparent;transition:background .15s,transform .15s}.primary{background:var(--green);color:var(--ink)}.primary:hover{background:#c5f8cb}.secondary{background:var(--surface2);border-color:var(--line);color:var(--text)}.secondary:hover{background:var(--soft)}.small{padding:8px 12px;font-size:.8125rem}.full{width:100%}.text-button{padding:0;border:0;background:none;color:var(--green-text);font-size:.875rem;font-weight:600;text-align:left;text-decoration:underline;text-underline-offset:4px}.danger-text{color:var(--danger)}label{display:block;font-size:.875rem;font-weight:550;margin:17px 0 7px}input,select{border:1px solid var(--line);background:var(--bg);color:var(--text);border-radius:9px;padding:12px 14px;min-width:0;width:100%}input::placeholder{color:var(--muted);opacity:.7}input:focus,select:focus{outline:2px solid var(--green-text);outline-offset:1px}select{appearance:none;padding-right:34px;background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='14' height='10' viewBox='0 0 14 10'%3E%3Cpath d='m2 2 5 5 5-5' stroke='%2398ac9f' stroke-width='1.7' fill='none'/%3E%3C/svg%3E");background-position:right 12px center;background-repeat:no-repeat}.notice{padding:13px 17px;border:1px solid var(--line);border-left:3px solid var(--amber);border-radius:8px;background:var(--surface);font-size:.875rem;color:var(--muted);margin-bottom:24px}.brand{display:flex;align-items:center;gap:12px;color:inherit;text-decoration:none;font-size:1.2rem;font-weight:650;letter-spacing:-.03em}.brand small{display:block;font-size:.625rem;letter-spacing:.17em;color:var(--muted);font-weight:500;margin-top:2px}.brand-mark{display:grid;place-items:center;width:43px;height:43px;border-radius:12px;background:var(--soft);color:var(--green-text)}.brand-mark svg{width:28px;height:28px}
.auth-shell{display:grid;grid-template-columns:1.05fr 1fr;min-height:100vh}.auth-story{position:relative;overflow:hidden;background:radial-gradient(ellipse at 70% 60%,#243f2e 0,transparent 60%),#12261b;padding:44px 60px;display:flex;flex-direction:column;color:#edf4ed}.auth-story .brand small{color:#a0b3a5}.auth-story-copy{margin-top:65px;z-index:1}.auth-story h1{font-size:clamp(2.5rem,4.3vw,4rem);line-height:1.1;letter-spacing:-.055em}.auth-story-copy>p:last-child{color:#afc2b3;margin-top:22px;font-size:1rem;line-height:1.7}.auth-box-art{width:230px;margin:38px auto 30px;background:linear-gradient(110deg,#263d2e,#132a1c);border:1px solid #56745d;border-radius:14px 14px 6px 6px;padding:18px 20px 0;box-shadow:28px 22px 0 #0c201478,0 30px 50px #07170c70;transform:rotate(-5deg)}.art-top{font-size:9px;letter-spacing:3px;color:#afc7b5;margin-bottom:13px}.art-screen{border:4px solid #314c39;background:#a2bc8a;color:#20381e;padding:8px 7px;font-size:12px;font-family:monospace;letter-spacing:2px;width:145px}.art-door{height:150px;border:1px solid #4d6854;border-radius:4px;margin:17px 0;display:grid;place-items:center;position:relative;background:linear-gradient(130deg,#2b4434,#1a3022)}.art-door svg{width:52px;height:52px;stroke:#6b8772;stroke-width:1}.art-handle{position:absolute;right:13px;top:56px;width:7px;height:35px;border-radius:3px;background:#788e79;box-shadow:2px 2px 4px #0006}.art-base{height:8px;background:#08170d;margin:0 -20px}.auth-story-footer{display:flex;gap:10px;align-items:center;color:#afc2b3;font-size:.8125rem;margin-top:auto;padding-top:24px}.auth-story-footer svg{width:18px;height:18px}.auth-entry{padding:38px 48px;display:flex;flex-direction:column;justify-content:center;position:relative}.auth-tabs{display:flex;justify-content:flex-end;gap:22px;margin-bottom:36px}.auth-tabs a{font-size:.875rem;text-decoration:none;color:var(--muted);padding:8px 0;border-bottom:2px solid transparent}.auth-tabs a.active{color:var(--green-text);border-color:var(--green-text)}.auth-card{width:min(400px,100%);margin:auto}.auth-card h2{font-size:2.2rem;margin-bottom:12px}.auth-card form .primary{margin-top:25px}.auth-footnote{border-top:1px solid var(--line);margin-top:24px;padding-top:20px;font-size:.8125rem;color:var(--muted)}.auth-card .notice{margin-top:20px}
.app-shell{max-width:1320px;padding:0 42px;margin:auto}.topbar{height:96px;border-bottom:1px solid var(--line);display:flex;justify-content:space-between;align-items:center;gap:20px}.topbar-actions{display:flex;align-items:center;gap:10px}.pill{display:inline-flex;align-items:center;white-space:nowrap;gap:7px;border:1px solid var(--line);padding:5px 10px;border-radius:30px;font-size:.75rem;font-weight:600;line-height:1.5}.muted-pill{color:var(--muted);background:var(--surface2)}.green-pill{color:var(--green-text);background:var(--soft);border-color:#43694c}.amber-pill{color:var(--amber);background:#70521a20;border-color:#806d413f}.red-pill{color:var(--danger);background:#b8343415;border-color:#b834344f}main{padding:36px 0}.welcome{display:flex;align-items:center;justify-content:space-between;gap:20px;margin-bottom:28px}.welcome .muted{margin-top:12px;font-size:.9375rem}.clock{text-align:right;white-space:nowrap}.clock time{display:block;font-size:.8125rem;color:var(--muted)}.clock strong{display:block;font-size:1.25rem;font-weight:500;font-variant-numeric:tabular-nums;margin-top:4px}.overview-grid{display:grid;grid-template-columns:1.45fr 1fr;gap:20px}.panel{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);padding:25px}.panel-heading{display:flex;align-items:center;justify-content:space-between;gap:16px;margin-bottom:24px}.panel-heading .eyebrow{font-size:.6875rem;margin-bottom:7px}.panel-icon{color:var(--green-text);width:30px;height:30px}.box-panel{background:radial-gradient(ellipse at 0 100%,#31523922,transparent 65%),var(--surface)}.box-overview{display:grid;grid-template-columns:190px 1fr;gap:30px;align-items:center;margin-top:32px}.box-visual{background:linear-gradient(115deg,#233b2b,#16271d);border:1px solid #49614f;box-shadow:8px 7px 0 #233e2b4d;border-radius:9px;padding:20px 15px 12px;color:#92aa97;transition:background .3s}.box-lcd{margin-bottom:17px;display:inline-block;background:#a3ba88;border:4px solid #324839;color:#243c22;font-family:monospace;font-size:10px;letter-spacing:1px;padding:5px 8px}.box-door{height:172px;border:1px solid #536a57;background:#30473630;border-radius:5px;display:grid;place-items:center;position:relative;transition:transform .3s;transform-origin:left}.box-door svg{width:64px;height:64px;stroke-width:1;opacity:.65}.box-handle{position:absolute;right:12px;top:70px;width:5px;height:30px;background:#93a995;border-radius:2px}.box-caption{display:block;text-align:center;font-size:8px;letter-spacing:1.8px;margin-top:13px}.box-visual.occupied .box-door svg{color:#b2edba;opacity:1}.box-visual.open .box-door{transform:perspective(400px) rotateY(-28deg);background:#3a5941}.box-summary>span{font-size:.875rem}.box-summary h3{font-size:1.85rem;margin-top:8px}.box-summary>p{font-size:.875rem;color:var(--muted);margin-top:10px}.summary-list{margin:23px 0 0}.summary-list>div{display:flex;justify-content:space-between;gap:16px;border-bottom:1px solid var(--line);padding:10px 0;font-size:.875rem}.summary-list dt{color:var(--muted)}.summary-list dd{margin:0;text-align:right}.delivery-panel>.muted{font-size:.875rem}.code-status-row{display:flex;align-items:center;gap:10px;margin-top:18px;flex-wrap:wrap}.code-status-row .field-help{margin:0}.code-input{font-family:ui-monospace,Consolas,monospace;font-size:1.5rem;letter-spacing:.38em;font-variant-numeric:tabular-nums}.inline-controls{display:flex;gap:12px;align-items:flex-end;margin-top:2px}.inline-controls>div{flex:1}.inline-controls button{min-height:48px}.created-code{display:flex;justify-content:space-between;align-items:center;background:var(--soft);border:1px solid var(--line);border-radius:9px;padding:13px 15px;margin-top:17px}.created-code small{color:var(--muted);font-size:.75rem;display:block}.created-code strong{font-size:1.65rem;letter-spacing:.25em;font-family:monospace;color:var(--green-text)}.section-heading{display:flex;justify-content:space-between;align-items:flex-end;margin:35px 0 18px;gap:16px}.section-heading .eyebrow{font-size:.6875rem}.section-meta{font-size:.8125rem;color:var(--muted)}.components-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:16px}.component{padding:22px;min-height:185px}.component-heading{display:flex;align-items:center;gap:11px;margin-bottom:16px}.component-icon{display:grid;place-items:center;width:35px;height:35px;border:1px solid var(--line);border-radius:9px;color:var(--green-text);background:var(--surface2)}.component-icon svg{width:20px;height:20px}.component-label{font-size:.6875rem;letter-spacing:.09em;color:var(--muted);font-weight:600}.component-reading{display:flex;align-items:baseline;gap:9px}.component-reading strong,.component-value{font-weight:550;font-size:1.65rem;letter-spacing:-.03em}.component-reading span{font-size:.875rem;color:var(--muted)}.component p{font-size:.8125rem;color:var(--muted);margin-top:10px}.component .text-button{margin-top:12px;font-size:.8125rem}.component-note{display:block;font-size:.75rem;color:var(--muted);margin-top:7px}progress{display:block;width:100%;height:5px;border:0;border-radius:4px;overflow:hidden;background:var(--line);margin-top:14px;accent-color:var(--green)}progress::-webkit-progress-bar{background:var(--line)}progress::-webkit-progress-value{background:var(--green);border-radius:4px}progress::-moz-progress-bar{background:var(--green)}.pin-dots{display:flex;gap:9px;margin:23px 0 19px}.pin-dots i{display:block;width:11px;height:11px;border:1px solid var(--muted);border-radius:100%}.pin-dots i.filled{background:var(--green);border-color:var(--green)}.lcd-panel{grid-column:1/-1;min-height:145px;display:flex;justify-content:space-between;align-items:center;gap:25px;background:linear-gradient(105deg,var(--surface),var(--surface2))}.lcd-panel .component-heading{margin-bottom:10px}.lcd-panel h3{font-size:1.1rem}.lcd-panel p{margin-top:6px}.lcd-display{min-width:345px;max-width:100%;background:#b3c697;color:#263719;box-shadow:inset 0 0 12px #15271030;border:7px solid #2d4735;border-radius:7px;padding:16px 24px;font-family:ui-monospace,Consolas,monospace;font-size:1.15rem;line-height:1.6;letter-spacing:.14em}.lcd-display span{display:block;min-height:1.6em;white-space:pre}.activity-panel{margin-top:24px}.activity-item{display:grid;grid-template-columns:34px 1fr auto;gap:14px;align-items:center;border-top:1px solid var(--line);padding:17px 0}.activity-item .event-icon{display:grid;place-items:center;color:var(--green-text)}.activity-item svg{width:20px;height:20px}.activity-item strong{font-size:.875rem;font-weight:550}.activity-item p,.activity-item time{font-size:.8125rem;color:var(--muted)}.activity-item p{margin-top:3px}.activity-item time{text-align:right;white-space:nowrap}.empty-state{color:var(--muted);padding:25px;text-align:center;font-size:.875rem}footer{border-top:1px solid var(--line);display:flex;justify-content:space-between;gap:20px;padding:24px 0 30px;font-size:.75rem;color:var(--muted)}dialog{width:min(450px,calc(100vw - 28px));max-height:90vh;overflow:auto;background:var(--surface);color:var(--text);border:1px solid var(--line);border-radius:18px;padding:0;box-shadow:0 30px 100px #0008}dialog::backdrop{background:#020a06b8;backdrop-filter:blur(5px)}.dialog-content{padding:26px}.dialog-content>.muted{font-size:.875rem}.dialog-actions{display:flex;gap:10px;margin-top:24px;flex-wrap:wrap}.dialog-close{font-size:1.4rem;line-height:1;padding:7px 11px}.toast{position:fixed;bottom:24px;right:24px;max-width:min(420px,calc(100vw - 48px));padding:14px 20px;border:1px solid var(--line);border-radius:12px;background:var(--surface2);color:var(--text);font-size:.875rem;box-shadow:0 10px 40px #0005;opacity:0;transform:translateY(10px);pointer-events:none;transition:opacity .2s,transform .2s;z-index:10}.toast.show{opacity:1;transform:none}
body.light{color-scheme:light;--bg:#f3f7f3;--surface:#fff;--surface2:#edf3ed;--line:#d6e3d8;--text:#172d20;--muted:#5c7263;--green:#b2edba;--green-text:#296540;--soft:#e2f2e5;--amber:#8d6415;--danger:#b53737}.light .auth-story .brand-mark{background:#203d2a;color:#b2edba}.light .auth-story .eyebrow{color:#b2edba}
@media(min-width:1500px){.auth-story{padding:55px 85px}.auth-story-copy{margin-top:90px}.auth-box-art{margin-top:50px;width:255px}.art-door{height:180px}}
@media(max-width:1100px){.app-shell{padding:0 26px}.box-overview{grid-template-columns:150px 1fr;gap:22px}.box-door{height:155px}.box-lcd{font-size:8px;padding:5px}.box-summary h3{font-size:1.55rem}.auth-story{padding:35px}.auth-entry{padding:35px}.overview-grid{grid-template-columns:1.2fr 1fr}.panel{padding:22px}.component{padding:18px}}
@media(max-width:850px){.overview-grid{grid-template-columns:1fr}.box-overview{grid-template-columns:180px 1fr;gap:40px;margin-bottom:12px}.box-door{height:170px}.box-lcd{font-size:10px}.components-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.auth-shell{grid-template-columns:.9fr 1fr}.auth-story{padding:28px}.auth-entry{padding:28px}.auth-story h1{font-size:2.5rem}.auth-box-art{width:190px}.auth-story-footer{font-size:.75rem}.topbar .brand small{display:none}.section-meta{max-width:200px;text-align:right}}
@media(max-width:640px){.auth-shell{display:block}.auth-story{padding:22px 25px}.auth-story-copy,.auth-box-art,.auth-story-footer{display:none}.auth-entry{padding:16px 25px 35px}.auth-tabs{margin-bottom:24px}.auth-card{margin:0 auto}.auth-card h2{font-size:1.9rem}.app-shell{padding:0 17px}.topbar{height:auto;min-height:90px;padding:17px 0;flex-wrap:wrap;gap:12px}.topbar-actions{width:100%;justify-content:flex-end;gap:8px}.topbar-actions .pill{margin-right:auto}.brand{font-size:1.1rem}.welcome{align-items:flex-start}.welcome .clock{display:none}main{padding-top:28px}.welcome .muted{max-width:280px}.panel{padding:19px}.panel-heading{gap:10px}.panel-heading h2{font-size:1.15rem}.panel-heading .eyebrow{font-size:.625rem}.box-overview{grid-template-columns:115px minmax(0,1fr);gap:20px;margin-top:24px}.box-visual{padding:12px 10px 9px}.box-lcd{font-size:6px;border-width:3px;padding:4px;margin-bottom:12px}.box-door{height:140px}.box-door svg{width:45px;height:45px}.box-handle{right:8px;width:4px;top:55px}.box-caption{font-size:5px;letter-spacing:1px}.box-summary h3{font-size:1.3rem}.summary-list>div{font-size:.8125rem;gap:7px}.box-summary>p{font-size:.8125rem}.section-heading{align-items:flex-start}.section-meta{max-width:145px;font-size:.75rem}.components-grid{gap:12px}.component{padding:16px;min-height:185px}.component-heading{align-items:flex-start;gap:8px;flex-direction:column}.component-label{font-size:.625rem}.component-value,.component-reading strong{font-size:1.3rem}.component-reading{gap:5px;flex-wrap:wrap}.component-reading span{font-size:.75rem}.component p,.component .text-button{font-size:.8125rem}.pin-dots{gap:7px}.pin-dots i{width:10px;height:10px}.lcd-panel{display:block}.lcd-panel .component-heading{flex-direction:row;align-items:center}.lcd-display{min-width:0;width:100%;margin-top:18px;font-size:1.05rem;padding:13px 18px}.activity-item{grid-template-columns:24px 1fr;gap:10px}.activity-item time{grid-column:2;text-align:left;font-size:.75rem}.activity-item strong{font-size:.8125rem}.activity-item p{font-size:.75rem}footer{font-size:.6875rem}.inline-controls{gap:8px}.inline-controls button{padding:11px 12px}.toast{bottom:16px;right:16px;max-width:calc(100vw - 32px)}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{transition:none!important;scroll-behavior:auto!important}}

fieldset{border:0;margin:0;padding:0;min-width:0}fieldset:disabled{opacity:.55}.topbar-actions a{text-decoration:none;display:inline-flex;align-items:center}.access-note{font-size:.8125rem;color:var(--muted);margin-top:16px}.auth-tabs{flex-wrap:wrap}.component-label{font-size:.75rem}.component p{font-size:.875rem}.activity-item p{font-size:.875rem}.form-message:empty{min-height:0;margin:0}.activity-panel{margin-bottom:16px}
@media(max-width:640px){.topbar-actions{flex-wrap:wrap;justify-content:flex-start}.topbar-actions .pill{margin-right:0}.component-label{font-size:.75rem}.component p{font-size:.8125rem}.topbar-actions .small{font-size:.75rem;padding:7px 9px}}

.pg-controls,.pg-status{display:flex;flex-wrap:wrap;gap:12px;margin:12px 0}.pg-controls button{background:var(--surface2);color:var(--text);border:1px solid var(--line);padding:9px 13px;border-radius:9px}.pg-status span{padding:8px 12px;background:var(--surface2);border-radius:8px}.pg-controls button:disabled{opacity:.4} .overview-grid{grid-template-columns:1fr} #recommendation{margin:15px 0 0}

.overview-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.box-overview{display:block}.activity-item{display:block}.pg-controls button{cursor:pointer}.pg-controls button:disabled{cursor:not-allowed}@media(max-width:850px){.overview-grid{grid-template-columns:1fr}}

.db-scroll{overflow:auto;margin-top:15px}.db-table{width:100%;border-collapse:collapse;font-size:.8rem;white-space:nowrap}.db-table td,.db-table th{padding:9px 12px;border-bottom:1px solid var(--line);text-align:left}.db-table th{color:var(--muted)}

.runtime-panel .runtime-total{display:flex;align-items:baseline;gap:9px;flex-wrap:wrap;margin:14px 0 8px}.runtime-total strong{font-size:clamp(2rem,5vw,3rem);letter-spacing:-.04em}.runtime-total span{color:var(--muted)}.runtime-panel progress{height:12px;margin:10px 0 16px}.runtime-panel .pg-controls a{display:inline-flex;align-items:center;text-decoration:none;background:var(--surface2);color:var(--text);border:1px solid var(--line);padding:9px 13px;border-radius:9px}.runtime-panel .pg-controls .primary{background:var(--green-text);color:white}.runtime-panel .pg-controls button:disabled{opacity:.45;cursor:not-allowed}




/* ParcelGuard V6.3 authentication layer */
[hidden] { display: none !important; }
.auth-screen {
 min-height:100vh; display:flex; align-items:center; justify-content:center;
 padding:28px 16px; box-sizing:border-box; background:var(--bg, #09130f);
}
.auth-card {
 width:min(100%,460px); margin:auto; padding:clamp(22px,4vw,36px);
 background:var(--surface, #10231b); border:1px solid var(--line, #294436);
 border-radius:20px; box-shadow:0 22px 70px rgba(0,0,0,.28);
 box-sizing:border-box;
}
.auth-brand {display:flex;align-items:center;gap:12px;font-weight:800;font-size:1.12rem;margin-bottom:26px}
.auth-brand small {display:block;font-size:.62rem;letter-spacing:.14em;color:var(--muted);margin-top:3px}
.auth-brand-mark {display:grid;place-items:center;width:42px;height:42px;border-radius:13px;background:var(--surface2);color:var(--green-text);font-weight:900}
.auth-card h1 {font-size:clamp(1.65rem,5vw,2.1rem);margin:5px 0 8px}
.auth-intro {color:var(--muted);margin:0 0 22px}
.auth-form {display:grid;gap:14px}
.auth-form label {display:grid;gap:7px;font-size:.88rem;font-weight:650;color:var(--text)}
.auth-form input {width:100%;min-height:44px;box-sizing:border-box;padding:11px 12px;border-radius:9px;border:1px solid var(--line);background:var(--surface2);color:var(--text);font:inherit}
.auth-form input:focus {outline:2px solid var(--green-text);outline-offset:1px}
.auth-grid {display:grid;grid-template-columns:1fr 1fr;gap:12px}
.auth-submit {width:100%;min-height:46px;margin-top:4px}
.auth-switch {text-align:center;color:var(--muted);font-size:.9rem;margin:18px 0 0}
.text-button {border:0;background:none;color:var(--green-text);font:inherit;font-weight:750;cursor:pointer;padding:3px 5px}
.auth-message {min-height:1.25em;margin:14px 0 0;text-align:center;font-size:.88rem;color:var(--muted)}
.auth-message.error {color:#e58b82}
.auth-message.success {color:var(--green-text)}
@media(max-width:520px){.auth-grid{grid-template-columns:1fr}.auth-card{padding:22px}}
)PGCSS";
const char SCRIPT_ASSET[] PROGMEM = R"PGJS('use strict';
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

)PGJS";
