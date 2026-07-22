#include "BaseTitleBar.h"
#include <QHBoxLayout>
#include <QPainter>
#include <QFile>
#include <QMouseEvent>
#include <QDebug>
#include <QPainterPath>
#include <QDate>
#include "../DBControl/CurContext.h"

#define BUTTON_HEIGHT 45		// 按钮高度;
#define BUTTON_WIDTH 45			// 按钮宽度;
#define TITLE_HEIGHT 45			// 标题栏高度;

BaseTitleBar::BaseTitleBar(QWidget *parent)
	: QWidget(parent)
	, m_colorR(0x34)
	, m_colorG(0x34)
	, m_colorB(0x34)
	, m_isPressed(false)
	, m_buttonType(MIN_MAX_BUTTON)
{
	// 初始化;
	initControl();
	initConnections();
    loadStyleSheet("MyTitle");

	m_timeTimer = new QTimer(this);
	connect(m_timeTimer, SIGNAL(timeout()), this, SLOT(updateTimeDisplay()));
	m_timeTimer->start(1000);
}

BaseTitleBar::~BaseTitleBar()
{
	delete m_pIcon;					// 标题栏图标;
	delete m_pTitleContent;			// 标题栏内容;
	delete m_pDetailInfo;			     // 标题栏详细内容;
	delete m_pLabelTime;			        // 时间;
	delete m_pLabelUserName;        // 用户名
	delete m_pButtonMin;			// 最小化按钮;
	delete m_pButtonRestore;		// 最大化还原按钮;
	delete m_pButtonMax;			// 最大化按钮;
	delete m_pButtonClose;		// 关闭按钮;

	delete m_pButtonTop;		// 顶层按钮;
	delete m_pButtonMore;      //更多按钮

	delete m_pLabelRobotFrame;   // 删除机器人帧率标签  
	delete m_timeTimer; 
}

// 初始化控件;
void BaseTitleBar::initControl()
{
	m_pIcon = new QLabel;
	m_pTitleContent = new QLabel;
	m_pDetailInfo = new QLabel;
	m_pLabelTime = new QLabel;
	m_pButtonAdm = new QPushButton;
	m_pLabelUserName = new QLabel;
	m_pButtonMore = new QPushButton;
	m_pButtonTop = new QPushButton;
	m_pButtonMin = new QPushButton;
	m_pButtonRestore = new QPushButton;
	m_pButtonMax = new QPushButton;
	m_pButtonClose = new QPushButton;
	m_pLabelRobotFrame = new QLabel;

	m_pButtonAdm->setText(QStringLiteral(""));
	m_pButtonAdm->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pLabelUserName->setFixedSize(QSize(100, BUTTON_HEIGHT));
	m_pLabelTime->setFixedSize(QSize(130, BUTTON_HEIGHT));
	m_pButtonMore->setFixedSize(QSize(BUTTON_WIDTH/2, BUTTON_HEIGHT));
	m_pButtonTop->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pButtonMin->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pButtonRestore->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pButtonMax->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pButtonClose->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));

	m_pTitleContent->setFixedSize(QSize(BUTTON_WIDTH*5, BUTTON_HEIGHT));

	m_pDetailInfo->setFixedSize(QSize(BUTTON_WIDTH * 5, BUTTON_HEIGHT));

	m_pButtonAdm->setObjectName("ButtonAdm");
	m_pLabelUserName->setObjectName("LabelUserName");
	m_pDetailInfo->setObjectName("DetailInfo");
	m_pLabelTime->setObjectName("LabelTime");
	m_pTitleContent->setObjectName("TitleContent");
	m_pButtonTop->setObjectName("ButtonTop");
	m_pButtonMin->setObjectName("ButtonMin");
	m_pButtonRestore->setObjectName("ButtonRestore");
	m_pButtonMax->setObjectName("ButtonMax");
	m_pButtonClose->setObjectName("ButtonClose");

	mylayout = new QHBoxLayout(this);

	// 创建一个 QWidget 容器，用于包含 QHBoxLayout B
	QWidget* containerWidget = new QWidget();

	layoutAppend = new QHBoxLayout(this);

	//QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	//sizePolicy.setHorizontalStretch(0);
	//sizePolicy.setVerticalStretch(0);
	//


		// 创建一个水平伸缩项，并设置其策略为扩展
	QSpacerItem* horizontalSpacer = new QSpacerItem(BUTTON_WIDTH, BUTTON_HEIGHT, QSizePolicy::Expanding, QSizePolicy::Minimum);


	mylayout->addWidget(m_pIcon);
	//mylayout->addWidget(m_pTitleContent);
	mylayout->addLayout(layoutAppend);

	mylayout->addSpacerItem(horizontalSpacer); // 添加伸缩项 
	mylayout->addWidget(m_pDetailInfo);
	//mylayout->addWidget(m_pLabelRobotFrame);
	mylayout->addWidget(m_pButtonAdm);
	mylayout->addWidget(m_pLabelUserName);
	mylayout->addWidget(m_pLabelTime);
	mylayout->addWidget(m_pButtonTop);
	mylayout->addWidget(m_pButtonMore);
	mylayout->addWidget(m_pButtonMin);
	mylayout->addWidget(m_pButtonRestore);
	mylayout->addWidget(m_pButtonMax);
	mylayout->addWidget(m_pButtonClose); 

	mylayout->setContentsMargins(5, 0, 0, 0);
  //  mylayout->setSpacing(10);
	//layoutAppend->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	//m_pTitleContent->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	//layoutAppend->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);


	this->setFixedHeight(TITLE_HEIGHT);
	this->setWindowFlags(Qt::FramelessWindowHint);

	QIcon admIcon(":/GOYI_3DViewer/resource/administer.png");
	m_pButtonAdm->setIcon(admIcon);
	m_pButtonAdm->setIconSize(QSize(24, 24));

	m_pButtonAdm->setStyleSheet(R"(  
    QPushButton {  
        background-color: transparent;  
        border: none;  
    }  
    QPushButton:hover {  
        background-color: rgba(136, 95, 236, 0.18); 
    }  
    QPushButton:pressed {  
        background-color: rgba(75, 41, 175, 0.32);
    }  
)");
	m_pLabelUserName->setStyleSheet("QLabel {"
		"color: #f0f0f0;"          
		"font-size: 14px;"         
		"font-weight: normal;"    
		"padding-left: 5px;"      
		"}");
	m_pLabelUserName->setText("未登录"); 
	m_pLabelUserName->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);  // 左对齐垂直居中
	m_pTitleContent->setStyleSheet("color:#f0f0f0; font-size:18px; font-weight:bold;");

	SetInitTopFlag(false);
	m_pButtonTop->setAutoFillBackground(true);
	m_pButtonTop->setStyleSheet("background-color:#343434;");
	m_pButtonTop->setCheckable(true);
	
	m_pButtonMore->setAutoFillBackground(true);
	m_pButtonMore->setStyleSheet("background-color:#343434; border-radius:0px;");
	m_pButtonMore->setIcon(QIcon(":/TitleBarRc/more.png"));
	

/*
"QLabel {"
					 "color: white;"          // 文本颜色
					 "background-color: black;" // 背景颜色
					 "font-size: 16px;"        // 字体大小
					 "padding: 5px;"           // 内边距
					 "}"
					 */
	m_pLabelTime->setStyleSheet("QLabel {"
		"color: #f0f0f0;"          // 文本颜色
	"}");
	m_pLabelTime->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
	//m_pButtonTop->setVisible(true);

	m_pLabelRobotFrame->setFixedSize(QSize(80, BUTTON_HEIGHT));
	m_pLabelRobotFrame->setObjectName("LabelRobotFrame");
	m_pLabelRobotFrame->setStyleSheet("QLabel {"
		"color: #f0f0f0;"          // 文本颜色  
		"font-size: 18pt;"       // 字体大小
		"font-weight: bold;"     // 可选：设置为粗体  
		"}");
	m_pLabelRobotFrame->setText("0.00");  // 初始值  
	// 更多下拉按钮按钮（超级管理员）可见
	updateButtonVisibility();
}
void BaseTitleBar::SetInitTopFlag(bool state)
{ 
	m_isTopFlag = !state; 
	onButtonTopClicked();
};

// 信号槽的绑定;
void BaseTitleBar::initConnections()
{
	connect(m_pButtonMin, SIGNAL(clicked()), this, SLOT(onButtonMinClicked()));
	connect(m_pButtonRestore, SIGNAL(clicked()), this, SLOT(onButtonRestoreClicked()));
	connect(m_pButtonMax, SIGNAL(clicked()), this, SLOT(onButtonMaxClicked()));
	connect(m_pButtonClose, SIGNAL(clicked()), this, SLOT(onButtonCloseClicked()));
	connect(m_pButtonTop, SIGNAL(clicked()), this, SLOT(onButtonTopClicked()));
	connect(m_pButtonMore, SIGNAL(clicked()), this, SLOT(onButtonMoreClicked()));
	connect(m_pButtonAdm, &QPushButton::clicked, this, &BaseTitleBar::onButtonAdmClicked);
	
}

// 设置标题栏背景色,在paintEvent事件中进行绘制标题栏背景色;
//在构造函数中给了默认值，可以外部设置颜色值改变标题栏背景色;
void BaseTitleBar::setBackgroundColor(int r, int g, int b)
{
	m_colorR = r;
	m_colorG = g;
	m_colorB = b;
	// 重新绘制（调用paintEvent事件）;
	update();
}

// 设置标题栏图标;
void BaseTitleBar::setTitleIcon(QString filePath)
{
	QPixmap titleIcon(filePath);
    m_pIcon->setPixmap(titleIcon.scaled(159 , 40));
}

// 设置标题内容;
void BaseTitleBar::setTitleContent(QString titleContent)
{
	m_pTitleContent->setText(titleContent);
	m_titleContent = titleContent;
}

// 设置标题栏长度;
void BaseTitleBar::setTitleWidth(int width)
{
	this->setFixedWidth(width);
}

// 设置标题栏上按钮类型;
// 由不同窗口标题栏上的按钮都不一样，可以自定义标题栏中的按钮;
// 四个按钮，分别为最小化、还原、最大化、关闭按钮，如果需要其他按钮可自行添加设置;
void BaseTitleBar::setButtonType(ButtonType buttonType)
{
	m_buttonType = buttonType;

	switch (buttonType)
	{
	case MIN_BUTTON:
		{
			m_pButtonRestore->setVisible(false);
			m_pButtonMax->setVisible(false);
		}
		break;
	case MIN_MAX_BUTTON:
		{
			m_pButtonRestore->setVisible(false);
		}
		break;
	case ONLY_CLOSE_BUTTON:
		{
			m_pButtonMin->setVisible(false);
			m_pButtonRestore->setVisible(false);
			m_pButtonMax->setVisible(false);
		}
		break;
	default:
		break;
	}
}

// 设置标题栏中的标题是否会自动滚动，跑马灯的效果;
// 一般情况下标题栏中的标题内容是不滚动的，但是既然自定义就看自己需要嘛，想怎么设计就怎么搞O(∩_∩)O！
void BaseTitleBar::setTitleRoll()
{
	connect(&m_titleRollTimer, SIGNAL(timeout()), this, SLOT(onRollTitle()));
	m_titleRollTimer.start(200);
}

// 保存窗口最大化前窗口的位置以及大小;
void BaseTitleBar::saveRestoreInfo(const QPoint point, const QSize size)
{
	m_restorePos = point;
	m_restoreSize = size;
}

// 获取窗口最大化前窗口的位置以及大小;
void BaseTitleBar::getRestoreInfo(QPoint& point, QSize& size)
{
	point = m_restorePos;
	size = m_restoreSize;
}
void BaseTitleBar::SetTopVisible(bool state)
{
	m_pButtonTop->setVisible(state);
}
// 绘制标题栏背景色;
void BaseTitleBar::paintEvent(QPaintEvent *event)
{
	//设置背景色;
	QPainter painter(this);
	QPainterPath pathBack;
	pathBack.setFillRule(Qt::WindingFill);
	pathBack.addRoundedRect(QRect(0, 0, this->width(), this->height()), 3, 3);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
	painter.fillPath(pathBack, QBrush(QColor(m_colorR, m_colorG, m_colorB)));

	// 当窗口最大化或者还原后，窗口长度变了，标题栏的长度应当一起改变;
	if (this->width() != this->parentWidget()->width())
	{
		this->setFixedWidth(this->parentWidget()->width());
	}
	QWidget::paintEvent(event);
}

// 双击响应事件，主要是实现双击标题栏进行最大化和最小化操作;
void BaseTitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
	// 只有存在最大化、还原按钮时双击才有效;
	if (m_buttonType == MIN_MAX_BUTTON)
	{
		// 通过最大化按钮的状态判断当前窗口是处于最大化还是原始大小状态;
		// 或者通过单独设置变量来表示当前窗口状态;
		if (m_pButtonMax->isVisible())
		{
			onButtonMaxClicked();
		}
		else
		{
			onButtonRestoreClicked();
		}
	}	

	return QWidget::mouseDoubleClickEvent(event);
}

// 以下通过mousePressEvent、mouseMoveEvent、mouseReleaseEvent三个事件实现了鼠标拖动标题栏移动窗口的效果;
void BaseTitleBar::mousePressEvent(QMouseEvent *event)
{

    //return QWidget::mousePressEvent(event);

    if (m_buttonType == MIN_MAX_BUTTON)
    {
        // 在窗口最大化时禁止拖动窗口;
        if (m_pButtonMax->isVisible())
        {
            m_isPressed = true;
            m_startMovePos = event->globalPosition();
        }
    }
    else
    {
        m_isPressed = true;
        m_startMovePos = event->globalPosition();
    }

//	return QWidget::mousePressEvent(event);
}

void BaseTitleBar::mouseMoveEvent(QMouseEvent *event)
{
	if (m_isPressed)
	{
		QPointF movePoint = event->globalPosition() - m_startMovePos;
		QPointF widgetPos = this->parentWidget()->pos();
		m_startMovePos = event->globalPosition();
		this->parentWidget()->move(widgetPos.x() + movePoint.x(), widgetPos.y() + movePoint.y());
	}
	return QWidget::mouseMoveEvent(event);
}

void BaseTitleBar::mouseReleaseEvent(QMouseEvent *event)
{
	m_isPressed = false;
	return QWidget::mouseReleaseEvent(event);
}

// 加载本地样式文件;
// 可以将样式直接写在文件中，程序运行时直接加载进来;
void BaseTitleBar::loadStyleSheet(const QString &sheetName)
{
    QFile file(":/TitleBarRc/" + sheetName + ".css");
	file.open(QFile::ReadOnly);
	if (file.isOpen())
	{
		QString styleSheet = this->styleSheet();
		styleSheet += QLatin1String(file.readAll());
		this->setStyleSheet(styleSheet);
	}
}


void BaseTitleBar::updateButtonVisibility()
{
	const User* cur = CurContext::GetInstance()->curUser();
		// 更多按钮始终显示
		m_pButtonMore->setVisible(true);
	if (cur) {
		m_pLabelUserName->setText(cur->name);
	}
	else {
		m_pLabelUserName->setText("未登录");
	}
}

void BaseTitleBar::updateUserNameDisplay()
{
	const User* cur = CurContext::GetInstance()->curUser();
	if (cur) {
		m_pLabelUserName->setText(cur->name);
	}
	else {
		m_pLabelUserName->setText("未登录");
	}
}

// 以下为按钮操作响应的槽;
void BaseTitleBar::onButtonMinClicked()
{
	emit signalButtonMinClicked();
}

void BaseTitleBar::onButtonRestoreClicked()
{
	m_pButtonRestore->setVisible(false);
 	m_pButtonMax->setVisible(true);
	emit signalButtonRestoreClicked();
}

void BaseTitleBar::onButtonMaxClicked()
{
 	m_pButtonMax->setVisible(false);
	m_pButtonRestore->setVisible(true);
	emit signalButtonMaxClicked();
}

void BaseTitleBar::onButtonCloseClicked()
{
	emit signalButtonCloseClicked();
}

// 该方法主要是让标题栏中的标题显示为滚动的效果;
void BaseTitleBar::onRollTitle()
{
	static int nPos = 0;
	QString titleContent = m_titleContent;
	// 当截取的位置比字符串长时，从头开始;
	if (nPos > titleContent.length())
		nPos = 0;

	m_pTitleContent->setText(titleContent.mid(nPos));
	nPos++;
}

void BaseTitleBar::onButtonTopClicked()
{
	m_isTopFlag = !m_isTopFlag;
	if (m_isTopFlag)
	{
		m_pButtonTop->setIcon(QIcon(":/TitleBarRc/top.png"));
	}
	else
	{
		m_pButtonTop->setIcon(QIcon(":/TitleBarRc/down.png"));
	}
    emit signalButtonTopClicked();
}

void BaseTitleBar::onButtonMoreClicked()
{
	emit signalButtonMoreClicked();
}


void BaseTitleBar::updateTimeDisplay()
{
	m_pLabelTime->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
}

void BaseTitleBar::AddCtrToLayOut()
{

}

void BaseTitleBar::SetMax()
{
	onButtonMaxClicked();
}

void BaseTitleBar::setRobotFrameRate(float rate)
{
	m_pLabelRobotFrame->setText(QString::number(rate, 'f', 2));
}

void BaseTitleBar::onButtonAdmClicked()
{
	emit signalButtonUserClicked();
}
