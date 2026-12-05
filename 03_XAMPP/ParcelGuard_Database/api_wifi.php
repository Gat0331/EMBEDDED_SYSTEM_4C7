<?php
require __DIR__.'/common.php'; require_owner();
try { [$status,$data]=esp('/api/wifi'); respond($data,$status); }
catch(Throwable $e) { respond(['message'=>'ESP32 Wi-Fi status unavailable.'],502); }
