/*
 Navicat Premium Data Transfer

 Source Server         : MBrightenErOCT_DB
 Source Server Type    : MySQL
 Source Server Version : 80019 (8.0.19)
 Source Host           : 127.0.0.1:3306
 Source Schema         : user_manager_hx_template

 Target Server Type    : MySQL
 Target Server Version : 80019 (8.0.19)
 File Encoding         : 65001

 Date: 05/02/2026 18:05:06
*/

SET NAMES utf8mb4;
SET FOREIGN_KEY_CHECKS = 0;

-- ----------------------------
-- Table structure for disease_type
-- ----------------------------
DROP TABLE IF EXISTS `disease_type`;
CREATE TABLE `disease_type`  (
  `disease_id` int NOT NULL,
  `name` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NOT NULL,
  PRIMARY KEY (`disease_id`) USING BTREE
) ENGINE = InnoDB CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '疾病类型表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of disease_type
-- ----------------------------
INSERT INTO `disease_type` VALUES (0, '');
INSERT INTO `disease_type` VALUES (1, '青光眼');
INSERT INTO `disease_type` VALUES (2, '眼底出血');
INSERT INTO `disease_type` VALUES (3, '白内障');
INSERT INTO `disease_type` VALUES (4, '老花眼');

-- ----------------------------
-- Table structure for doctor
-- ----------------------------
DROP TABLE IF EXISTS `doctor`;
CREATE TABLE `doctor`  (
  `docor_id` int NOT NULL AUTO_INCREMENT,
  `name` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NOT NULL,
  `status` tinyint NULL DEFAULT 1,
  PRIMARY KEY (`docor_id`) USING BTREE
) ENGINE = InnoDB AUTO_INCREMENT = 21 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '医生信息表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of doctor
-- ----------------------------
INSERT INTO `doctor` VALUES (1, '陆雪梅', 1);
INSERT INTO `doctor` VALUES (2, '邹喜', 1);
INSERT INTO `doctor` VALUES (3, '高明明', 1);
INSERT INTO `doctor` VALUES (4, '陈建', 1);
INSERT INTO `doctor` VALUES (5, '李晓东', 1);
INSERT INTO `doctor` VALUES (6, '杨梅', 1);
INSERT INTO `doctor` VALUES (7, '王海', 1);
INSERT INTO `doctor` VALUES (8, '周静', 1);
INSERT INTO `doctor` VALUES (9, '赵平', 1);
INSERT INTO `doctor` VALUES (10, '吴超', 1);
INSERT INTO `doctor` VALUES (11, '罗雪', 1);
INSERT INTO `doctor` VALUES (12, '刘娟', 1);
INSERT INTO `doctor` VALUES (13, '韩磊', 1);
INSERT INTO `doctor` VALUES (14, '曾仕强', 1);
INSERT INTO `doctor` VALUES (15, '钟露', 1);
INSERT INTO `doctor` VALUES (16, '唐勇', 1);
INSERT INTO `doctor` VALUES (17, '宋瑶', 1);
INSERT INTO `doctor` VALUES (18, '姚进', 1);
INSERT INTO `doctor` VALUES (19, '李健', 1);
INSERT INTO `doctor` VALUES (20, '钟灿', 1);

-- ----------------------------
-- Table structure for exam_item
-- ----------------------------
DROP TABLE IF EXISTS `exam_item`;
CREATE TABLE `exam_item`  (
  `exam_item_id` int NOT NULL AUTO_INCREMENT,
  `name` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NOT NULL,
  `mode` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `length_a` decimal(10, 2) NULL DEFAULT NULL,
  `width_b` decimal(10, 2) NULL DEFAULT NULL,
  `num_ascan` int UNSIGNED NULL DEFAULT NULL,
  `num_bscan` int UNSIGNED NULL DEFAULT NULL,
  `bscan_repeat` int UNSIGNED NULL DEFAULT 1,
  `bscan_step` int NULL DEFAULT 1 COMMENT 'Y轴几次完成扫描（分块）',
  `x_range_v` decimal(10, 2) NULL DEFAULT NULL,
  `y_range_v` decimal(10, 2) NULL DEFAULT NULL,
  `image_ratio_x` decimal(6, 2) NULL DEFAULT 1.00 COMMENT '图片X比例',
  `image_ratio_y` decimal(6, 2) NULL DEFAULT 1.00 COMMENT '图片Y比例',
  PRIMARY KEY (`exam_item_id`) USING BTREE,
  UNIQUE INDEX `name`(`name` ASC) USING BTREE
) ENGINE = InnoDB AUTO_INCREMENT = 21 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '扫描模式表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of exam_item
-- ----------------------------
INSERT INTO `exam_item` VALUES (1, '单线', 'single', 20.00, 16.50, 1024, 0, 150, 1, 17.00, 17.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (2, '十字', 'cross', 20.00, 16.50, 1024, 1024, 40, 1, 17.00, 17.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (3, '辐射', 'scatter', 11.50, 9.50, 1024, 32, 20, 1, 10.00, 10.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (4, '网格', 'grid', 11.50, 9.50, 1024, 80, 5, 1, 10.00, 8.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (5, '栅格', 'grid', 20.00, 9.50, 1024, 100, 1, 1, 17.00, 10.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (6, 'ONH', '3D', 17.00, 11.00, 1024, 800, 1, 1, 14.50, 11.50, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (7, 'GMA', '3D', 17.00, 11.00, 1300, 1200, 1, 6, 14.50, 11.50, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (8, '黄斑容积', '3D', 20.00, 16.50, 800, 800, 1, 1, 17.00, 17.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (9, '3D视盘', '3D', 20.00, 16.50, 1024, 1024, 1, 1, 17.00, 17.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (10, '3D黄斑', '3D', 17.00, 11.00, 1024, 1200, 1, 6, 14.50, 11.50, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (16, '黄斑OCTA', '3D', 8.00, 6.50, 800, 800, 3, 1, 7.00, 7.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (17, '视神经OCTA', '3D', 8.00, 6.50, 800, 800, 3, 1, 7.00, 7.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (18, 'OCTA-12*12', '3D', 14.00, 12.00, 1024, 1024, 3, 1, 12.00, 12.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (19, 'OCTA-17*6', '3D', 20.00, 6.00, 1280, 640, 3, 1, 17.00, 6.00, 1.00, 0.37);
INSERT INTO `exam_item` VALUES (20, 'OCT17*17*2-12mm', '3D', 20.00, 16.50, 1024, 1024, 1, 2, 17.00, 17.00, 1.00, 0.37);

-- ----------------------------
-- Table structure for exam_record
-- ----------------------------
DROP TABLE IF EXISTS `exam_record`;
CREATE TABLE `exam_record`  (
  `record_id` int NOT NULL AUTO_INCREMENT COMMENT '检查记录ID',
  `mode_id` int NOT NULL,
  `exam_id` int NOT NULL COMMENT '检测单ID',
  `exam_time` datetime NOT NULL COMMENT '检测时间',
  `eye_type` tinyint NULL DEFAULT NULL COMMENT '屈光不正眼',
  `original_file_path` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL COMMENT '原始文件路径',
  `quality_score` int NULL DEFAULT NULL COMMENT '质控评分',
  `record_index` int NULL DEFAULT NULL,
  `migration_status` tinyint NOT NULL DEFAULT 0 COMMENT '迁移状态：0=未迁移，1=已迁移，2=迁移中，3=失败',
  `comment` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL COMMENT '备注',
  `is_fixed` int NULL DEFAULT NULL COMMENT '是否固视',
  PRIMARY KEY (`record_id`) USING BTREE,
  INDEX `fk_examrecord_exam_report`(`exam_id` ASC) USING BTREE,
  INDEX `fk_examrecord_exam_item`(`mode_id` ASC) USING BTREE,
  CONSTRAINT `fk_examrecord_exam_item` FOREIGN KEY (`mode_id`) REFERENCES `exam_item` (`exam_item_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_examrecord_exam_report` FOREIGN KEY (`exam_id`) REFERENCES `exam_report` (`exam_id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `chk_examrecord_eye_type` CHECK (`eye_type` in (0,1))
) ENGINE = InnoDB AUTO_INCREMENT = 6496 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '检测记录表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of exam_record
-- ----------------------------
INSERT INTO `exam_record` VALUES (6489, 1, 100255, '2026-01-26 19:02:12', 0, 'C:\\oct_testData/202601/PAT202601100001/0001', 0, 1, 0, NULL, NULL);
INSERT INTO `exam_record` VALUES (6490, 1, 100255, '2026-01-26 19:03:40', 0, 'C:\\oct_testData/202601/PAT202601100001/0002', 0, 2, 0, NULL, NULL);
INSERT INTO `exam_record` VALUES (6491, 9, 100255, '2026-01-26 19:04:07', 0, 'C:\\oct_testData/202601/PAT202601100001/0003', 0, 3, 0, NULL, NULL);
INSERT INTO `exam_record` VALUES (6492, 9, 100256, '2026-01-26 19:05:01', 0, 'C:\\oct_testData/202601/PAT202601260001/0001', 0, 1, 0, NULL, NULL);
INSERT INTO `exam_record` VALUES (6493, 9, 100256, '2026-01-26 19:05:14', 0, 'C:\\oct_testData/202601/PAT202601260001/0002', 0, 2, 0, NULL, NULL);
INSERT INTO `exam_record` VALUES (6494, 1, 100256, '2026-01-26 19:06:32', 0, 'C:\\oct_testData/202601/PAT202601260001/0003', 0, 3, 0, NULL, NULL);
INSERT INTO `exam_record` VALUES (6495, 9, 100255, '2026-02-02 14:01:42', 0, 'C:\\oct_testData/202602/PAT202601100001/0004', 0, 4, 0, NULL, NULL);

-- ----------------------------
-- Table structure for exam_report
-- ----------------------------
DROP TABLE IF EXISTS `exam_report`;
CREATE TABLE `exam_report`  (
  `exam_id` int NOT NULL AUTO_INCREMENT,
  `patient_id` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NOT NULL,
  `exam_doctor_id` int NOT NULL,
  `request_doctor_id` int NOT NULL,
  `patient_name` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `gender` tinyint NULL DEFAULT NULL,
  `birth` date NULL DEFAULT NULL,
  `identity_card` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `native_place` varchar(100) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `nationality` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `date` date NOT NULL,
  `comment` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  PRIMARY KEY (`exam_id` DESC) USING BTREE,
  INDEX `fk_examreport_patient`(`patient_id` ASC) USING BTREE,
  INDEX `fk_examreport_request_doctor`(`request_doctor_id` ASC) USING BTREE,
  INDEX `fk_examreport_exam_doctor`(`exam_doctor_id` ASC) USING BTREE,
  CONSTRAINT `fk_examreport_exam_doctor` FOREIGN KEY (`exam_doctor_id`) REFERENCES `doctor` (`docor_id`) ON DELETE RESTRICT ON UPDATE CASCADE,
  CONSTRAINT `fk_examreport_request_doctor` FOREIGN KEY (`request_doctor_id`) REFERENCES `doctor` (`docor_id`) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE = InnoDB AUTO_INCREMENT = 100257 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '检查报告表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of exam_report
-- ----------------------------
INSERT INTO `exam_report` VALUES (100256, 'PAT202601260001', 1, 1, '2222', 0, '2026-01-01', '', '北京市', '中国', '2026-01-26', '');
INSERT INTO `exam_report` VALUES (100255, 'PAT202601100001', 1, 1, '111', 0, '2026-01-01', '', '北京市', '中国', '2026-01-10', '');

-- ----------------------------
-- Table structure for exam_report_detail
-- ----------------------------
DROP TABLE IF EXISTS `exam_report_detail`;
CREATE TABLE `exam_report_detail`  (
  `report_id` int NOT NULL AUTO_INCREMENT,
  `file_path` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `diagnosis_description` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `evaluation` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  PRIMARY KEY (`report_id`) USING BTREE
) ENGINE = InnoDB CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '检查报告详细信息表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of exam_report_detail
-- ----------------------------

-- ----------------------------
-- Table structure for fixation_angle
-- ----------------------------
DROP TABLE IF EXISTS `fixation_angle`;
CREATE TABLE `fixation_angle`  (
  `angle_id` int NOT NULL AUTO_INCREMENT,
  `exam_item_id` int NOT NULL,
  `eye_type` tinyint NULL DEFAULT NULL,
  `angle_X` decimal(10, 2) NULL DEFAULT NULL,
  `angle_Y` decimal(10, 2) NULL DEFAULT NULL,
  PRIMARY KEY (`angle_id`) USING BTREE,
  INDEX `fk_fixangle_mode`(`exam_item_id` ASC) USING BTREE,
  CONSTRAINT `chk_fixangle_eye_type` CHECK (`eye_type` in (0,1))
) ENGINE = InnoDB AUTO_INCREMENT = 28 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '注视角度表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of fixation_angle
-- ----------------------------
INSERT INTO `fixation_angle` VALUES (1, 1, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (2, 2, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (3, 3, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (4, 4, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (5, 5, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (6, 6, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (7, 7, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (8, 8, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (9, 9, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (10, 10, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (11, 16, 0, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (12, 17, 0, 28.00, 0.00);
INSERT INTO `fixation_angle` VALUES (13, 1, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (14, 2, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (15, 3, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (16, 4, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (17, 5, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (18, 6, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (19, 7, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (20, 8, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (21, 9, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (22, 10, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (23, 16, 1, 0.00, 0.00);
INSERT INTO `fixation_angle` VALUES (24, 17, 1, -18.00, 0.00);

-- ----------------------------
-- Table structure for instrument_dynamic_info
-- ----------------------------
DROP TABLE IF EXISTS `instrument_dynamic_info`;
CREATE TABLE `instrument_dynamic_info`  (
  `dy_info_id` int NOT NULL AUTO_INCREMENT,
  `record_id` int NOT NULL,
  `reference_position` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `sample_position` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `Guid_fixation_angleX` double NULL DEFAULT NULL,
  `Guid_fixation_angleY` double NULL DEFAULT NULL,
  `voltage_a` decimal(10, 2) NULL DEFAULT NULL,
  `voltage_b` decimal(10, 2) NULL DEFAULT NULL,
  `Scan_depth` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `Expectation_angleX` double NULL DEFAULT NULL,
  `Expectation_angleY` double NULL DEFAULT NULL,
  PRIMARY KEY (`dy_info_id`) USING BTREE,
  INDEX `fk_dynamicinfo_report`(`record_id` ASC) USING BTREE,
  CONSTRAINT `fk_dynamicinfo_examrecord` FOREIGN KEY (`record_id`) REFERENCES `exam_record` (`record_id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE = InnoDB AUTO_INCREMENT = 3726 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '仪器动态信息表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of instrument_dynamic_info
-- ----------------------------
INSERT INTO `instrument_dynamic_info` VALUES (3719, 6489, '0', '0.00', 0, 0, 17.00, 17.00, '12mm', -3.9384023099133785, -3.9384023099133785);
INSERT INTO `instrument_dynamic_info` VALUES (3720, 6490, '0', '0.00', -3, -3, 17.00, 17.00, '12mm', -3.9384023099133785, -3.9384023099133785);
INSERT INTO `instrument_dynamic_info` VALUES (3721, 6491, '0', '0.00', 0, 0, 17.00, 17.00, '12mm', 0, 0);
INSERT INTO `instrument_dynamic_info` VALUES (3722, 6492, '0', '0.00', 0, 0, 17.00, 17.00, '12mm', 0, 0);
INSERT INTO `instrument_dynamic_info` VALUES (3723, 6493, '0', '0.00', 0, 0, 17.00, 17.00, '12mm', 0, 0);
INSERT INTO `instrument_dynamic_info` VALUES (3724, 6494, '0', '0.00', 0, 0, 17.00, 17.00, '12mm', 0, 0);
INSERT INTO `instrument_dynamic_info` VALUES (3725, 6495, '0', '0.00', 0, 0, 17.00, 17.00, '12mm', 0, 0);

-- ----------------------------
-- Table structure for maglock_log
-- ----------------------------
DROP TABLE IF EXISTS `maglock_log`;
CREATE TABLE `maglock_log`  (
  `log_id` int NOT NULL AUTO_INCREMENT,
  `time` datetime NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `state` tinyint NOT NULL COMMENT '电磁阀状态：0-关闭，1-开启',
  `username` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  PRIMARY KEY (`log_id`) USING BTREE,
  INDEX `idx_time`(`time` ASC) USING BTREE,
  INDEX `idx_username`(`username` ASC) USING BTREE
) ENGINE = InnoDB AUTO_INCREMENT = 91 CHARACTER SET = utf8mb4 COLLATE = utf8mb4_general_ci COMMENT = '电磁阀操作日志表' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of maglock_log
-- ----------------------------
INSERT INTO `maglock_log` VALUES (29, '2025-11-03 10:01:59', 1, '123');
INSERT INTO `maglock_log` VALUES (30, '2025-11-03 10:02:00', 0, '123');
INSERT INTO `maglock_log` VALUES (31, '2025-11-19 15:30:33', 1, '123');
INSERT INTO `maglock_log` VALUES (32, '2025-11-19 15:30:34', 0, '123');
INSERT INTO `maglock_log` VALUES (33, '2025-11-19 15:30:35', 1, '123');
INSERT INTO `maglock_log` VALUES (34, '2025-11-19 15:30:36', 0, '123');
INSERT INTO `maglock_log` VALUES (35, '2025-11-19 15:31:11', 1, '123');
INSERT INTO `maglock_log` VALUES (36, '2025-11-19 15:31:13', 0, '123');
INSERT INTO `maglock_log` VALUES (37, '2025-11-19 15:31:14', 1, '123');
INSERT INTO `maglock_log` VALUES (38, '2025-11-19 15:31:17', 0, '123');
INSERT INTO `maglock_log` VALUES (39, '2025-11-19 15:31:17', 1, '123');
INSERT INTO `maglock_log` VALUES (40, '2025-11-19 15:31:18', 0, '123');
INSERT INTO `maglock_log` VALUES (41, '2025-11-19 15:31:18', 1, '123');
INSERT INTO `maglock_log` VALUES (42, '2025-11-19 15:31:19', 0, '123');
INSERT INTO `maglock_log` VALUES (43, '2025-11-19 15:31:20', 1, '123');
INSERT INTO `maglock_log` VALUES (44, '2025-11-19 15:31:20', 0, '123');
INSERT INTO `maglock_log` VALUES (45, '2025-11-19 15:31:20', 1, '123');
INSERT INTO `maglock_log` VALUES (46, '2025-11-19 15:31:20', 0, '123');
INSERT INTO `maglock_log` VALUES (47, '2025-11-19 15:31:21', 1, '123');
INSERT INTO `maglock_log` VALUES (48, '2025-11-19 15:31:21', 0, '123');
INSERT INTO `maglock_log` VALUES (49, '2025-11-19 15:31:21', 1, '123');
INSERT INTO `maglock_log` VALUES (50, '2025-11-19 15:31:21', 0, '123');
INSERT INTO `maglock_log` VALUES (51, '2025-11-19 15:31:21', 1, '123');
INSERT INTO `maglock_log` VALUES (52, '2025-11-19 15:31:22', 0, '123');
INSERT INTO `maglock_log` VALUES (53, '2025-11-19 15:32:41', 1, '123');
INSERT INTO `maglock_log` VALUES (54, '2025-11-19 15:32:51', 0, '123');
INSERT INTO `maglock_log` VALUES (55, '2025-11-19 15:32:52', 1, '123');
INSERT INTO `maglock_log` VALUES (56, '2025-11-19 15:32:53', 0, '123');
INSERT INTO `maglock_log` VALUES (57, '2025-11-19 15:32:53', 1, '123');
INSERT INTO `maglock_log` VALUES (58, '2025-11-19 15:32:55', 0, '123');
INSERT INTO `maglock_log` VALUES (59, '2025-11-19 15:32:55', 1, '123');
INSERT INTO `maglock_log` VALUES (60, '2025-11-19 15:32:57', 0, '123');
INSERT INTO `maglock_log` VALUES (61, '2025-11-19 15:32:58', 1, '123');
INSERT INTO `maglock_log` VALUES (62, '2025-11-19 15:32:59', 0, '123');
INSERT INTO `maglock_log` VALUES (63, '2025-11-19 15:33:01', 1, '123');
INSERT INTO `maglock_log` VALUES (64, '2025-11-19 15:33:01', 0, '123');
INSERT INTO `maglock_log` VALUES (65, '2025-11-19 15:33:14', 1, '123');
INSERT INTO `maglock_log` VALUES (66, '2025-11-19 15:33:24', 0, '123');
INSERT INTO `maglock_log` VALUES (67, '2025-11-19 15:33:52', 1, '123');
INSERT INTO `maglock_log` VALUES (68, '2025-11-19 15:34:02', 0, '123');
INSERT INTO `maglock_log` VALUES (69, '2025-11-19 15:34:29', 1, '123');
INSERT INTO `maglock_log` VALUES (70, '2025-11-19 15:34:39', 0, '123');
INSERT INTO `maglock_log` VALUES (71, '2025-11-26 15:01:29', 1, '123');
INSERT INTO `maglock_log` VALUES (72, '2025-11-26 15:01:39', 0, '123');
INSERT INTO `maglock_log` VALUES (73, '2025-11-26 15:36:39', 1, '123');
INSERT INTO `maglock_log` VALUES (74, '2025-11-26 15:36:50', 0, '123');
INSERT INTO `maglock_log` VALUES (75, '2025-11-28 09:41:22', 1, '123');
INSERT INTO `maglock_log` VALUES (76, '2025-11-28 09:41:32', 0, '123');
INSERT INTO `maglock_log` VALUES (77, '2025-12-01 10:16:27', 1, '王');
INSERT INTO `maglock_log` VALUES (78, '2025-12-01 10:16:37', 0, '王');
INSERT INTO `maglock_log` VALUES (79, '2025-12-01 10:24:26', 1, '王');
INSERT INTO `maglock_log` VALUES (80, '2025-12-01 10:24:36', 0, '王');
INSERT INTO `maglock_log` VALUES (81, '2025-12-01 11:34:45', 1, '王');
INSERT INTO `maglock_log` VALUES (82, '2025-12-01 11:34:55', 0, '王');
INSERT INTO `maglock_log` VALUES (83, '2025-12-04 09:18:45', 1, '王');
INSERT INTO `maglock_log` VALUES (84, '2025-12-04 09:18:55', 0, '王');
INSERT INTO `maglock_log` VALUES (85, '2025-12-04 10:29:22', 1, '王');
INSERT INTO `maglock_log` VALUES (86, '2025-12-04 10:29:32', 0, '王');
INSERT INTO `maglock_log` VALUES (87, '2025-12-04 17:14:33', 1, '王');
INSERT INTO `maglock_log` VALUES (88, '2025-12-04 17:14:43', 0, '王');
INSERT INTO `maglock_log` VALUES (89, '2025-12-04 18:46:30', 1, '王');
INSERT INTO `maglock_log` VALUES (90, '2025-12-04 18:46:41', 0, '王');

-- ----------------------------
-- Table structure for user_3level
-- ----------------------------
DROP TABLE IF EXISTS `user_3level`;
CREATE TABLE `user_3level`  (
  `user_id` int NOT NULL AUTO_INCREMENT,
  `name` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `username` varchar(50) CHARACTER SET utf8 COLLATE utf8_general_ci NOT NULL,
  `password` varchar(255) CHARACTER SET utf8 COLLATE utf8_general_ci NULL DEFAULT NULL,
  `level` tinyint NULL DEFAULT NULL,
  `status` tinyint NULL DEFAULT 1,
  PRIMARY KEY (`user_id`) USING BTREE,
  CONSTRAINT `check_username_not_empty` CHECK (`username` <> _utf8mb4'')
) ENGINE = InnoDB AUTO_INCREMENT = 35 CHARACTER SET = utf8 COLLATE = utf8_general_ci COMMENT = '用户信息表（3级用户）' ROW_FORMAT = DYNAMIC;

-- ----------------------------
-- Records of user_3level
-- ----------------------------
INSERT INTO `user_3level` VALUES (14, '倪', 'ni', 'ni', 1, 1);
INSERT INTO `user_3level` VALUES (17, '方梓豪', 'fzh', 'fzh', 1, 1);
INSERT INTO `user_3level` VALUES (20, '管理员3', 'admin3', 'admin3', 2, 1);
INSERT INTO `user_3level` VALUES (23, '王', 'wwl', 'wwl', 1, 1);
INSERT INTO `user_3level` VALUES (24, '何', 'hcq', 'hcq', 1, 1);
INSERT INTO `user_3level` VALUES (28, '123', '123', '123', 1, 1);
INSERT INTO `user_3level` VALUES (33, '王里', '王里1', '王里1', 3, 1);
INSERT INTO `user_3level` VALUES (34, 'user', 'user', 'user', 3, 1);

SET FOREIGN_KEY_CHECKS = 1;
