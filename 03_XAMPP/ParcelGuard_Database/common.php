<?php
require_once __DIR__ . '/config.php';
date_default_timezone_set('Asia/Manila');
// Allow the ESP32-served dashboard to call the XAMPP APIs from the ParcelGuard AP.
$pgOrigin = $_SERVER['HTTP_ORIGIN'] ?? '';
if ($pgOrigin === 'http://192.168.4.1') {
    header('Access-Control-Allow-Origin: http://192.168.4.1');
    header('Access-Control-Allow-Credentials: true');
    header('Access-Control-Allow-Methods: GET, POST, OPTIONS');
    header('Access-Control-Allow-Headers: Authorization, Content-Type, X-ParcelGuard');
    header('Vary: Origin');
}
if (($_SERVER['REQUEST_METHOD'] ?? '') === 'OPTIONS') {
    http_response_code(204);
    exit;
}
function pg_request_token(): string {
    $headers = function_exists('getallheaders') ? getallheaders() : [];
    $authorization = $_SERVER['HTTP_AUTHORIZATION'] ?? ($headers['Authorization'] ?? ($headers['authorization'] ?? ''));
    if (!is_string($authorization) || !preg_match('/Bearer\\s+([a-f0-9]{64})/i', $authorization, $m)) return '';
    return strtolower($m[1]);
}
function require_owner(): void {
    header('Cache-Control: no-store');
    $token = pg_request_token();
    if ($token === '') respond(['message'=>'Please log in to ParcelGuard.'], 401);
    try {
        $p = db();
        $q = $p->prepare('SELECT s.id, u.id AS user_id FROM auth_sessions s JOIN users u ON u.id=s.user_id WHERE s.token_hash=? AND s.expires_at>NOW() LIMIT 1');
        $q->execute([hash('sha256', $token)]);
        $session = $q->fetch();
        if (!$session) respond(['message'=>'Your login session has expired. Please log in again.'], 401);
        $p->prepare('UPDATE auth_sessions SET last_seen_at=NOW() WHERE id=?')->execute([$session['id']]);
    } catch (Throwable $e) {
        respond(['message'=>'Authentication database unavailable. Import ParcelGuard_AUTH_ADDON.sql and check MySQL.'], 503);
    }
}

function respond(array $data, int $status=200): void {
    http_response_code($status); header('Content-Type: application/json; charset=utf-8');
    echo json_encode($data, JSON_INVALID_UTF8_SUBSTITUTE); exit;
}
function db(): PDO {
    return new PDO('mysql:host='.DB_HOST.';port='.DB_PORT.';dbname='.DB_NAME.';charset=utf8mb4',DB_USER,DB_PASS,[PDO::ATTR_ERRMODE=>PDO::ERRMODE_EXCEPTION,PDO::ATTR_DEFAULT_FETCH_MODE=>PDO::FETCH_ASSOC]);
}
function esp(string $path, ?string $body=null): array {
    if (!filter_var(ESP_IP,FILTER_VALIDATE_IP,FILTER_FLAG_IPV4)) throw new RuntimeException('Set ESP_IP to its IPv4 address.');
    if (!function_exists('curl_init')) throw new RuntimeException('Enable PHP cURL in XAMPP.');
    $c=curl_init('http://'.ESP_IP.$path);
    curl_setopt_array($c,[CURLOPT_RETURNTRANSFER=>true,CURLOPT_CONNECTTIMEOUT_MS=>700,CURLOPT_TIMEOUT_MS=>$body===null?1800:4500,CURLOPT_HTTPAUTH=>CURLAUTH_BASIC,CURLOPT_USERPWD=>ESP_USER.':'.ESP_PASS,CURLOPT_FOLLOWLOCATION=>false]);
    if($body!==null) curl_setopt_array($c,[CURLOPT_POST=>true,CURLOPT_POSTFIELDS=>$body,CURLOPT_HTTPHEADER=>['Content-Type: text/plain','X-ParcelGuard: 1']]);
    $raw=curl_exec($c);$status=curl_getinfo($c,CURLINFO_HTTP_CODE);$err=curl_error($c);curl_close($c);
    if($raw===false) throw new RuntimeException('ESP32 unreachable: '.$err);
    $data=json_decode($raw,true);if(!is_array($data)) throw new RuntimeException('ESP32 returned HTTP '.$status.' without JSON. Check ESP_IP and credentials.');
    return [$status,$data];
}
function sensor_log_values(array $t, string $now): array {
    $fields=['ir'=>'ir','door_closed'=>'door','box'=>'box','lock_on'=>'lock','buzzer'=>'buzzer','green'=>'green','red'=>'red','tries'=>'tries','alarm'=>'alarm','rfid'=>'rfid','keypad'=>'keypad','lcd'=>'lcd','hx'=>'hx','cal'=>'cal','zero_ready'=>'zero','cards'=>'cards','rider_active'=>'riderActive','lcd_enabled'=>'lcdEnabled'];
    $maps=['ir'=>['Clear','Detected'],'door_closed'=>['Open','Closed'],'box'=>['Unknown','Available','Occupied'],'lock_on'=>['OFF','Energized'],'buzzer'=>['OFF','ON'],'green'=>['OFF','ON'],'red'=>['OFF','ON'],'alarm'=>['OFF','ON'],'rfid'=>['Error','Online'],'keypad'=>['Error','Online'],'lcd'=>['Error','Online'],'hx'=>['Error','Online'],'cal'=>['Estimated','Reference calibrated'],'zero_ready'=>['Not ready','Ready'],'rider_active'=>['No active code','Active code'],'lcd_enabled'=>['OFF','ON']];
    if(!array_key_exists('grams',$t)) throw new RuntimeException('Missing weight');
    $g=$t['grams']; if($g!==null && (!is_numeric($g)||!is_finite((float)$g))) throw new RuntimeException('Invalid weight');
    if($g!==null && (float)$g<0) $g=null;
    $row=['recorded_at'=>$now,'grams'=>$g,'weight_sensor'=>$g===null?'Weight unavailable':number_format((float)$g/1000,3,'.','').' kg / 5 kg'];
    foreach($fields as $col=>$key){
        if(!isset($t[$key])||!is_numeric($t[$key])||!is_finite((float)$t[$key])||(float)$t[$key] !== (float)(int)$t[$key]) throw new RuntimeException('Invalid telemetry: '.$key);
        $v=(int)$t[$key];
        $row[$col]=isset($maps[$col])?($maps[$col][$v]??'Unknown'):$v;
    }
    return $row;
}
function database_log(array $s): array {
    $p=db(); $p->beginTransaction();
    try {
      $state=$p->query('SELECT * FROM device_state WHERE id=1 FOR UPDATE')->fetch();
      if(!$state) throw new RuntimeException('Import database.sql first.');
      $now=date('Y-m-d H:i:s');
      $observed = !($s['esp_reachable']??false) ? 'ESP_OFFLINE' : (($s['sleeping']??false) ? 'SLEEP' : (($s['online']??false) ? ((int)($s['telemetry']['mode']??-1)===1?'MAINTENANCE':'AUTO') : 'NANO_OFFLINE'));
      $previous = $p->query('SELECT state FROM status_logs ORDER BY id DESC LIMIT 1')->fetchColumn();
      if ($previous !== $observed) $p->prepare('INSERT INTO status_logs(observed_at,state) VALUES(?,?)')->execute([$now,$observed]);
      $t=$s['telemetry']??null;$sleep=($s['sleeping']??false)===true;
      $live=($s['online']??false)===true && !$sleep && is_array($t);
      $last=$state['last_saved'];

      // Record real parcel-state transitions observed from fresh Nano telemetry.
      // First valid state is a baseline only; it is not invented as a placement/collection.
      if($live && isset($t['box']) && is_numeric($t['box'])) {
        $box=(int)$t['box'];
        if(in_array($box,[1,2],true)) {
          $tracker=$p->query('SELECT last_box_state FROM box_state_tracker WHERE id=1 FOR UPDATE')->fetchColumn();
          if($tracker===false) {
            $p->exec('INSERT IGNORE INTO box_state_tracker(id,last_box_state) VALUES(1,NULL)');
            $tracker=null;
          }
          if($tracker===null) {
            $p->prepare('UPDATE box_state_tracker SET last_box_state=? WHERE id=1')->execute([$box]);
          } elseif((int)$tracker!==$box) {
            $event=null;
            if((int)$tracker===1 && $box===2) $event='PARCEL_PLACED';
            if((int)$tracker===2 && $box===1) $event='PARCEL_COLLECTED';
            if($event!==null) {
              $grams=$t['grams']??null;
              if($grams!==null && (!is_numeric($grams) || (float)$grams<0)) $grams=null;
              $doorClosed=!empty($t['door'])?'Closed':'Open';
              $parcelStatus=$box===2?'OCCUPIED':'AVAILABLE';
              $p->prepare('INSERT INTO box_history(recorded_at,event_type,grams,door_closed,parcel_status) VALUES(?,?,?,?,?)')
                ->execute([$now,$event,$grams,$doorClosed,$parcelStatus]);
            }
            $p->prepare('UPDATE box_state_tracker SET last_box_state=? WHERE id=1')->execute([$box]);
          }
        }
      }
      if($sleep && $state['open_sleep_id']===null){
        $p->prepare('INSERT INTO sleep_logs(started_at) VALUES(?)')->execute([$now]);
        $p->prepare('UPDATE device_state SET open_sleep_id=? WHERE id=1')->execute([$p->lastInsertId()]);
      }elseif($live && $state['open_sleep_id']!==null){
        $p->prepare('UPDATE sleep_logs SET ended_at=?,duration_seconds=GREATEST(0,TIMESTAMPDIFF(SECOND,started_at,?)) WHERE id=? AND ended_at IS NULL')->execute([$now,$now,$state['open_sleep_id']]);
        $p->exec('UPDATE device_state SET open_sleep_id=NULL WHERE id=1');
      }
      if($live && isset($t['mode']) && is_numeric($t['mode']) && (float)$t['mode']===0.0 && ($last===null || time()-strtotime($last)>=LOG_INTERVAL)){
        $row=sensor_log_values($t,$now);
        $p->prepare('INSERT INTO sensor_logs('.implode(',',array_keys($row)).') VALUES('.implode(',',array_fill(0,count($row),'?')).')')->execute(array_values($row));
        $p->prepare('UPDATE device_state SET last_saved=? WHERE id=1')->execute([$now]);$last=$now;
      }
      $p->commit();return ['ok'=>true,'last_saved'=>$last,'message'=>'MySQL connected. Keep this page open; live AUTO readings save every 3 minutes.'];
    }catch(Throwable $e){if($p->inTransaction())$p->rollBack();throw $e;}
}


/**
 * Accumulate only verified operating time during an explicitly started test session.
 * A valid interval requires two consecutive live Nano observations no more than 45s apart.
 * The browser polls api_box.php every second, but database heartbeat writes are throttled to 15s.
 * Gaps longer than 45s are deliberately NOT counted.
 */
function runtime_heartbeat(array $s): array {
    $p=db();
    $now=time();
    $nowSql=date('Y-m-d H:i:s',$now);
    $t=$s['telemetry']??[];
    $mode=is_array($t)&&isset($t['mode'])&&is_numeric($t['mode'])?(int)$t['mode']:-1;
    $live=($s['esp_reachable']??false)===true
        && ($s['online']??false)===true
        && ($s['sleeping']??false)===false
        && in_array($mode,[0,1],true);
    $state=!($s['esp_reachable']??false)?'ESP_OFFLINE':(($s['sleeping']??false)?'SLEEP':(($s['online']??false)?($mode===1?'MAINTENANCE':'AUTO'):'NANO_OFFLINE'));

    $p->beginTransaction();
    try {
        $rt=$p->query('SELECT * FROM device_runtime WHERE id=1 FOR UPDATE')->fetch();
        if(!$rt) throw new RuntimeException('Import ParcelGuard_V6_COMPLETE_DATABASE.sql first.');
        $sessionId=$rt['active_session_id'];
        if($sessionId===null){$p->commit();return runtime_summary();}
        $last=$rt['last_heartbeat_at']?strtotime($rt['last_heartbeat_at']):false;
        $lastValid=(int)$rt['last_heartbeat_valid']===1;
        $delta=$last===false?0:$now-$last;
        if($last!==false && $delta<15){$p->commit();return ['heartbeat'=>'throttled'];}
        $added=0;
        if($last!==false && $delta>0 && $delta<=45 && $lastValid && $live){$added=$delta;}
        // Never credit an unobserved gap (e.g. closed browser, sleeping PC, or device outage).
        $p->prepare('UPDATE device_runtime SET total_verified_seconds=total_verified_seconds+?,last_heartbeat_at=?,last_heartbeat_valid=? WHERE id=1')
          ->execute([$added,$nowSql,$live?1:0]);
        $p->prepare('UPDATE testing_sessions SET verified_seconds=verified_seconds+? WHERE id=? AND ended_at IS NULL')
          ->execute([$added,$sessionId]);
        $p->prepare('INSERT INTO runtime_heartbeats(session_id,observed_at,device_state,nano_online,sleeping,mode,seconds_added,gap_seconds) VALUES(?,?,?,?,?,?,?,?)')
          ->execute([$sessionId,$nowSql,$state,$live?1:0,($s['sleeping']??false)?1:0,$mode>=0?(string)$mode:'UNKNOWN',$added,$delta>45?$delta:0]);
        $p->commit();
        return ['heartbeat'=>'saved','seconds_added'=>$added,'device_state'=>$state];
    } catch(Throwable $e) {
        if($p->inTransaction())$p->rollBack();
        throw $e;
    }
}

function runtime_summary(): array {
    $p=db();
    $rt=$p->query('SELECT * FROM device_runtime WHERE id=1')->fetch();
    if(!$rt) throw new RuntimeException('Import ParcelGuard_V6_COMPLETE_DATABASE.sql first.');
    $active=null;
    if($rt['active_session_id']!==null){
        $q=$p->prepare('SELECT * FROM testing_sessions WHERE id=?');
        $q->execute([$rt['active_session_id']]);$active=$q->fetch()?:null;
    }
    $age=$rt['last_heartbeat_at']?max(0,time()-strtotime($rt['last_heartbeat_at'])):null;
    $monitoring=$active!==null && $age!==null && $age<=45 && (int)$rt['last_heartbeat_valid']===1;
    return [
        'total_verified_seconds'=>(int)$rt['total_verified_seconds'],
        'total_verified_hours'=>round(((int)$rt['total_verified_seconds'])/3600,4),
        'target_hours'=>36,
        'remaining_seconds'=>max(0,36*3600-(int)$rt['total_verified_seconds']),
        'active_session'=>$active,
        'session_active'=>$active!==null,
        'monitoring'=>$monitoring,
        'heartbeat_age_seconds'=>$age,
        'monitoring_status'=>$active===null?'NOT_STARTED':($monitoring?'VERIFYING_DEVICE':'PAUSED_NO_RECENT_VERIFIED_HEARTBEAT')
    ];
}
