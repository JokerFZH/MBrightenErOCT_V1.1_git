#pragma once
#ifndef REFARMCTRLFORM_H  
#define REFARMCTRLFORM_H  
#include "ui_MotorCtrlForm.h" 
#include "MotorCtrl.h" 
#include "lensCtrl.h"
#include <atomic>  
#include <thread>  
namespace Ui
{
	class MotorCtrlForm;
}

class MotorCtrlForm : public QDialog
{
	Q_OBJECT
public:
	explicit MotorCtrlForm(QWidget* parent = nullptr);
	~MotorCtrlForm();

private:
	Ui::MotorCtrlForm* ui;
	MotorCtrl* m_refArmCtrl = nullptr;
	MotorCtrl* m_polarizerACtrl = nullptr;
	lensCtrl* m_lensCtrl = nullptr;

	std::atomic<bool> m_refAutoRunning{ false };
	std::thread       m_refAutoThread;

	std::atomic<bool> m_samAutoRunning{ false };
	std::thread       m_samAutoThread;
public:
	void setRefArmCtrl(MotorCtrl* ctrl) { m_refArmCtrl = ctrl; }
	void setPolarizerACtrl(MotorCtrl* ctrl) { m_polarizerACtrl = ctrl; }
	void setlensCtr(lensCtrl* ctrl) { m_lensCtrl = ctrl; updateLensUI(); }
	void updateLensUI(); // 更新液体透镜UI显示
private:
	void initConnections();

private slots:
	void on_btnRefGoto_clicked();
	void on_btnRefPlus_clicked();
	void on_btnRefMinus_clicked();
	void on_btnRefZero_clicked();
	void on_btnRefAuto_clicked();
	void on_btnRefStop_clicked();

	void on_btnSamGoto_clicked();
	void on_btnSamPlus_clicked();
	void on_btnSamMinus_clicked();
	void on_btnSamZero_clicked();
	void on_btnSamAuto_clicked();
	void on_btnSamStop_clicked();

	void on_btnSyncPlus_clicked();
	void on_btnSyncMinus_clicked();

	void on_btnSave_clicked();
	void on_cbZeroOnPower_stateChanged(int state);
	void LensValueChanged(int value);

public slots:
	void onLensValueUpdated(); // 响应外部透镜值变化

signals:
	void refAutoFinished();
	void samAutoFinished();

};

#endif // REFARMCTRLFORM_H 