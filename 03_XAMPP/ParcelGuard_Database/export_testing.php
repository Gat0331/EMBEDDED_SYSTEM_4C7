<?php
require __DIR__.'/common.php';require_owner();
try{$p=db();$q=$p->query('SELECT id,started_at,ended_at,verified_seconds,status FROM testing_sessions ORDER BY id');}catch(Throwable $e){respond(['message'=>'Database unavailable.'],503);}
header('Content-Type: text/csv; charset=utf-8');header('Content-Disposition: attachment; filename="parcelguard_testing_sessions.csv"');
$out=fopen('php://output','w');fputcsv($out,['session_id','started_at','ended_at','verified_operating_seconds','verified_operating_hours','status'],',','"','');
while($r=$q->fetch())fputcsv($out,[$r['id'],$r['started_at'],$r['ended_at'],$r['verified_seconds'],number_format(((int)$r['verified_seconds'])/3600,4,'.',''),$r['status']],',','"','');fclose($out);
