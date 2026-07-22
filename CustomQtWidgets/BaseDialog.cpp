#include "BaseDialog.h"
#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QScreen>
#include <QMouseEvent>

BaseDialog::BaseDialog(QWidget* parent, DialogType type)
	: QDialog(parent)
	, m_dialogType(type)
	, m_animationEnabled(true)
	, m_contentWidget(nullptr)
{
	setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
	setAttribute(Qt::WA_TranslucentBackground);
	setModal(true);

	setupUI();
	setupAnimations();
	applyStyles();
	updateDialogIcon();

	// 安装事件过滤器用于拖拽
	m_titleFrame->installEventFilter(this);
}

BaseDialog::~BaseDialog()
{
}

void BaseDialog::setupUI()
{
	// 主框架
	m_mainFrame = new QFrame(this);
	m_mainFrame->setObjectName("mainFrame");

	m_mainLayout = new QVBoxLayout(this);
	m_mainLayout->setContentsMargins(10, 10, 10, 10);
	m_mainLayout->addWidget(m_mainFrame);

	QVBoxLayout* frameLayout = new QVBoxLayout(m_mainFrame);
	frameLayout->setContentsMargins(0, 0, 0, 0);
	frameLayout->setSpacing(0);

	// 标题栏
	m_titleFrame = new QFrame();
	m_titleFrame->setObjectName("titleFrame");
	m_titleFrame->setFixedHeight(50);
	m_titleFrame->setCursor(Qt::ArrowCursor);  // 设置光标样式

	m_titleLayout = new QHBoxLayout(m_titleFrame);
	m_titleLayout->setContentsMargins(15, 0, 15, 0);

	m_iconLabel = new QLabel();
	m_iconLabel->setFixedSize(24, 24);
	m_iconLabel->setScaledContents(true);

	m_titleLabel = new QLabel("对话框");
	m_titleLabel->setObjectName("titleLabel");

	m_closeButton = new QPushButton("×");
	m_closeButton->setObjectName("closeButton");
	m_closeButton->setFixedSize(15, 15);
	connect(m_closeButton, &QPushButton::clicked, this, &BaseDialog::reject);

	m_titleLayout->addWidget(m_iconLabel);
	m_titleLayout->addWidget(m_titleLabel);
	m_titleLayout->addStretch();
	m_titleLayout->addWidget(m_closeButton);

	// 内容区域
	m_contentFrame = new QFrame();
	m_contentFrame->setObjectName("contentFrame");

	m_contentLayout = new QVBoxLayout(m_contentFrame);
	m_contentLayout->setContentsMargins(15, 15, 15, 15);

	// 按钮区域
	m_buttonFrame = new QFrame();
	m_buttonFrame->setObjectName("buttonFrame");
	m_buttonFrame->setFixedHeight(0);  // 初始高度为0
	m_buttonFrame->hide();  // 初始隐藏

	m_buttonLayout = new QHBoxLayout(m_buttonFrame);
	m_buttonLayout->setContentsMargins(15, 10, 15, 10);
	m_buttonLayout->addStretch();

	// 添加到主布局
	frameLayout->addWidget(m_titleFrame);
	frameLayout->addWidget(m_contentFrame, 1);
	frameLayout->addWidget(m_buttonFrame);

	// 添加阴影效果
	m_shadowEffect = new QGraphicsDropShadowEffect(this);
	m_shadowEffect->setBlurRadius(20);
	m_shadowEffect->setColor(QColor(0, 0, 0, 80));
	m_shadowEffect->setOffset(0, 5);
	m_mainFrame->setGraphicsEffect(m_shadowEffect);

	// 设置默认大小
	resize(400, 300);
}

void BaseDialog::setupAnimations()
{
	// 淡入动画
	m_fadeAnimation = new QPropertyAnimation(this, "windowOpacity", this);
	m_fadeAnimation->setDuration(200);
	m_fadeAnimation->setEasingCurve(QEasingCurve::OutCubic);
}

void BaseDialog::applyStyles()
{
	QString bgColor = m_backgroundColor.isValid() ? m_backgroundColor.name() : "white";
	QString baseStyle = QString(R"(
       QFrame#mainFrame {
            background-color: %1;
            border-radius: 8px;
            /* border: 1px solid #E0E0E0; */
			border: none;/* 去掉边框 */
        }
        
        QFrame#titleFrame {
            background-color: %1;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
          /*  border-bottom: 1px solid #E0E0E0;*/
        }
        
        QLabel#titleLabel {
            font-size: 18px;
            font-weight: bold;
            color: #ffffff;
        }
        
        QPushButton#closeButton {
            background-color: transparent;
            border: none;
            color: #666666;
            font-size: 20px;
            font-weight: bold;
            border-radius: 15px;
            width: 15px;
            height: 15px;
            min-width: 15px;
            min-height: 15px;
            max-width: 15px;
            max-height: 15px;
        }
        
        QPushButton#closeButton:hover {
            background-color: #474854;
            color: white;
        }
        
        QPushButton#closeButton:pressed {
            background-color: #54555f;
            color: white;
        }
        
        QFrame#contentFrame {
               background-color: %1;
           }
        
        QFrame#buttonFrame {
                 background-color: %1;
                /* border-top: 1px solid #E0E0E0;*/
                 border-bottom-left-radius: 8px;
                 border-bottom-right-radius: 8px;
             }
        
        QPushButton {
            background-color: #2196F3;
            color: white;
            border: none;
            padding: 8px 20px;
            border-radius: 4px;
            font-size: 12px;
            min-width: 80px;
        }
        
        QPushButton:hover {
            background-color: #1976D2;
        }
        
        QPushButton:pressed {
            background-color: #0D47A1;
        }
        
        QPushButton[role="cancel"] {
            background-color: #9E9E9E;
        }
        
        QPushButton[role="cancel"]:hover {
            background-color: #757575;
        }
    )").arg(bgColor);

	setStyleSheet(baseStyle);
}

void BaseDialog::setDialogTitle(const QString& title)
{
	m_titleLabel->setText(title);
	setWindowTitle(title);
}

void BaseDialog::setDialogIcon(const QIcon& icon)
{
	if (!icon.isNull()) {
		m_iconLabel->setPixmap(icon.pixmap(24, 24));
		m_iconLabel->show();
	}
	else {
		m_iconLabel->hide();
	}
}

void BaseDialog::setDialogType(DialogType type)
{
	m_dialogType = type;
	updateDialogIcon();
}

void BaseDialog::setBackgroundColor(const QColor& color)
{
	m_backgroundColor = color;
	applyStyles();
}

void BaseDialog::updateDialogIcon()
{
	QString iconPath;

	switch (m_dialogType) {
	case Information:
		iconPath = ":/new/ico/resources/info.png";
		break;
	case Warning:
		iconPath = ":/new/ico/resources/warning.png";
		break;
	case Error:
		iconPath = ":/new/ico/resources/error.png";
		break;
	case Success:
		iconPath = ":/new/ico/resources/success.png";
		break;
	default:
		m_iconLabel->hide();
		return;
	}

	QPixmap pixmap(iconPath);

	// 调整图标大小，缩放到指定尺寸
	if (!pixmap.isNull()) {
		pixmap = pixmap.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation);
		m_iconLabel->setPixmap(pixmap);
		m_iconLabel->show();
	}
	else {
		// 如果图标加载失败，隐藏标签
		m_iconLabel->hide();
	}
}

void BaseDialog::setContentWidget(QWidget* widget)
{
	if (m_contentWidget) {
		m_contentLayout->removeWidget(m_contentWidget);
		m_contentWidget->setParent(nullptr);
	}

	m_contentWidget = widget;
	if (widget) {
		m_contentLayout->addWidget(widget);
	}
}

void BaseDialog::addButton(const QString& text, int role)
{
	QPushButton* button = new QPushButton(text);
	button->setProperty("role", role);

	if (role == 2) { // Cancel按钮
		button->setStyleSheet(button->styleSheet() +
			"QPushButton { background-color: #9E9E9E; }"
			"QPushButton:hover { background-color: #757575; }");
	}
	else {
		// 其他按钮样式
		button->setStyleSheet(
			"QPushButton {\n"
			"    border-radius: 4px;\n"
			"    background-color: #2d99a1;\n"
			"    color: #f0f0f0;\n"
			"    border: 2px solid transparent;\n"  // 设置透明边框占位
			"    transition: background 0.15s, box-shadow 0.2s;\n"
			"}\n"
			"\n"
			"QPushButton:hover {\n"
			"    background-color: #37b6bd;\n"
			"}\n"
			"\n"
			"QPushButton:pressed {\n"
			"    background-color: #134447;\n"
			"    border: 2px solid #37b6bd;\n"
			"}\n"
			"\n"
			"QPushButton:checked {\n"
			"    background-color: #134447;\n"
			"    border: 2px solid #37b6bd;\n"
			"}\n"
			"\n"
			"QPushButton:disabled {\n"
			"    background-color: #7bb5b7;\n"
			"    color: #e0e0e0;\n"
			"    border: none;\n"
			"}"
		);
	}

	connect(button, &QPushButton::clicked, this, &BaseDialog::onButtonClicked);

	// 当添加第一个按钮时，显示按钮区域
	if (m_buttons.isEmpty()) {
		m_buttonFrame->setFixedHeight(60);
		m_buttonFrame->show();
	}

	m_buttons.append(button);
	m_buttonLayout->addWidget(button);
}

void BaseDialog::setButtonText(int role, const QString& text)
{
	for (QPushButton* button : m_buttons) {
		if (button->property("role").toInt() == role) {
			button->setText(text);
			break;
		}
	}
}

void BaseDialog::setDefaultButton(int role)
{
	for (QPushButton* button : m_buttons) {
		if (button->property("role").toInt() == role) {
			button->setDefault(true);
			button->setFocus();
			break;
		}
	}
}

void BaseDialog::setDialogSize(const QSize& size)
{
	// 先重置最小尺寸限制，允许窗口缩小
	setMinimumSize(0, 0);
	resize(size);
	setMinimumSize(size);
}

void BaseDialog::setResizable(bool resizable)
{
	if (resizable) {
		setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	}
	else {
		setFixedSize(size());
	}
}

void BaseDialog::enableAnimation(bool enable)
{
	m_animationEnabled = enable;
}

void BaseDialog::setDialogPosition(const QPoint& point)
{
	m_customPosition = point;
}

void BaseDialog::onButtonClicked()
{
	QPushButton* button = qobject_cast<QPushButton*>(sender());
	if (button) {
		int role = button->property("role").toInt();
		emit buttonClicked(role);

		// 具体实现窗口设置
		//if (role == 0) {
		//	//accept();
		//}
		//else if (role == 1) {
		//	reject();
		//}
	}
}

void BaseDialog::paintEvent(QPaintEvent* event)
{
	Q_UNUSED(event)
		// 基类已经处理了绘制，这里可以添加额外的绘制逻辑
}

void BaseDialog::showEvent(QShowEvent* event)
{
	QDialog::showEvent(event);

	QScreen* screen = QApplication::primaryScreen();
	if (screen) {
		QRect screenRect = screen->availableGeometry();
		move(m_customPosition);
	}

	if (m_animationEnabled) {
		setWindowOpacity(0);
		m_fadeAnimation->setStartValue(0.0);
		m_fadeAnimation->setEndValue(1.0);
		m_fadeAnimation->start();
	}
}

void BaseDialog::closeEvent(QCloseEvent* event)
{
	QDialog::closeEvent(event);
}

bool BaseDialog::eventFilter(QObject* obj, QEvent* event)
{
	if (obj == m_titleFrame) {
		static QPoint dragPosition;
		static bool dragging = false;

		if (event->type() == QEvent::MouseButtonPress) {
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (mouseEvent->button() == Qt::LeftButton) {
				dragPosition = mouseEvent->globalPosition().toPoint() - frameGeometry().topLeft();
				dragging = true;
				return true;
			}
		}
		else if (event->type() == QEvent::MouseMove) {
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (dragging && (mouseEvent->buttons() & Qt::LeftButton)) {
				move(mouseEvent->globalPosition().toPoint() - dragPosition);
				return true;
			}
		}
		else if (event->type() == QEvent::MouseButtonRelease) {
			if (static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
				dragging = false;
				return true;
			}
		}
	}

	return QDialog::eventFilter(obj, event);
}