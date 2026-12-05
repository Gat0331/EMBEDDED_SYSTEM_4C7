<?php
require __DIR__.'/common.php'; require_owner();
try { $p=db(); $q=$p->query('SELECT * FROM sensor_logs ORDER BY id'); } catch(Throwable $e) { respond(['message'=>'Database unavailable.'],503); }
header('Content-Type: text/csv; charset=utf-8');
header('Content-Disposition: attachment; filename="parcelguard_sensor_logs.csv"');
$out=fopen('php://output','w');
$columns=['id','recorded_at','grams','weight_sensor','ir','door_closed','box','lock_on','buzzer','green','red','tries','alarm','rfid','keypad','lcd','hx','cal','zero_ready','cards','rider_active','lcd_enabled'];
fputcsv($out,$columns,',','"','');
while($row=$q->fetch()){ $values=[];foreach($columns as $c)$values[]=$row[$c];fputcsv($out,$values,',','"',''); }
fclose($out);
