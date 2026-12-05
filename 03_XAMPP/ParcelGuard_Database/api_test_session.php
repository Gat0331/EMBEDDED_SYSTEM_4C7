<?php
require __DIR__.'/common.php';require_owner();
if($_SERVER['REQUEST_METHOD']==='GET'){
 try{respond(runtime_summary());}catch(Throwable $e){error_log($e->getMessage());respond(['message'=>'Runtime database unavailable. Import ParcelGuard_V6_COMPLETE_DATABASE.sql.'],503);}
}
if($_SERVER['REQUEST_METHOD']!=='POST')respond(['message'=>'Method not allowed.'],405);
$action=$_POST['action']??'';
try{
 $p=db();
 if($action==='start'){
  // Start only after a real, fresh Nano response has been received from the ESP32.
  [$http,$device]=esp('/api/box');
  $telemetry=$device['telemetry']??[];
  $mode=isset($telemetry['mode'])?(int)$telemetry['mode']:-1;
  $valid=$http===200 && ($device['online']??false)===true && ($device['sleeping']??true)===false && in_array($mode,[0,1],true);
  if(!$valid)respond(['message'=>'Cannot start: Nano must be online with fresh AUTO or MAINTENANCE telemetry.'],409);
  $p->beginTransaction();
  $rt=$p->query('SELECT * FROM device_runtime WHERE id=1 FOR UPDATE')->fetch();
  if(!$rt)throw new RuntimeException('Import V5 SQL first.');
  if($rt['active_session_id']!==null){$p->rollBack();respond(['message'=>'A testing session is already active.'],409);}
  $now=date('Y-m-d H:i:s');
  $p->prepare("INSERT INTO testing_sessions(started_at,status) VALUES(?,'ACTIVE')")->execute([$now]);
  $id=(int)$p->lastInsertId();
  $p->prepare('UPDATE device_runtime SET active_session_id=?,last_heartbeat_at=?,last_heartbeat_valid=1 WHERE id=1')->execute([$id,$now]);
  $p->prepare("INSERT INTO runtime_heartbeats(session_id,observed_at,device_state,nano_online,sleeping,mode,seconds_added,gap_seconds) VALUES(?,?,'SESSION_STARTED',1,0,?,0,0)")->execute([$id,$now,(string)$mode]);
  $p->commit();
  respond(['ok'=>true,'message'=>'Testing session started. Only verified live Nano operating time will be accumulated.','runtime'=>runtime_summary()]);
 }
 if($action==='stop'){
  // Confirm current hardware state before crediting the final partial heartbeat interval.
  $stopLive=false;$stopMode=-1;$stopState='UNKNOWN';
  try{[$stopHttp,$stopDevice]=esp('/api/box');$stopTelemetry=$stopDevice['telemetry']??[];$stopMode=isset($stopTelemetry['mode'])?(int)$stopTelemetry['mode']:-1;$stopLive=$stopHttp===200&&($stopDevice['online']??false)===true&&($stopDevice['sleeping']??true)===false&&in_array($stopMode,[0,1],true);$stopState=$stopLive?($stopMode===1?'MAINTENANCE':'AUTO'):(($stopDevice['sleeping']??false)?'SLEEP':'NANO_OFFLINE');}catch(Throwable $ignored){}
  $p->beginTransaction();
  $rt=$p->query('SELECT * FROM device_runtime WHERE id=1 FOR UPDATE')->fetch();
  if(!$rt||$rt['active_session_id']===null){$p->rollBack();respond(['message'=>'There is no active testing session.'],409);}
  $id=(int)$rt['active_session_id'];$nowUnix=time();$now=date('Y-m-d H:i:s',$nowUnix);$last=$rt['last_heartbeat_at']?strtotime($rt['last_heartbeat_at']):false;$delta=$last===false?0:$nowUnix-$last;$added=($stopLive&&(int)$rt['last_heartbeat_valid']===1&&$delta>0&&$delta<=45)?$delta:0;
  if($added>0){$p->prepare('UPDATE testing_sessions SET verified_seconds=verified_seconds+? WHERE id=? AND ended_at IS NULL')->execute([$added,$id]);$p->prepare('UPDATE device_runtime SET total_verified_seconds=total_verified_seconds+? WHERE id=1')->execute([$added]);}
  $p->prepare("UPDATE testing_sessions SET ended_at=?,status='COMPLETED' WHERE id=? AND ended_at IS NULL")->execute([$now,$id]);
  $p->exec('UPDATE device_runtime SET active_session_id=NULL,last_heartbeat_at=NULL,last_heartbeat_valid=0 WHERE id=1');
  $p->prepare('INSERT INTO runtime_heartbeats(session_id,observed_at,device_state,nano_online,sleeping,mode,seconds_added,gap_seconds) VALUES(?,?,?,?,?,?,?,?)')->execute([$id,$now,'SESSION_STOPPED_'.$stopState,$stopLive?1:0,0,$stopMode>=0?(string)$stopMode:'UNKNOWN',$added,$delta>45?$delta:0]);
  $p->commit();
  respond(['ok'=>true,'message'=>'Testing session stopped. Final verified interval and session duration have been saved.','runtime'=>runtime_summary()]);
 }
 respond(['message'=>'Use action=start or action=stop.'],400);
}catch(Throwable $e){if(isset($p)&&$p instanceof PDO&&$p->inTransaction())$p->rollBack();error_log($e->getMessage());respond(['message'=>'Unable to update testing session. Check MySQL and the ESP32 connection.'],500);}
