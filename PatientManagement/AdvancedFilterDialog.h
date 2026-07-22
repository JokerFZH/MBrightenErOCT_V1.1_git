#pragma once
#ifndef ADVANCEDFILTERDIALOG_H  
#define ADVANCEDFILTERDIALOG_H  
#include "patientmanager_global.h" 
#include "../CustomQtWidgets/BaseDialog.h"
#include <QDialog>  

QT_BEGIN_NAMESPACE
namespace Ui {
	class AdvancedFilterDialog;
}
QT_END_NAMESPACE

class PATIENTMANAGER_EXPORT AdvancedFilterDialog : public BaseDialog
{
	Q_OBJECT

public:
	explicit AdvancedFilterDialog(QWidget* parent = nullptr);
	~AdvancedFilterDialog();

signals:
	// 高级查询参数
	void advancedSearchRequested(const QString& patientId,
		const QString& identityId,
		const QString& patientName,
		int gender,              // -1=全部, 0=男, 1=女
		const QDate& birthday,   // 无效日期表示不限制
		int doctorId,            // -1=全部, 其他为医生ID
		const QDate& startDate,
		const QDate& endDate);

private slots:
	void onQueryClicked();
	void onOkClicked();
	void onCancelClicked();
	void onBaseDialogButtonClicked(int role);

private:
	void initUI();
	void loadDoctors();
	void connectSignals();
	void resetFields();
	bool validateDates();

private:
	QWidget* m_contentWidget;
	Ui::AdvancedFilterDialog* ui;
};

#endif // ADVANCEDFILTERDIALOG_H  