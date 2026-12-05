<?php
require __DIR__.'/common.php'; require_owner();
try{[$status,$s]=esp('/api/box');if($status!==200)throw new RuntimeException('ESP32 HTTP '.$status);if(!is_bool($s['online']??null)||!is_bool($s['sleeping']??null)||!is_array($s['telemetry']??null))throw new RuntimeException('Invalid ESP32 telemetry response');$s['esp_reachable']=true;}
catch(Throwable $e){$s=['online'=>false,'sleeping'=>false,'events'=>[],'esp_reachable'=>false,'database'=>['ok'=>false,'message'=>$e->getMessage()]];try{$s['database']=database_log($s);$s['database']['message']='ESP32 unreachable; no sensor sample saved.';}catch(Throwable $ignored){}try{$s['runtime']=runtime_heartbeat($s);}catch(Throwable $ignored){}respond($s);}
try{$s['database']=database_log($s);}catch(Throwable $e){$s['database']=['ok'=>false,'message'=>'Database error. Start MySQL and import the V5 SQL; check config.php.'];error_log($e->getMessage());}
try{$s['runtime']=runtime_heartbeat($s);}catch(Throwable $e){$s['runtime']=['ok'=>false,'message'=>'Runtime tracker database error.'];error_log($e->getMessage());}
respond($s);
