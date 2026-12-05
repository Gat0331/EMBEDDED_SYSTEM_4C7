<?php require __DIR__ . "/common.php"; ?>
<!DOCTYPE html>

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
