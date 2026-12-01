-- ============================================================
-- 实验3  QtSQL 数据库模块与 View-Model 结构的使用
-- 医院诊疗系统用户信息管理  —— 数据库建表脚本
-- 数据库：MySQL 8.0   字符集：utf8mb4
-- 使用方法：在 Navicat 中新建数据库 clinic，然后运行本脚本
--          （或在命令行执行：mysql -uroot -p < clinic.sql）
-- ============================================================

DROP DATABASE IF EXISTS `clinic`;
CREATE DATABASE `clinic` DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE `clinic`;

-- ------------------------------------------------------------
-- 用户表：登录校验用
-- ------------------------------------------------------------
CREATE TABLE `user` (
  `ID`        VARCHAR(32)  NOT NULL                COMMENT '用户唯一标识',
  `FULLNAME`  VARCHAR(20)  NOT NULL                COMMENT '用户姓名',
  `USERNAME`  VARCHAR(20)  NOT NULL                COMMENT '登录账号',
  `PASSWORD`  VARCHAR(32)  NOT NULL                COMMENT '登录密码',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `uk_user_username` (`USERNAME`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='系统用户表';

-- ------------------------------------------------------------
-- 患者表：患者信息增删改查
-- 说明：实验指导书给出的字段类型为 text，过长且无法约束数据，
--       此处按实际业务把字段长度调整到合适大小，并用整型/
--       定点数/日期类型代替 text，便于校验与统计。
-- ------------------------------------------------------------
CREATE TABLE `patient` (
  `ID`               VARCHAR(32)     NOT NULL           COMMENT '患者编号（主键，如 P0001）',
  `ID_CARD`          VARCHAR(18)     NOT NULL           COMMENT '身份证号（18位，唯一）',
  `NAME`             VARCHAR(20)     NOT NULL           COMMENT '姓名',
  `SEX`              TINYINT         NOT NULL DEFAULT 1 COMMENT '性别：1-男 2-女',
  `DOB`              DATE            DEFAULT NULL       COMMENT '出生日期',
  `HEIGHT`           DECIMAL(5,1)    DEFAULT NULL       COMMENT '身高（cm）',
  `WEIGHT`           DECIMAL(5,1)    DEFAULT NULL       COMMENT '体重（kg）',
  `MOBILEPHONE`      VARCHAR(15)     DEFAULT NULL       COMMENT '手机号',
  `AGE`              TINYINT UNSIGNED DEFAULT NULL      COMMENT '年龄',
  `CREATEDTIMESTAMP` DATETIME        NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `uk_patient_id_card` (`ID_CARD`),
  KEY `idx_patient_name` (`NAME`),
  KEY `idx_patient_mobile` (`MOBILEPHONE`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='患者信息表';

-- ------------------------------------------------------------
-- 初始数据：登录账号
-- ------------------------------------------------------------
INSERT INTO `user` (`ID`, `FULLNAME`, `USERNAME`, `PASSWORD`) VALUES
('U0001', '系统管理员', 'admin',    '123456'),
('U0002', '李医生',   'doctor01', '123456'),
('U0003', '护士小王', 'nurse01',  '123456');

-- ------------------------------------------------------------
-- 初始数据：患者
-- ------------------------------------------------------------
INSERT INTO `patient`
(`ID`, `ID_CARD`, `NAME`, `SEX`, `DOB`, `HEIGHT`, `WEIGHT`, `MOBILEPHONE`, `AGE`, `CREATEDTIMESTAMP`) VALUES
('P0001', '440101198503121234', '张伟', 1, '1985-03-12', 175.5, 70.0, '13800138001', 41, '2026-11-20 09:15:00'),
('P0002', '440101199007252345', '王芳', 2, '1990-07-25', 162.0, 52.5, '13900139002', 36, '2026-11-20 09:20:00'),
('P0003', '440101197811033456', '李强', 1, '1978-11-03', 172.0, 75.0, '13700137003', 48, '2026-11-20 09:26:00'),
('P0004', '440101199505184567', '刘洋', 1, '1995-05-18', 180.2, 68.4, '13600136004', 31, '2026-11-21 10:02:00'),
('P0005', '440101200102095678', '陈静', 2, '2001-02-09', 158.6, 48.0, '13500135005', 25, '2026-11-21 10:08:00'),
('P0006', '440101198809306789', '杨帆', 1, '1988-09-30', 168.0, 72.3, '13400134006', 38, '2026-11-21 10:15:00'),
('P0007', '440101199312147890', '赵敏', 2, '1993-12-14', 165.5, 55.0, '13300133007', 32, '2026-11-22 14:30:00'),
('P0008', '440101198204218901', '周涛', 1, '1982-04-21', 176.0, 80.5, '13200132008', 44, '2026-11-22 14:36:00'),
('P0009', '440101199808069012', '吴倩', 2, '1998-08-06', 160.0, 50.2, '13100131009', 28, '2026-11-23 08:45:00'),
('P0010', '440101199101270123', '孙磊', 1, '1991-01-27', 173.5, 69.8, '13000130010', 35, '2026-11-23 08:52:00');
