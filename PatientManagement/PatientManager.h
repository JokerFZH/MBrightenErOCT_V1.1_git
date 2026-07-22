#pragma once
#ifndef PATIENTMANAGER_H  
#define PATIENTMANAGER_H  

#include "patientmanager_global.h" 
#include "../DBControl/Common.h"  
#include "PatientTable.h"  
#include "FilterDialog.h"
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui
{
	class PatientManager;
}
QT_END_NAMESPACE

class PATIENTMANAGER_EXPORT  PatientManager : public QWidget
{  
    Q_OBJECT  
        
public:  
    explicit PatientManager(QWidget *parent = nullptr);  
    ~PatientManager();  

private:
    Ui::PatientManager* ui; 

public:
    PatientTable* getPatientTable();
	bool hasPatientSelection() const;

public slots:
    void updateTreeUI(int curExamId);

    void onNewPatientCreated(ExamReport& er);
    void onPatientInfoChanged(const ExamReport& er);
    void onShowTodayPatients(const QDate& day);
    void onRequestColumnVisibility(FilterDialog* dialog);

private:
    void initConnect();

private:
	int m_selectExamIdAfterRefresh = 0;

signals:
	void examRecordActivated(const ExamRecord& rec);
	void requestShowResultWidget();
    void examItemDoubleClicked(int examId);
    void examIdSelected(int examId);
    void followUpAnalysisRequested(int recordIndex, const ExamRecord& record);
    void patientSelectionStateChanged(bool hasSelection);
};  

#endif // PATIENTMANAGER_H  