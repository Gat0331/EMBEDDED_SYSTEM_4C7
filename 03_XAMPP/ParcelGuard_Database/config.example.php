<?php
// EDIT HERE manually in Notepad or VS Code.
// Direct AP: 192.168.4.1. For FTTH, enter actual ROUTER IP from ESP32 Serial Monitor.
const ESP_IP = '192.168.4.1';
const ESP_USER = 'parcelguard_owner';
const ESP_PASS = 'CHANGE_API_PASSWORD';
// Local PHP dashboard authentication (change these separately when desired).
const OWNER_USER = 'parcelguard_owner';
const OWNER_PASS = 'CHANGE_OWNER_PASSWORD';
const DB_HOST = '127.0.0.1';
const DB_PORT = 3306;
const DB_NAME = 'parcelguard';
const DB_USER = 'root';
const DB_PASS = ''; // XAMPP default; use your actual password if changed.
const LOG_INTERVAL = 180; // seconds
