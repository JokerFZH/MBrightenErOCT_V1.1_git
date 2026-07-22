// CurContext.h
#pragma once
#include "Common.h"
#include "dbcontrol_global.h"
class DBCONTROL_EXPORT CurContext
{
public:
	static CurContext* GetInstance();

	// 当前检查报告
	ExamReport& curExamReport();
	void setCurExamReport(const ExamReport& er);
	int curExamReportID() const;

	// 当前检查记录
	ExamRecord* curExamRecord();
	void setCurExamRecord(const ExamRecord& rec);
	int curExamRecordID() const;

	// 当前检测项目
	ExamItem* curExamItem();
	void setCurExamItem(const ExamItem& item);
	int curExamItemID() const;

	// 当前用户
	User* curUser();
	void setCurUser(const User& user);
	int curUserID() const;

	// 当前医生
	Doctor* curDoctor();
	void setCurDoctor(const Doctor& d);
	int curDoctorID() const;

	// 当前随访用到的动态信息
	InstrumentDynamicInfo* curInstrumentDynamicInfo();
	void setCurInstrumentDynamicInfo(const InstrumentDynamicInfo& info);
	int curInstrumentDynamicInfoID() const;

	// 检测项目固始灯角度
	FixationAngle* curFixationAngle();
	void setCurFixationAngle(const FixationAngle& fa);
	int curFixationAngleID() const;

private:
	CurContext();
	ExamReport m_curReport;
	ExamRecord m_curRecord;
	ExamItem   m_curExamItem;
	User       m_curUser;
	Doctor     m_curDoctor;
	InstrumentDynamicInfo m_curInstrumentDynamicInfo;
	FixationAngle m_curFixationAngle;
};