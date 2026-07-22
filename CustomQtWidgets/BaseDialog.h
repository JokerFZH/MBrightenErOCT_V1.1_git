#pragma once
#ifndef BASEDIALOG_H
#define BASEDIALOG_H

#include "customqtwidgets_global.h"
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QTimer>

class CUSTOMQTWIDGETS_EXPORT BaseDialog : public QDialog
{
	Q_OBJECT
	Q_PROPERTY(qreal windowOpacity READ windowOpacity WRITE setWindowOpacity)

public:
	enum DialogType {
		Information,
		Warning,
		Error,
		Success,
		Custom
	};

	explicit BaseDialog(QWidget* parent = nullptr, DialogType type = Custom);
	~BaseDialog();

	// 设置标题和图标
	void setDialogTitle(const QString& title);
	void setDialogIcon(const QIcon& icon);
	void setDialogType(DialogType type);

	// 设置背景色
	void setBackgroundColor(const QColor& color);

	// 设置内容区域
	void setContentWidget(QWidget* widget);
	QWidget* getContentWidget() const { return m_contentWidget; }

	// 按钮操作
	void addButton(const QString& text, int role = 0);
	void setButtonText(int role, const QString& text);
	void setDefaultButton(int role);

	// 样式定制
	void setDialogSize(const QSize& size);
	void setResizable(bool resizable);
	void enableAnimation(bool enable = true);

	// 自定义位置
	void setDialogPosition(const QPoint& point);
protected:
	void paintEvent(QPaintEvent* event) override;
	void showEvent(QShowEvent* event) override;
	void closeEvent(QCloseEvent* event) override;
	bool eventFilter(QObject* obj, QEvent* event) override;

private slots:
	void onButtonClicked();

signals:
	void buttonClicked(int role);

private:
	void setupUI();
	void setupAnimations();
	void applyStyles();
	void updateDialogIcon();

	// UI组件
	QFrame* m_mainFrame;
	QVBoxLayout* m_mainLayout;

	// 标题栏
	QFrame* m_titleFrame;
	QHBoxLayout* m_titleLayout;
	QLabel* m_iconLabel;
	QLabel* m_titleLabel;
	QPushButton* m_closeButton;

	// 内容区域
	QFrame* m_contentFrame;
	QVBoxLayout* m_contentLayout;
	QWidget* m_contentWidget;

	// 按钮区域
	QFrame* m_buttonFrame;
	QHBoxLayout* m_buttonLayout;
	QList<QPushButton*> m_buttons;

	// 属性
	DialogType m_dialogType;
	bool m_animationEnabled;
	QPropertyAnimation* m_fadeAnimation;
	QPropertyAnimation* m_scaleAnimation;
	QGraphicsDropShadowEffect* m_shadowEffect;

	QPoint m_customPosition;
	QColor m_backgroundColor;
};

#endif // BASEDIALOG_H