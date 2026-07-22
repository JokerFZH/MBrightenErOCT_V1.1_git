#include "BaseWindow.h"
//#include <QDesktopWidget>
#include <QApplication>
#include <QPainter>
#include <QFile>
#include <QPainterPath>
#include <QGuiApplication>
#include <QScreen>
#include "FramelessHelper.h"

BaseWindow::BaseWindow(QWidget *parent)
    : QWidget(parent)
{
	// FramelessWindowHint�������ô���ȥ���߿�;
	// WindowMinimizeButtonHint ���������ڴ�����С��ʱ��������������ڿ�����ʾ��ԭ����;
	this->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);
	// ���ô��ڱ���͸��;
    setAttribute(Qt::WA_TranslucentBackground);
	// ��ʼ��������;
	initTitleBar();
}

BaseWindow::~BaseWindow()
{

}

void BaseWindow::initTitleBar()
{
    m_titleBar = new BaseTitleBar(this);
	m_titleBar->move(0, 0);

	connect(m_titleBar, SIGNAL(signalButtonMinClicked()), this, SLOT(onButtonMinClicked()));
	connect(m_titleBar, SIGNAL(signalButtonRestoreClicked()), this, SLOT(onButtonRestoreClicked()));
	connect(m_titleBar, SIGNAL(signalButtonMaxClicked()), this, SLOT(onButtonMaxClicked()));
	connect(m_titleBar, SIGNAL(signalButtonCloseClicked()), this, SLOT(onButtonCloseClicked()));


	//m_titleBar->setBackgroundColor(23, 23, 23);
	//m_titleBar->setTitleContent(QStringLiteral("customMainWindow"));
	m_titleBar->setButtonType(MIN_MAX_BUTTON);
	m_titleBar->setTitleWidth(this->width());

	//thisָ����Ҫ�����Ĵ���
	FramelessHelper* pHelper = new FramelessHelper(this);
	pHelper->activateOn(this);  //���ǰ����
	pHelper->setWidgetMovable(true);  //���ô�����ƶ�
	pHelper->setWidgetResizable(true);  //���ô��������
	pHelper->setRubberBandOnMove(false);  //������Ƥ��Ч��-���ƶ�
	pHelper->setRubberBandOnResize(true);  //������Ƥ��Ч��-������
}

void BaseWindow::paintEvent(QPaintEvent* event)
{
	//���ñ���ɫ;
    QPainter painter(this);
    QPainterPath pathBack;
    pathBack.setFillRule(Qt::WindingFill);
    pathBack.addRoundedRect(QRect(0, 0, this->width(), this->height()), 3, 3);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    //painter.fillPath(pathBack, QBrush(QColor(0x4a, 0x4a, 0x4a)));
	painter.fillPath(pathBack, QBrush(QColor(0x27, 0x27, 0x27)));


	return QWidget::paintEvent(event);
}

void BaseWindow::loadStyleSheet(const QString &sheetName)
{
	QFile file(":/Resources/" + sheetName + ".css");
	file.open(QFile::ReadOnly);
	if (file.isOpen())
	{
		QString styleSheet = this->styleSheet();
		styleSheet += QLatin1String(file.readAll());
		this->setStyleSheet(styleSheet);
    }
}


void BaseWindow::onButtonMinClicked()
{
	if (Qt::Tool == (windowFlags() & Qt::Tool))
	{
		hide();    //������Qt::Tool �������showMinimized()�򴰿ھ������ˣ�����
	}
	else
	{
		showMinimized();
	}
}

void BaseWindow::onButtonRestoreClicked()
{
	QPoint windowPos;
	QSize windowSize;
	m_titleBar->getRestoreInfo(windowPos, windowSize);
	this->setGeometry(QRect(windowPos, windowSize));
}

void BaseWindow::onButtonMaxClicked()
{
	m_titleBar->saveRestoreInfo(this->pos(), QSize(this->width(), this->height()));
	QRect desktopRect =QGuiApplication::primaryScreen()->geometry();
	QRect FactRect = QRect(desktopRect.x() - 3, desktopRect.y() - 3, desktopRect.width() + 6, desktopRect.height() + 6);
	setGeometry(FactRect);
}

void BaseWindow::onButtonCloseClicked()
{
	close();
}
