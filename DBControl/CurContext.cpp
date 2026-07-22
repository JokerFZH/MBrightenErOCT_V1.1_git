#include "CurContext.h"

CurContext* CurContext::GetInstance()
{
	static CurContext instance;
	return &instance;
}

CurContext::CurContext() {}

ExamReport& CurContext::curExamReport()
{
	return m_curReport;
}
void CurContext::setCurExamReport(const ExamReport& er)
{
	m_curReport = er;
}

int CurContext::curExamReportID() const
{
	return m_curReport.exam_id;
}

ExamRecord* CurContext::curExamRecord()
{
	return &m_curRecord;
}
void CurContext::setCurExamRecord(const ExamRecord& rec)
{
	m_curRecord = rec;
}

int CurContext::curExamRecordID() const
{
	return m_curRecord.record_id;
}

ExamItem* CurContext::curExamItem()
{
	return &m_curExamItem;
}
void CurContext::setCurExamItem(const ExamItem& item)
{
	m_curExamItem = item;
}

int CurContext::curExamItemID() const
{
	return m_curExamItem.exam_item_id;
}

User* CurContext::curUser()
{
	return &m_curUser;
}
void CurContext::setCurUser(const User& user)
{
	m_curUser = user;
}

int CurContext::curUserID() const
{
	return m_curUser.user_id;
}

Doctor* CurContext::curDoctor()
{
	return &m_curDoctor;
}
void CurContext::setCurDoctor(const Doctor& d)
{
	m_curDoctor = d;
}

int CurContext::curDoctorID() const
{
	return m_curDoctor.doctor_id;
}

InstrumentDynamicInfo* CurContext::curInstrumentDynamicInfo()
{
	return &m_curInstrumentDynamicInfo;
}
void CurContext::setCurInstrumentDynamicInfo(const InstrumentDynamicInfo& info)
{
	m_curInstrumentDynamicInfo = info;
}
int CurContext::curInstrumentDynamicInfoID() const
{
	return m_curInstrumentDynamicInfo.dy_info_id;
}

FixationAngle* CurContext::curFixationAngle()
{
	return &m_curFixationAngle;
}

void CurContext::setCurFixationAngle(const FixationAngle& fa)
{
	m_curFixationAngle = fa;
}

int CurContext::curFixationAngleID() const
{
	return m_curFixationAngle.angle_id;
}