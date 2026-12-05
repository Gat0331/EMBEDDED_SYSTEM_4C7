<?php
require __DIR__.'/common.php';require_owner();
try{
 $p=db();
 respond([
  'readings'=>$p->query('SELECT * FROM sensor_logs ORDER BY id DESC LIMIT 100')->fetchAll(),
  'box_history'=>$p->query('SELECT * FROM box_history ORDER BY id DESC LIMIT 100')->fetchAll(),
  'sleeps'=>$p->query('SELECT * FROM sleep_logs ORDER BY id DESC LIMIT 100')->fetchAll(),
  'states'=>$p->query('SELECT * FROM status_logs ORDER BY id DESC LIMIT 100')->fetchAll(),
  'testing_sessions'=>$p->query('SELECT id,started_at,ended_at,verified_seconds,status FROM testing_sessions ORDER BY id DESC LIMIT 100')->fetchAll(),
  'runtime'=>runtime_summary()
 ]);
}catch(Throwable $e){error_log($e->getMessage());respond(['message'=>'Database unavailable.'],503);}
