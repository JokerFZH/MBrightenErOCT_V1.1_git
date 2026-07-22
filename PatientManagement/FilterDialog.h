#pragma once
#ifndef FILTERDIALOG_H  
#define FILTERDIALOG_H  
#include "patientmanager_global.h" 
#include "../CustomQtWidgets/BaseDialog.h"
#include <QDialog>  
#include <QCheckBox>

QT_BEGIN_NAMESPACE
namespace Ui {
	class FilterDialog;
}
QT_END_NAMESPACE

class PATIENTMANAGER_EXPORT FilterDialog : public BaseDialog
{
	Q_OBJECT

public:
	explicit FilterDialog(QWidget* parent = nullptr);
	~FilterDialog();

	// 设置列的可见性状态
	void setColumnVisibility(const QVector<bool>& visibility);
	// 获取列的可见性状态
	QVector<bool> getColumnVisibility() const;
signals:
	void columnVisibilityChanged(const QVector<bool>& visibility);

private slots:
	void onOkClicked();
	void onCancelClicked();
	void onBaseDialogButtonClicked(int role);

private:
	Ui::FilterDialog* ui;
	QWidget* m_contentWidget;
	QVector<bool> m_originalVisibility; // 保存原始状态，用于取消时恢复

	void initUI();
	QVector<QCheckBox*> getCheckBoxes() const;
};

#endif // FILTERDIALOG_H  