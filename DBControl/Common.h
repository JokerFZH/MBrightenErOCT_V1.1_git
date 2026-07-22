#pragma once
#include "dbcontrol_global.h"

#include <QString>
#include <QDate>

struct DBCONTROL_EXPORT ExamReport {
	int exam_id;                     // 检查单ID  
	QString patient_id;              // 病人id
	QString patient_name;            // 病人姓名  
	int request_doctor_id;           // 申请医生id
	int exam_doctor_id;              // 检查医生id 
	int gender;                      // 性别  
	QDate birth;                     // 出生日期  
	QString identity_card;           // 证件ID  
	QString native_place;            // 籍贯  
	QString nationality;             // 国籍  
	QDate date;                      // 检查日期  
	QString comment;                 // 备注
};

struct DBCONTROL_EXPORT ExamRecord {
	int record_id;                   // 检查记录ID  
	int  mode_id;                    // 扫描模式ID  
	int exam_id;                     // 检查单ID  
	QDateTime exam_time;                 // 检查时间  
	int eye_type;                    // 眼睛类型  
	QString original_file_path;      // 原始文件路径  
	int quality_score;               // 质控评分  
	int record_index;                // 记录索引
	int migration_status;            // 数据迁移状态
	int is_fixed;                    // 是否固定：0=否，1=是
	QString comment;                 // 备注
	double offset_x;
	double offset_y;
	double angle_of_rotation;
	ExamRecord() : migration_status(0), is_fixed(0), offset_x(0),offset_y(0), angle_of_rotation(0){}
};

struct DBCONTROL_EXPORT ExamItem {
	int exam_item_id;
	QString name;
	QString mode;
	double length_a;
	double width_b;
	unsigned int num_ascan;
	unsigned int num_bscan;
	unsigned int bscan_repeat;
	unsigned int bsacn_step;//20250530
	double x_range_v;
	double y_range_v;
	double image_ratio_x = 1.0; // 暂时给个初始的模拟值
	double image_ratio_y = 1.0; // 
};

struct DBCONTROL_EXPORT User {
	int user_id;
	QString name;
	QString username;
	QString password;
	int level;
	int status; // 1=有效,0=无效  
};

struct DBCONTROL_EXPORT Doctor {
	int doctor_id;   // 医生ID  
	QString name;    // 医生姓名  
	int status;      // 状态（1有效，0无效）  
};

struct DBCONTROL_EXPORT DiseaseType {
	int disease_id;
	QString name;
};

struct DBCONTROL_EXPORT InstrumentDynamicInfo {
	int    dy_info_id;
	int    record_id;
	QString reference_position;
	QString sample_position;
	int    Guid_fixation_angleX;    // 引导角度X
	int    Guid_fixation_angleY;    // 引导角度Y
	double Expectation_angleX;      // 期望角度X
	double Expectation_angleY;      // 期望角度Y
	double voltage_a;
	double voltage_b;
	QString Scan_depth;
};

struct DBCONTROL_EXPORT FixationAngle {
	int angle_id;
	int exam_item_id;
	int eye_type;         // 0=左眼, 1=右眼
	double angle_X;
	double angle_Y;
};

struct DBCONTROL_EXPORT MaglockLog {
	int log_id = 0;
	QDateTime time;
	int state = 0;        // 0-关闭，1-开启
	QString username;

	MaglockLog() = default;
	MaglockLog(int state, const QString& username)
		: state(state), username(username), time(QDateTime::currentDateTime()) {
	}
};