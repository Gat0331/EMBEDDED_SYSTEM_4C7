-- ParcelGuard V6 COMPLETE DATABASE
-- Fresh installation: import this ONE file in phpMyAdmin.
-- This script creates the database and all tables required by the PHP dashboard,
-- sensor logging, cumulative verified runtime, sleep/status history, and Box History.
-- It does not insert fabricated sensor readings or operating hours.

CREATE DATABASE IF NOT EXISTS parcelguard
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE parcelguard;

-- 1. Sensor snapshots (saved every configured logging interval in AUTO mode)
CREATE TABLE IF NOT EXISTS sensor_logs (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  recorded_at DATETIME NOT NULL,
  grams DECIMAL(9,1) NULL,
  weight_sensor VARCHAR(40) NOT NULL,
  ir VARCHAR(32) NOT NULL,
  door_closed VARCHAR(32) NOT NULL,
  box VARCHAR(32) NOT NULL,
  lock_on VARCHAR(32) NOT NULL,
  buzzer VARCHAR(32) NOT NULL,
  green VARCHAR(32) NOT NULL,
  red VARCHAR(32) NOT NULL,
  tries TINYINT UNSIGNED NOT NULL DEFAULT 0,
  alarm VARCHAR(32) NOT NULL,
  rfid VARCHAR(32) NOT NULL,
  keypad VARCHAR(32) NOT NULL,
  lcd VARCHAR(32) NOT NULL,
  hx VARCHAR(32) NOT NULL,
  cal VARCHAR(32) NOT NULL,
  zero_ready VARCHAR(32) NOT NULL,
  cards TINYINT UNSIGNED NOT NULL DEFAULT 0,
  rider_active VARCHAR(32) NOT NULL,
  lcd_enabled VARCHAR(32) NOT NULL,
  PRIMARY KEY (id),
  KEY idx_sensor_logs_recorded_at (recorded_at)
) ENGINE=InnoDB;

-- 2. Sleep intervals
CREATE TABLE IF NOT EXISTS sleep_logs (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  started_at DATETIME NOT NULL,
  ended_at DATETIME NULL,
  duration_seconds BIGINT UNSIGNED NULL,
  PRIMARY KEY (id),
  KEY idx_sleep_started_at (started_at),
  KEY idx_sleep_ended_at (ended_at)
) ENGINE=InnoDB;

-- 3. Current persistence state used by the PHP logger
CREATE TABLE IF NOT EXISTS device_state (
  id TINYINT UNSIGNED NOT NULL,
  last_saved DATETIME NULL,
  open_sleep_id BIGINT UNSIGNED NULL,
  PRIMARY KEY (id)
) ENGINE=InnoDB;

INSERT IGNORE INTO device_state (id, last_saved, open_sleep_id)
VALUES (1, NULL, NULL);

-- 4. Device status transition history
CREATE TABLE IF NOT EXISTS status_logs (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  observed_at DATETIME NOT NULL,
  state VARCHAR(24) NOT NULL,
  PRIMARY KEY (id),
  KEY idx_status_observed_at (observed_at)
) ENGINE=InnoDB;

-- 5. Endurance testing sessions (cumulative target: 36 verified operating hours)
CREATE TABLE IF NOT EXISTS testing_sessions (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  started_at DATETIME NOT NULL,
  ended_at DATETIME NULL,
  verified_seconds BIGINT UNSIGNED NOT NULL DEFAULT 0,
  status VARCHAR(16) NOT NULL DEFAULT 'ACTIVE',
  PRIMARY KEY (id),
  KEY idx_testing_started_at (started_at),
  KEY idx_testing_status (status)
) ENGINE=InnoDB;

-- 6. Cumulative runtime summary; starts at zero, never pre-filled
CREATE TABLE IF NOT EXISTS device_runtime (
  id TINYINT UNSIGNED NOT NULL,
  total_verified_seconds BIGINT UNSIGNED NOT NULL DEFAULT 0,
  active_session_id BIGINT UNSIGNED NULL,
  last_heartbeat_at DATETIME NULL,
  last_heartbeat_valid TINYINT(1) NOT NULL DEFAULT 0,
  PRIMARY KEY (id)
) ENGINE=InnoDB;

INSERT IGNORE INTO device_runtime
  (id, total_verified_seconds, active_session_id, last_heartbeat_at, last_heartbeat_valid)
VALUES (1, 0, NULL, NULL, 0);

-- 7. Runtime evidence. A foreign key ties every heartbeat to a testing session.
CREATE TABLE IF NOT EXISTS runtime_heartbeats (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  session_id BIGINT UNSIGNED NOT NULL,
  observed_at DATETIME NOT NULL,
  device_state VARCHAR(32) NOT NULL,
  nano_online TINYINT(1) NOT NULL DEFAULT 0,
  sleeping TINYINT(1) NOT NULL DEFAULT 0,
  mode VARCHAR(16) NOT NULL,
  seconds_added SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  gap_seconds INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (id),
  KEY idx_runtime_session_observed (session_id, observed_at),
  CONSTRAINT fk_runtime_session
    FOREIGN KEY (session_id) REFERENCES testing_sessions(id)
    ON DELETE CASCADE
) ENGINE=InnoDB;

-- 8. Parcel event history: actual observed placement and collection events
CREATE TABLE IF NOT EXISTS box_history (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  recorded_at DATETIME NOT NULL,
  event_type VARCHAR(32) NOT NULL,
  grams DECIMAL(9,1) NULL,
  door_closed VARCHAR(16) NOT NULL DEFAULT 'Unknown',
  parcel_status VARCHAR(16) NOT NULL DEFAULT 'Unknown',
  PRIMARY KEY (id),
  KEY idx_box_history_recorded_at (recorded_at),
  KEY idx_box_history_event_type (event_type)
) ENGINE=InnoDB;

-- 9. Last observed box state used to detect transitions (1=Available, 2=Occupied)
CREATE TABLE IF NOT EXISTS box_state_tracker (
  id TINYINT UNSIGNED NOT NULL,
  last_box_state TINYINT NULL,
  PRIMARY KEY (id)
) ENGINE=InnoDB;

INSERT IGNORE INTO box_state_tracker (id, last_box_state)
VALUES (1, NULL);

-- Compatibility migration for earlier V3 sensor_logs tables.
-- Add weight_sensor only when it is not already present.
SET @has_weight_sensor = (
  SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE()
    AND TABLE_NAME = 'sensor_logs'
    AND COLUMN_NAME = 'weight_sensor'
);
SET @sql_add_weight_sensor = IF(
  @has_weight_sensor = 0,
  "ALTER TABLE sensor_logs ADD COLUMN weight_sensor VARCHAR(40) NOT NULL DEFAULT 'Weight unavailable' AFTER grams",
  "SELECT 'weight_sensor already exists' AS migration_note"
);
PREPARE stmt_add_weight_sensor FROM @sql_add_weight_sensor;
EXECUTE stmt_add_weight_sensor;
DEALLOCATE PREPARE stmt_add_weight_sensor;

-- Normalize legacy numeric sensor states to the text values expected by the current dashboard.
ALTER TABLE sensor_logs
  MODIFY COLUMN ir VARCHAR(32) NOT NULL,
  MODIFY COLUMN door_closed VARCHAR(32) NOT NULL,
  MODIFY COLUMN box VARCHAR(32) NOT NULL,
  MODIFY COLUMN lock_on VARCHAR(32) NOT NULL,
  MODIFY COLUMN buzzer VARCHAR(32) NOT NULL,
  MODIFY COLUMN green VARCHAR(32) NOT NULL,
  MODIFY COLUMN red VARCHAR(32) NOT NULL,
  MODIFY COLUMN alarm VARCHAR(32) NOT NULL,
  MODIFY COLUMN rfid VARCHAR(32) NOT NULL,
  MODIFY COLUMN keypad VARCHAR(32) NOT NULL,
  MODIFY COLUMN lcd VARCHAR(32) NOT NULL,
  MODIFY COLUMN hx VARCHAR(32) NOT NULL,
  MODIFY COLUMN cal VARCHAR(32) NOT NULL,
  MODIFY COLUMN zero_ready VARCHAR(32) NOT NULL,
  MODIFY COLUMN rider_active VARCHAR(32) NOT NULL,
  MODIFY COLUMN lcd_enabled VARCHAR(32) NOT NULL;

UPDATE sensor_logs SET
  weight_sensor = CASE
    WHEN grams IS NULL OR grams < 0 THEN 'Weight unavailable'
    ELSE CONCAT(CAST(ROUND(grams/1000,3) AS DECIMAL(12,3)), ' kg / 5 kg')
  END,
  ir = CASE ir WHEN '0' THEN 'Clear' WHEN '1' THEN 'Detected' ELSE ir END,
  door_closed = CASE door_closed WHEN '0' THEN 'Open' WHEN '1' THEN 'Closed' ELSE door_closed END,
  box = CASE box WHEN '0' THEN 'Unknown' WHEN '1' THEN 'Available' WHEN '2' THEN 'Occupied' ELSE box END,
  lock_on = CASE lock_on WHEN '0' THEN 'OFF' WHEN '1' THEN 'Energized' ELSE lock_on END,
  buzzer = CASE buzzer WHEN '0' THEN 'OFF' WHEN '1' THEN 'ON' ELSE buzzer END,
  green = CASE green WHEN '0' THEN 'OFF' WHEN '1' THEN 'ON' ELSE green END,
  red = CASE red WHEN '0' THEN 'OFF' WHEN '1' THEN 'ON' ELSE red END,
  alarm = CASE alarm WHEN '0' THEN 'OFF' WHEN '1' THEN 'ON' ELSE alarm END,
  rfid = CASE rfid WHEN '0' THEN 'Error' WHEN '1' THEN 'Online' ELSE rfid END,
  keypad = CASE keypad WHEN '0' THEN 'Error' WHEN '1' THEN 'Online' ELSE keypad END,
  lcd = CASE lcd WHEN '0' THEN 'Error' WHEN '1' THEN 'Online' ELSE lcd END,
  hx = CASE hx WHEN '0' THEN 'Error' WHEN '1' THEN 'Online' ELSE hx END,
  cal = CASE cal WHEN '0' THEN 'Estimated' WHEN '1' THEN 'Reference calibrated' ELSE cal END,
  zero_ready = CASE zero_ready WHEN '0' THEN 'Not ready' WHEN '1' THEN 'Ready' ELSE zero_ready END,
  rider_active = CASE rider_active WHEN '0' THEN 'No active code' WHEN '1' THEN 'Active code' ELSE keypad END,
  lcd_enabled = CASE lcd_enabled WHEN '0' THEN 'OFF' WHEN '1' THEN 'ON' ELSE lcd_enabled END;

-- ParcelGuard V6.2 account authentication.


-- All ParcelGuard database objects are now included in this one file.


-- ParcelGuard V6.3.0 authentication add-on
CREATE TABLE IF NOT EXISTS users (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  name VARCHAR(80) NOT NULL,
  surname VARCHAR(80) NOT NULL,
  email VARCHAR(190) NOT NULL,
  username VARCHAR(32) NOT NULL,
  password_hash VARCHAR(255) NOT NULL,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (id),
  UNIQUE KEY uq_users_email (email),
  UNIQUE KEY uq_users_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS auth_sessions (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  user_id BIGINT UNSIGNED NOT NULL,
  token_hash CHAR(64) NOT NULL,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  expires_at DATETIME NOT NULL,
  last_seen_at DATETIME NULL,
  PRIMARY KEY (id),
  UNIQUE KEY uq_auth_token_hash (token_hash),
  KEY idx_auth_user (user_id),
  KEY idx_auth_expiry (expires_at),
  CONSTRAINT fk_auth_sessions_user FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
