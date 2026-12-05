<?php
require __DIR__.'/common.php'; require_owner();
if($_SERVER['REQUEST_METHOD']!=='POST'||($_SERVER['HTTP_X_PARCELGUARD']??'')!=='1')respond(['message'=>'Request rejected.'],403);
$body=file_get_contents('php://input');if(strlen($body)>80||preg_match('/[\r\n]/',$body))respond(['message'=>'Invalid command.'],400);
try{[$status,$data]=esp('/api/command',$body);respond($data,$status);}catch(Throwable $e){respond(['message'=>'ESP32 request failed. Verify the live state before retrying.'],502);}
