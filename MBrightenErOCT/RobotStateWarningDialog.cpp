#include "RobotStateWarningDialog.h"

RobotStateWarningDialog::RobotStateWarningDialog(QWidget* parent)
	: BaseDialog(parent, BaseDialog::Custom)
	, ui(nullptr)
	, m_contentWidget(nullptr)
	, m_robotState(RS_Ready)
	, m_escapeButtonClicked(false)
{
	// 设置对话框标题和基本属性
	setDialogTitle("机器人状态警告");
	setDialogSize(QSize(600, 500));
	setDialogPosition(QPoint(660, 315));
	setBackgroundColor(QColor("#2e2f3c"));
	setResizable(false);

	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::RobotStateWarningDialog();
	ui->setupUi(m_contentWidget);

	// 将内容widget设置到BaseDialog中
	setContentWidget(m_contentWidget);

	// 连接按钮的按下信号
	connect(ui->robotEscapeButton, &QPushButton::pressed, this, &RobotStateWarningDialog::onRobotEscapeButtonPressed);
	connect(ui->robotEscapeButton, &QPushButton::released, this, &RobotStateWarningDialog::onRobotEscapeButtonReleased);
}

RobotStateWarningDialog::~RobotStateWarningDialog()
{
	if (ui) {
		delete ui;
		ui = nullptr;
	}
}

void RobotStateWarningDialog::setRobotStateInfo(robotState state, const QString& message)
{
	m_robotState = state;

	// 重置按钮状态（新的状态警告时重置）
	m_escapeButtonClicked = false;

	// 设置机器人状态类型
	QString stateName = getRobotStateName(state);
	ui->stateLabel->setText(QString("机器人状态：%1").arg(stateName));

	// 设置详细信息
	QString detailMessage = QString("检测到机器人处于异常状态，请及时处理。\n\n");

	if (!message.isEmpty()) {
		detailMessage += QString("详细信息：\n%1\n\n").arg(message);
	}

	detailMessage += QString("说明：\n");
	detailMessage += getRobotStateDescription(state);

	ui->messageTextEdit->setText(detailMessage);

	// 根据机器人状态更新UI
	updateUIForRobotState();
}

void RobotStateWarningDialog::showEvent(QShowEvent* event)
{
	BaseDialog::showEvent(event);

	// 每次显示弹窗时重置按钮状态
	m_escapeButtonClicked = false;

	if (ui && ui->robotEscapeButton) {
		ui->robotEscapeButton->setEnabled(true);
		ui->robotEscapeButton->setText(QStringLiteral("一键恢复"));
	}

	// 清空状态提示
	if (ui && ui->statusLabel) {
		ui->statusLabel->clear();
	}
}

QString RobotStateWarningDialog::getRobotStateName(robotState state)
{
	switch (state) {
	case RS_EmergencyStop:
		return "急停";
	case RS_Disabled:
		return "去使能";
	case RS_PowerOff:
		return "断电";
	case RS_ControllerDisconnected:
		return "控制器断开";
	case RS_CollisionStop:
		return "碰撞停车";
	case RS_Error:
		return "错误";
	case RS_Move:
		return "运动";
	case RS_Ready:
		return "就绪";
	default:
		return "未知";
	}
}

QString RobotStateWarningDialog::getRobotStateDescription(robotState state)
{
	switch (state) {
	case RS_EmergencyStop:
		return "机器人处于急停状态，所有运动已停止。\n"
			"请检查急停按钮是否被按下，确认安全后解除急停。\n"
			"解除急停后，请点击“一键恢复”按钮，等待机器人恢复就绪。";
	case RS_Disabled:
		return "机器人处于去使能状态，无法执行运动指令。\n"
			"请检查：机器人是否已上电\n"
			"确认安全条件满足后，请点击“一键恢复”按钮，等待机器人恢复就绪。";
	case RS_PowerOff:
		return "机器人本体供电已切断，处于断电状态。\n"
			"请检查：\n"
			"1. 电箱电源是否开启\n"
			"2. 电源线缆是否连接正常\n"
			"3. 电源开关是否处于开启状态\n"
			"确认电源正常后，请点击“一键恢复”按钮，等待机器人恢复就绪。";
	case RS_ControllerDisconnected:
		return "机器人控制器连接已断开。\n"
			"请检查：\n"
			"1. 网络连接是否正常\n"
			"2. 控制器电源是否开启\n"
			"3. 通信线缆是否连接牢固\n"
			"连接恢复后，请点击“一键恢复”按钮，等待机器人恢复就绪。";
	case RS_Error:
		return "机器人检测到错误状态。\n"
			"请点击“一键恢复”按钮，等待机器人恢复就绪。";
	case RS_CollisionStop:
		return "机器人检测到碰撞，已紧急停止运动。\n"
			"请检查：\n"
			"1. 机器人周围是否有障碍物\n"
			"2. 机器人运动轨迹是否正常\n"
			"3. 是否存在外力干扰\n"
			"确认安全并排除碰撞因素后，请点击“一键恢复”按钮，等待机器人恢复就绪。";
	case RS_Move:
		return "机器人正在运动中。";
	case RS_Ready:
		return "机器人已恢复至就绪状态，可以正常工作。\n"
			"窗口将在稍后自动关闭。";
	default:
		return "未知状态，请联系技术支持。";
	}
}

void RobotStateWarningDialog::updateStatusLabel(const QString& status)
{
	if (ui && ui->statusLabel) {
		ui->statusLabel->setText(status);
	}
}

QPushButton* RobotStateWarningDialog::getRobotEscapeButton() const
{
	return ui ? ui->robotEscapeButton : nullptr;
}

void RobotStateWarningDialog::updateUIForRobotState()
{
	// 只在Ready状态时修改按钮文本，其他状态保持"一键恢复"
	if (m_robotState == RS_Ready) {
		ui->robotEscapeButton->setEnabled(true);
		ui->robotEscapeButton->setText(QStringLiteral("机器人已恢复，窗口即将关闭"));
	}
	else if (m_robotState == RS_EmergencyStop)
	{
		ui->robotEscapeButton->setEnabled(true);
		ui->robotEscapeButton->setText(QStringLiteral("一键恢复"));
	}
}

void RobotStateWarningDialog::onRobotEscapeButtonPressed()
{
	// 检查按钮是否已经被点击过
	if (m_escapeButtonClicked) {
		return;  // 已经点击过，直接返回
	}

	m_escapeButtonClicked = true;
	ui->robotEscapeButton->setEnabled(false);

	// 点击后统一显示提示文本，并保持禁用状态
	ui->robotEscapeButton->setText(QStringLiteral("机器人恢复中，请等待......"));

	// 发送信号给外部
	emit robotEscapeButtonPressed();
}

void RobotStateWarningDialog::onRobotEscapeButtonReleased()
{
	// 只有在按钮已被按下的情况下才发送释放信号
	if (m_escapeButtonClicked) {
		emit robotEscapeButtonReleased();
	}
}

