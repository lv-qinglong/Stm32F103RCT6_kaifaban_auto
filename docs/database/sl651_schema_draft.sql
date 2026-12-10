-- SL651 中心站库表草稿（MySQL 8）
-- 详细设计见：SL651_库表设计方案.md
-- 说明：此文件为评审用草案，实施前按实际库类型与分区策略调整。

SET NAMES utf8mb4;

-- ========== L1 协议字典 ==========

CREATE TABLE IF NOT EXISTS dict_station_type (
  type_code   CHAR(1) PRIMARY KEY COMMENT 'ASCII分类码 P/H/K/...',
  type_hex    TINYINT UNSIGNED NOT NULL COMMENT 'HEX分类码',
  name_cn     VARCHAR(32) NOT NULL,
  info_desc   VARCHAR(255) NULL
) COMMENT='附录A 遥测站分类码';

CREATE TABLE IF NOT EXISTS dict_func_code (
  func_code   TINYINT UNSIGNED PRIMARY KEY,
  name_cn     VARCHAR(64) NOT NULL,
  direction   VARCHAR(16) NULL COMMENT 'UP/DOWN/BOTH',
  remark      VARCHAR(255) NULL
) COMMENT='附录B 功能码';

CREATE TABLE IF NOT EXISTS dict_element (
  element_id    SMALLINT UNSIGNED PRIMARY KEY COMMENT 'HEX引导符',
  ascii_code    VARCHAR(16) NOT NULL,
  name_cn       VARCHAR(64) NOT NULL,
  unit          VARCHAR(32) NULL,
  value_pattern VARCHAR(32) NULL,
  scale         TINYINT NOT NULL DEFAULT 0,
  group_code    VARCHAR(32) NOT NULL,
  is_series     TINYINT NOT NULL DEFAULT 0,
  remark        VARCHAR(255) NULL,
  UNIQUE KEY uk_ascii (ascii_code),
  KEY idx_group (group_code)
) COMMENT='附录C 要素标识符';

CREATE TABLE IF NOT EXISTS dict_event_code (
  erc_code    TINYINT UNSIGNED PRIMARY KEY,
  name_cn     VARCHAR(64) NOT NULL
) COMMENT='表82 事件记录ERC';

-- ========== L2 主数据 ==========

CREATE TABLE IF NOT EXISTS station (
  station_id   BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_addr VARCHAR(16) NOT NULL,
  station_code VARCHAR(32) NULL,
  station_name VARCHAR(64) NOT NULL,
  station_type CHAR(1) NOT NULL,
  admin_code   CHAR(6) NULL,
  lng          DECIMAL(10,6) NULL,
  lat          DECIMAL(10,6) NULL,
  status       TINYINT NOT NULL DEFAULT 1,
  created_at   DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at   DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  UNIQUE KEY uk_addr (station_addr),
  KEY idx_type (station_type),
  CONSTRAINT fk_station_type FOREIGN KEY (station_type) REFERENCES dict_station_type(type_code)
) COMMENT='测站档案';

CREATE TABLE IF NOT EXISTS rtu_device (
  rtu_id         BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id     BIGINT NOT NULL,
  password_hash  VARCHAR(128) NULL,
  fw_version     VARCHAR(64) NULL,
  comm_id        VARCHAR(64) NULL,
  work_mode      TINYINT NULL COMMENT '1自报 2自报确认 3查询应答 4调试',
  last_online_at DATETIME(3) NULL,
  created_at     DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at     DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  UNIQUE KEY uk_station (station_id),
  CONSTRAINT fk_rtu_station FOREIGN KEY (station_id) REFERENCES station(station_id)
) COMMENT='遥测终端';

CREATE TABLE IF NOT EXISTS sensor_channel (
  channel_id         BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id         BIGINT NOT NULL,
  channel_no         TINYINT NOT NULL DEFAULT 1,
  element_id         SMALLINT UNSIGNED NOT NULL,
  sensor_model       VARCHAR(64) NULL,
  protocol           VARCHAR(32) NULL,
  bus_addr           VARCHAR(32) NULL,
  install_depth_cm   INT NULL,
  resolution         VARCHAR(32) NULL,
  enabled            TINYINT NOT NULL DEFAULT 1,
  remark             VARCHAR(255) NULL,
  UNIQUE KEY uk_st_ch_el (station_id, channel_no, element_id),
  KEY idx_station (station_id),
  CONSTRAINT fk_ch_station FOREIGN KEY (station_id) REFERENCES station(station_id),
  CONSTRAINT fk_ch_element FOREIGN KEY (element_id) REFERENCES dict_element(element_id)
) COMMENT='可变传感器通道';

CREATE TABLE IF NOT EXISTS station_element_cap (
  station_id BIGINT NOT NULL,
  element_id SMALLINT UNSIGNED NOT NULL,
  enabled    TINYINT NOT NULL DEFAULT 1,
  source     VARCHAR(32) NOT NULL DEFAULT 'MANUAL',
  updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (station_id, element_id),
  CONSTRAINT fk_cap_station FOREIGN KEY (station_id) REFERENCES station(station_id),
  CONSTRAINT fk_cap_element FOREIGN KEY (element_id) REFERENCES dict_element(element_id)
) COMMENT='站采集要素能力';

CREATE TABLE IF NOT EXISTS station_element_mask (
  station_id BIGINT PRIMARY KEY,
  a1 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a2 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a3 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a4 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a5 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a6 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a7 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  a8 TINYINT UNSIGNED NOT NULL DEFAULT 0,
  raw_hex    VARCHAR(32) NULL,
  updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  CONSTRAINT fk_mask_station FOREIGN KEY (station_id) REFERENCES station(station_id)
) COMMENT='附录D.2 采集要素原始位图';

CREATE TABLE IF NOT EXISTS station_run_cfg_hot (
  station_id           BIGINT PRIMARY KEY,
  report_interval_h    TINYINT NULL COMMENT '定时报间隔小时',
  add_report_interval_m TINYINT NULL COMMENT '加报间隔分钟',
  rain_day_start_h     TINYINT NULL,
  sample_interval_s    INT NULL,
  water_store_interval_m TINYINT NULL,
  rain_resolution_mm   DECIMAL(4,1) NULL,
  water_resolution_cm  DECIMAL(4,1) NULL,
  rain_add_threshold_mm TINYINT NULL,
  water_base_1         DECIMAL(10,3) NULL,
  water_base_2         DECIMAL(10,3) NULL,
  water_base_3         DECIMAL(10,3) NULL,
  water_base_4         DECIMAL(10,3) NULL,
  water_base_5         DECIMAL(10,3) NULL,
  water_base_6         DECIMAL(10,3) NULL,
  water_base_7         DECIMAL(10,3) NULL,
  water_base_8         DECIMAL(10,3) NULL,
  water_corr_1         DECIMAL(8,3) NULL,
  water_corr_2         DECIMAL(8,3) NULL,
  water_corr_3         DECIMAL(8,3) NULL,
  water_corr_4         DECIMAL(8,3) NULL,
  water_corr_5         DECIMAL(8,3) NULL,
  water_corr_6         DECIMAL(8,3) NULL,
  water_corr_7         DECIMAL(8,3) NULL,
  water_corr_8         DECIMAL(8,3) NULL,
  updated_at           DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  CONSTRAINT fk_run_hot_station FOREIGN KEY (station_id) REFERENCES station(station_id)
) COMMENT='常用运行参数宽表';

CREATE TABLE IF NOT EXISTS station_param_kv (
  station_id  BIGINT NOT NULL,
  param_id    SMALLINT UNSIGNED NOT NULL COMMENT '附录D引导符',
  value_num   DECIMAL(18,6) NULL,
  value_text  VARCHAR(255) NULL,
  msg_id      BIGINT NULL,
  updated_at  DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (station_id, param_id),
  CONSTRAINT fk_param_station FOREIGN KEY (station_id) REFERENCES station(station_id)
) COMMENT='运行/基本配置全量KV';

-- ========== L3 原始报文 ==========

CREATE TABLE IF NOT EXISTS msg_raw (
  msg_id       BIGINT PRIMARY KEY AUTO_INCREMENT,
  direction    CHAR(2) NOT NULL COMMENT 'UP/DN',
  station_addr VARCHAR(16) NOT NULL,
  center_addr  TINYINT UNSIGNED NULL,
  func_code    TINYINT UNSIGNED NOT NULL,
  serial_no    INT UNSIGNED NULL,
  send_time    DATETIME NULL,
  encoding     VARCHAR(16) NOT NULL,
  frame_hex    MEDIUMTEXT NOT NULL,
  crc_ok       TINYINT NOT NULL,
  recv_at      DATETIME(3) NOT NULL,
  KEY idx_station_time (station_addr, recv_at),
  KEY idx_func_time (func_code, recv_at)
) COMMENT='原始报文';

CREATE TABLE IF NOT EXISTS msg_parse_log (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  msg_id       BIGINT NOT NULL,
  parse_ok     TINYINT NOT NULL,
  error_msg    VARCHAR(255) NULL,
  element_list VARCHAR(512) NULL COMMENT '解析出的要素清单',
  parsed_at    DATETIME(3) NOT NULL,
  KEY idx_msg (msg_id),
  CONSTRAINT fk_parse_msg FOREIGN KEY (msg_id) REFERENCES msg_raw(msg_id)
) COMMENT='报文解析日志';

-- ========== L4 观测事实 ==========

CREATE TABLE IF NOT EXISTS obs_point (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  element_id   SMALLINT UNSIGNED NOT NULL,
  channel_no   TINYINT NOT NULL DEFAULT 0,
  obs_time     DATETIME(3) NOT NULL,
  recv_time    DATETIME(3) NOT NULL,
  value_num    DECIMAL(18,6) NULL,
  value_text   VARCHAR(512) NULL,
  quality      TINYINT NOT NULL DEFAULT 0 COMMENT '0正常 1非法 2估测 3修正',
  func_code    TINYINT UNSIGNED NOT NULL,
  msg_id       BIGINT NULL,
  step_code    VARCHAR(8) NULL,
  UNIQUE KEY uk_obs (station_id, element_id, channel_no, obs_time, func_code),
  KEY idx_st_el_time (station_id, element_id, obs_time),
  KEY idx_msg (msg_id)
) COMMENT='通用要素观测事实';

CREATE TABLE IF NOT EXISTS obs_rain (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  obs_time     DATETIME(3) NOT NULL,
  pj           DECIMAL(8,1) NULL COMMENT '当前降水量',
  pt           DECIMAL(9,1) NULL COMMENT '累计降水量',
  p1           DECIMAL(8,1) NULL,
  pd           DECIMAL(8,1) NULL,
  quality      TINYINT NOT NULL DEFAULT 0,
  func_code    TINYINT UNSIGNED NOT NULL,
  msg_id       BIGINT NULL,
  UNIQUE KEY uk_rain (station_id, obs_time, func_code),
  KEY idx_st_time (station_id, obs_time)
) COMMENT='雨量专题';

CREATE TABLE IF NOT EXISTS obs_water_level (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  channel_no   TINYINT NOT NULL COMMENT '1~8',
  obs_time     DATETIME(3) NOT NULL,
  z            DECIMAL(10,3) NULL,
  quality      TINYINT NOT NULL DEFAULT 0,
  func_code    TINYINT UNSIGNED NOT NULL,
  msg_id       BIGINT NULL,
  UNIQUE KEY uk_wl (station_id, channel_no, obs_time, func_code),
  KEY idx_st_time (station_id, obs_time)
) COMMENT='水位专题';

CREATE TABLE IF NOT EXISTS obs_soil (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  obs_time     DATETIME(3) NOT NULL,
  m10          DECIMAL(5,1) NULL,
  m20          DECIMAL(5,1) NULL,
  m30          DECIMAL(5,1) NULL,
  m40          DECIMAL(5,1) NULL,
  m50          DECIMAL(5,1) NULL,
  m60          DECIMAL(5,1) NULL,
  m80          DECIMAL(5,1) NULL,
  m100         DECIMAL(5,1) NULL,
  quality      TINYINT NOT NULL DEFAULT 0,
  func_code    TINYINT UNSIGNED NOT NULL,
  msg_id       BIGINT NULL,
  UNIQUE KEY uk_soil (station_id, obs_time, func_code),
  KEY idx_st_time (station_id, obs_time)
) COMMENT='墒情专题';

CREATE TABLE IF NOT EXISTS obs_evap (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  obs_time     DATETIME(3) NOT NULL,
  ed           DECIMAL(6,1) NULL COMMENT '日蒸发量',
  ej           DECIMAL(6,1) NULL COMMENT '当前蒸发',
  quality      TINYINT NOT NULL DEFAULT 0,
  func_code    TINYINT UNSIGNED NOT NULL,
  msg_id       BIGINT NULL,
  UNIQUE KEY uk_evap (station_id, obs_time, func_code),
  KEY idx_st_time (station_id, obs_time)
) COMMENT='蒸发专题';

CREATE TABLE IF NOT EXISTS obs_velocity (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  obs_time     DATETIME(3) NOT NULL,
  vj           DECIMAL(8,3) NULL COMMENT '瞬时流速',
  va           DECIMAL(8,3) NULL COMMENT '断面平均流速',
  q            DECIMAL(12,3) NULL COMMENT '瞬时流量',
  quality      TINYINT NOT NULL DEFAULT 0,
  func_code    TINYINT UNSIGNED NOT NULL,
  msg_id       BIGINT NULL,
  UNIQUE KEY uk_vel (station_id, obs_time, func_code),
  KEY idx_st_time (station_id, obs_time)
) COMMENT='流速流量专题';

CREATE TABLE IF NOT EXISTS obs_hour_series (
  id           BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  hour_anchor  DATETIME NOT NULL COMMENT '小时锚点',
  series_type  VARCHAR(8) NOT NULL COMMENT 'DRP/DRZ1..DRZ8',
  channel_no   TINYINT NOT NULL DEFAULT 0,
  sample_count TINYINT NOT NULL DEFAULT 12,
  samples_json JSON NULL,
  raw_hex      VARCHAR(512) NULL,
  msg_id       BIGINT NULL,
  UNIQUE KEY uk_series (station_id, hour_anchor, series_type, channel_no),
  KEY idx_st_hour (station_id, hour_anchor)
) COMMENT='小时内5分钟组合数据';

-- ========== L5 缓存 / 状态 / 告警 ==========

CREATE TABLE IF NOT EXISTS station_latest (
  station_id BIGINT NOT NULL,
  element_id SMALLINT UNSIGNED NOT NULL,
  channel_no TINYINT NOT NULL DEFAULT 0,
  value_num  DECIMAL(18,6) NULL,
  obs_time   DATETIME(3) NOT NULL,
  quality    TINYINT NOT NULL DEFAULT 0,
  updated_at DATETIME(3) NOT NULL,
  PRIMARY KEY (station_id, element_id, channel_no)
) COMMENT='测站要素最新值';

CREATE TABLE IF NOT EXISTS station_status (
  station_id BIGINT PRIMARY KEY,
  status_raw INT UNSIGNED NULL COMMENT 'ZT 4字节',
  voltage_v  DECIMAL(6,2) NULL,
  updated_at DATETIME(3) NOT NULL,
  CONSTRAINT fk_status_station FOREIGN KEY (station_id) REFERENCES station(station_id)
) COMMENT='站状态与电源等';

CREATE TABLE IF NOT EXISTS alarm_rule (
  rule_id      BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NULL COMMENT '空=全局模板',
  element_id   SMALLINT UNSIGNED NOT NULL,
  channel_no   TINYINT NOT NULL DEFAULT 0,
  op           VARCHAR(8) NOT NULL COMMENT 'GT/LT/GE/LE/CHG',
  threshold    DECIMAL(18,6) NOT NULL,
  enabled      TINYINT NOT NULL DEFAULT 1,
  remark       VARCHAR(255) NULL
) COMMENT='告警规则';

CREATE TABLE IF NOT EXISTS alarm_event (
  alarm_id     BIGINT PRIMARY KEY AUTO_INCREMENT,
  station_id   BIGINT NOT NULL,
  element_id   SMALLINT UNSIGNED NOT NULL,
  channel_no   TINYINT NOT NULL DEFAULT 0,
  rule_id      BIGINT NULL,
  obs_time     DATETIME(3) NOT NULL,
  value_num    DECIMAL(18,6) NULL,
  level        TINYINT NOT NULL DEFAULT 1,
  status       TINYINT NOT NULL DEFAULT 0 COMMENT '0未确认 1已确认 2关闭',
  msg_id       BIGINT NULL,
  created_at   DATETIME(3) NOT NULL,
  KEY idx_st_time (station_id, created_at)
) COMMENT='告警事件';

-- ========== 种子数据：分类码 ==========

INSERT INTO dict_station_type (type_code, type_hex, name_cn, info_desc) VALUES
('P', 0x50, '降水', '降水;蒸发;气象'),
('H', 0x48, '河道', '降水;蒸发;河道水情;气象;水质'),
('K', 0x4B, '水库(湖泊)', '降水;蒸发;水库水情;气象;水质'),
('Z', 0x5A, '闸坝', '降水;蒸发;闸坝水情;气象;水质'),
('D', 0x44, '泵站', '降水;蒸发;泵站水情;气象;水质'),
('T', 0x54, '潮汐', '降水;蒸发;潮汐水情;气象'),
('M', 0x4D, '墒情', '降水;蒸发;墒情'),
('G', 0x47, '地下水', '埋深;水质;开采量'),
('Q', 0x51, '水质', '水质;流量;水位'),
('I', 0x49, '取水口', '水位;水质;水量;水压等'),
('O', 0x4F, '排水口', '水位;水质;水量;水压等')
ON DUPLICATE KEY UPDATE name_cn=VALUES(name_cn);

-- 常用要素（节选，完整集按附录C导入）
INSERT INTO dict_element (element_id, ascii_code, name_cn, unit, value_pattern, scale, group_code, is_series) VALUES
(0x06, 'ED', '日蒸发量', 'mm', 'N(5,1)', 1, 'EVAP', 0),
(0x07, 'EJ', '当前蒸发', 'mm', 'N(5,1)', 1, 'EVAP', 0),
(0x10, 'M10', '10厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x11, 'M20', '20厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x12, 'M30', '30厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x13, 'M40', '40厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x14, 'M50', '50厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x15, 'M60', '60厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x16, 'M80', '80厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x17, 'M100', '100厘米土壤含水量', '%', 'N(4,1)', 1, 'SOIL', 0),
(0x1A, 'P1', '1小时时段降水量', 'mm', 'N(5,1)', 1, 'RAIN', 0),
(0x1F, 'PD', '日降水量', 'mm', 'N(5,1)', 1, 'RAIN', 0),
(0x20, 'PJ', '当前降水量', 'mm', 'N(5,1)', 1, 'RAIN', 0),
(0x22, 'PN05', '5分钟时段降水量', 'mm', 'N(5,1)', 1, 'RAIN', 0),
(0x26, 'PT', '降水量累计值', 'mm', 'N(6,1)', 1, 'RAIN', 0),
(0x27, 'Q', '瞬时流量', 'm3/s', 'N(9,3)', 3, 'FLOW_VELOCITY', 0),
(0x36, 'VA', '断面平均流速', 'm/s', 'N(5,3)', 3, 'FLOW_VELOCITY', 0),
(0x37, 'VJ', '当前瞬时流速', 'm/s', 'N(5,3)', 3, 'FLOW_VELOCITY', 0),
(0x39, 'Z', '瞬时河道水位/潮位', 'm', 'N(7,3)', 3, 'WATER_LEVEL', 0),
(0x3A, 'ZB', '库闸站下水位', 'm', 'N(7,3)', 3, 'WATER_LEVEL', 0),
(0x3B, 'ZU', '库闸站上水位', 'm', 'N(7,3)', 3, 'WATER_LEVEL', 0),
(0xF4, 'DRP', '1小时内每5分钟时段雨量', '0.1mm', '12B HEX', 1, 'RAIN', 1),
(0xF5, 'DRZ1', '1小时内5分钟相对水位1', '0.01m', '24B HEX', 2, 'WATER_LEVEL', 1)
ON DUPLICATE KEY UPDATE name_cn=VALUES(name_cn);
