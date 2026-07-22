#pragma once
#include <QWidget>  
#include <QPoint>  
#include <QPixmap>  

namespace Ui 
{
	class LoginWidget;
}

class LoginWidget : public QWidget 
{

	Q_OBJECT
public:
	enum Mode { Startup, Switch };
	explicit LoginWidget(Mode mode = Startup, QWidget* parent = nullptr);
	~LoginWidget();

	void setMode(Mode m);                   
	Mode mode() const { return m_mode; }
protected:
	void paintEvent(QPaintEvent* event) override;
	void mousePressEvent(QMouseEvent* event) override;
	void mouseMoveEvent(QMouseEvent* event) override;
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	Mode m_mode = Startup;
	void initUiForMode();

	void updateIcons(bool userFocused);
	void loadVersionInfo();

private slots:
	void handleLogin();

private:
	Ui::LoginWidget* ui;
	QPixmap          m_background;
	QPoint           m_dragPosition;

signals:
	void loginSuccess();
	void loginCanceled();
};