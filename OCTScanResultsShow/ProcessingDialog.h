#pragma once

#ifndef  __PROCESSINGDIALOG__
#define __PROCESSINGDIALOG__

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

class ProcessingDialog : public QDialog
{
	Q_OBJECT
public:
	explicit ProcessingDialog(QWidget *parent = nullptr);
	~ProcessingDialog();

	//进度更新
	void setProgress(double precent);

	// 获取分层还是去噪状态
	void setProcessType(const QString& type);

signals:
	//取消或关闭此界面
	void signalCancelRequested();

protected:
	//重写关闭事件
	void closeEvent(QCloseEvent *event) override;

private: //slots:
	//更新动画点
	void on_slotUpdateAnimation();

	void on_slotCancelClicked();

private:
	void setupUI();

private:
	QLabel* m_pLabelTitle;	    // 处理中...  动画文本
	QLabel* m_pLabelProgress;	// 百分比进度
	QPushButton* m_pBtnCancel;	// 取消按钮
	QTimer* m_pDotTimer;	    // 动画定时器
	int m_pDotCount;			// 当前点数（1-3循环）

	// 分层或去噪状态
	QString m_ProcessType;

};

#endif // __PROCESSINGDIALOG__
