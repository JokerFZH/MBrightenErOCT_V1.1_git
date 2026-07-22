
#include "SingularityWarningDialog.h"

SingularityWarningDialog::SingularityWarningDialog(QWidget* parent)
	: BaseDialog(parent, BaseDialog::Custom)
	, ui(nullptr)
	, m_contentWidget(nullptr)
	, m_singularityType(SingularityType::NONE)
	, m_confidence(0.0)
	, m_escapeButtonClicked(false)
	, m_j5Angle(0.0) 
{
	// 设置对话框标题和基本属性
	setDialogTitle("机器人奇异点警告");
	setDialogSize(QSize(600, 500));  // 增加高度以容纳按钮
	setDialogPosition(QPoint(660, 315));
	setBackgroundColor(QColor("#2e2f3c"));
	setResizable(false);

	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::SingularityWarningDialog();
	ui->setupUi(m_contentWidget);

	// 将内容widget设置到BaseDialog中
	setContentWidget(m_contentWidget);

	// 默认隐藏远离奇异点按钮（只在肘关节奇异点时显示）
	ui->escapeButton->setVisible(false);
	ui->jointMinusButton->setVisible(false);
	ui->jointPlusButton->setVisible(false);

	// 连接按钮的按下信号
	connect(ui->escapeButton, &QPushButton::pressed, this, &SingularityWarningDialog::onEscapeButtonPressed);
	connect(ui->escapeButton, &QPushButton::released, this, &SingularityWarningDialog::onEscapeButtonReleased);
	connect(ui->jointMinusButton, &QPushButton::clicked, this, &SingularityWarningDialog::onJointMinusButtonClicked);
	connect(ui->jointPlusButton, &QPushButton::clicked, this, &SingularityWarningDialog::onJointPlusButtonClicked);
	connect(ui->SingularityRobotArmReset, &QPushButton::clicked, this, &SingularityWarningDialog::onSingularityRobotArmResetClicked);
}

SingularityWarningDialog::~SingularityWarningDialog()
{
	if (ui) {
		delete ui;
		ui = nullptr;
	}
}

void SingularityWarningDialog::setSingularityInfo(SingularityType type, const QString& message, double confidence)
{
	m_singularityType = type;
	m_confidence = confidence;

	// 重置按钮状态（新的奇异点警告时重置）
	m_escapeButtonClicked = false;

	// 从 message 中解析 J5 角度（用于碰撞点判断方向）
	m_j5Angle = 0.0;
	if (type == SingularityType::COLLISION_SINGULARITY || type == SingularityType::WRIST_SINGULARITY) {
		// message 格式类似: "碰撞点检测：J5=-135.23°，..."
		int j5Pos = message.indexOf("J5=");
		if (j5Pos != -1) {
			int degreePos = message.indexOf("°", j5Pos);
			if (degreePos != -1) {
				QString j5Str = message.mid(j5Pos + 3, degreePos - j5Pos - 3);
				bool ok = false;
				double j5Value = j5Str.toDouble(&ok);
				if (ok) {
					m_j5Angle = j5Value;
				}
			}
		}
	}

	// 设置奇异点类型
	QString typeName = getSingularityTypeName(type);
	ui->typeLabel->setText(QString("奇异点类型：%1").arg(typeName));

	// 设置详细信息
	QString detailMessage = QString("检测到机器人接近奇异点位置，已自动停止运动。\n\n");
	detailMessage += QString("详细信息：\n%1\n\n").arg(message);
	detailMessage += QString("说明：\n");

	switch (type) {
	case SingularityType::WRIST_SINGULARITY:
		detailMessage += "腕关节奇异点：机器人J5关节处于0°附近，J4和J6轴平行，\n";
		detailMessage += "此时机器人末端姿态自由度丧失，无法进行精确的姿态控制。\n";
		detailMessage += "建议：\n";
		detailMessage += "1. 您可以长按下方的\"远离奇异点\"按钮，让机器人自动远离奇异点区域。\n";
		detailMessage += "2. 或者手动点击单关节移动按钮，当机器人处于安全范围时警告弹窗会自动关闭。";
		break;
	case SingularityType::SHOULDER_SINGULARITY:
		detailMessage += "肩关节奇异点：J2-J4关节共线且垂直于基座，\n";
		detailMessage += "此时机器人无法确定J1关节的唯一解，可能导致异常速度。\n";
		detailMessage += "建议：\n";
		detailMessage += "1. 您可以长按下方的\"远离奇异点\"按钮，让机器人自动远离奇异点区域。\n";
		detailMessage += "2. 或者手动点击单关节移动按钮，当机器人处于安全范围时警告弹窗会自动关闭。";
		break;
	case SingularityType::ELBOW_SINGULARITY:
		detailMessage += "肘关节奇异点：J3关节处于0°附近，机器人手臂完全伸展，\n";
		detailMessage += "此时末端位置的可达性受限，运动方向存在盲点。\n";
		detailMessage += "建议：收缩手臂，使J3关节远离0°位置。\n\n";
		detailMessage += "进一步建议：\n";
		detailMessage += "1. 您可以长按下方的\"远离奇异点\"按钮，让机器人自动远离奇异点区域。\n";
		detailMessage += "2. 或者手动点击单关节移动按钮，当机器人处于安全范围时警告弹窗会自动关闭。";
		break;
	case SingularityType::COLLISION_SINGULARITY:
		detailMessage += "碰撞点检测：J5关节角度超出安全区间。\n";
		detailMessage += "此为易发生机械干涉的危险区域，请立即调整J5角度远离当前区间！\n\n";
		detailMessage += "建议：\n";
		detailMessage += "1. 您可以长按下方的\"远离奇异点\"按钮，让机器人自动远离奇异点区域。\n";
		detailMessage += "2. 或者手动点击单关节移动按钮，当机器人处于安全范围时警告弹窗会自动关闭。";
		break;
	default:
		detailMessage += "未知奇异点类型。";
		break;
	}

	ui->messageTextEdit->setText(detailMessage);

	// 设置危险程度
	int confidencePercent = static_cast<int>(confidence * 100);
	QString confidenceDesc = getConfidenceDescription(confidence);
	ui->confidenceLabel->setText(QString("危险程度：%1% - %2").arg(confidencePercent).arg(confidenceDesc));

	// 根据奇异点类型更新UI
	updateUIForSingularityType();
}

QString SingularityWarningDialog::getSingularityTypeName(SingularityType type)
{
	switch (type) {
	case SingularityType::WRIST_SINGULARITY:
		return "腕关节奇异点";
	case SingularityType::SHOULDER_SINGULARITY:
		return "肩关节奇异点";
	case SingularityType::ELBOW_SINGULARITY:
		return "肘关节奇异点";
	case SingularityType::COLLISION_SINGULARITY:
		return "碰撞点";
	default:
		return "未知";
	}
}

QString SingularityWarningDialog::getConfidenceDescription(double confidence)
{
	if (confidence >= 0.9) {
		return "极度危险";
	}
	else if (confidence >= 0.7) {
		return "高度危险";
	}
	else if (confidence >= 0.5) {
		return "中度危险";
	}
	else if (confidence >= 0.3) {
		return "低度危险";
	}
	else {
		return "轻微危险";
	}
}

void SingularityWarningDialog::updateStatusLabel(const QString& status)
{
	if (ui && ui->statusLabel) {
		ui->statusLabel->setText(status);
	}
}

QPushButton* SingularityWarningDialog::getEscapeButton() const
{
	return ui ? ui->escapeButton : nullptr;
}

QPushButton* SingularityWarningDialog::getJointMinusButton() const
{
	return ui ? ui->jointMinusButton : nullptr;
}

QPushButton* SingularityWarningDialog::getJointPlusButton() const
{
	return ui ? ui->jointPlusButton : nullptr;
}

void SingularityWarningDialog::updateUIForSingularityType()
{
	// 统一重置按钮显隐与文本
	ui->escapeButton->setVisible(false);
	ui->escapeButton->setEnabled(false);
	ui->jointMinusButton->setVisible(false);
	ui->jointPlusButton->setVisible(false);

	switch (m_singularityType)
	{
	case SingularityType::WRIST_SINGULARITY:
		// 腕关节奇异点：调整 J5
		ui->escapeButton->setVisible(true);
		ui->escapeButton->setEnabled(true);
		ui->escapeButton->setText("一键远离奇异点 (J5±)");

		ui->jointMinusButton->setVisible(true);
		ui->jointPlusButton->setVisible(true);
		ui->jointMinusButton->setText("J5 -1°");
		ui->jointPlusButton->setText("J5 +1°");
		break;

	case SingularityType::SHOULDER_SINGULARITY:
		// 肩关节奇异点：调整 J2
		ui->escapeButton->setVisible(true);
		ui->escapeButton->setEnabled(true);
		ui->escapeButton->setText("一键远离奇异点 (J2±)");

		ui->jointMinusButton->setVisible(true);
		ui->jointPlusButton->setVisible(true);
		ui->jointMinusButton->setText("J2 -1°");
		ui->jointPlusButton->setText("J2 +1°");
		break;

	case SingularityType::ELBOW_SINGULARITY:
		// 肘关节奇异点：调整 J3
		ui->escapeButton->setVisible(true);
		ui->escapeButton->setEnabled(true);
		ui->escapeButton->setText("一键远离奇异点 (J3+)");

		ui->jointMinusButton->setVisible(true);
		ui->jointPlusButton->setVisible(true);
		ui->jointMinusButton->setText("J3 -1°");
		ui->jointPlusButton->setText("J3 +1°");
		break;

	case SingularityType::COLLISION_SINGULARITY:
		// 碰撞点：根据 J5 角度正负调整
		ui->escapeButton->setVisible(true);
		ui->escapeButton->setEnabled(true);
		if (m_j5Angle < 0) {
			// J5 为负，需要增加 J5 角度（J5+）
			ui->escapeButton->setText("一键点击远离奇异点 (J5+)");
			ui->jointMinusButton->setText("J5 -1°");
			ui->jointPlusButton->setText("J5 +1°");
		}
		else {
			// J5 为正，需要减少 J5 角度（J5-）
			ui->escapeButton->setText("点击远离奇异点 (J5-)");
			ui->jointMinusButton->setText("J5 -1°");
			ui->jointPlusButton->setText("J5 +1°");
		}
		ui->jointMinusButton->setVisible(true);
		ui->jointPlusButton->setVisible(true);
		break;

	default:
		break;
	}
}

void SingularityWarningDialog::onEscapeButtonPressed()
{
	// 检查按钮是否已经被点击过
	if (m_escapeButtonClicked) {
		return;  // 已经点击过，直接返回
	}

	m_escapeButtonClicked = true;
	ui->escapeButton->setEnabled(false);
	ui->escapeButton->setText("正在远离奇异点...");

	// 发送信号给外部
	emit escapeButtonPressed();
}

void SingularityWarningDialog::onEscapeButtonReleased()
{
	// 只有在按钮已被按下的情况下才发送释放信号
	if (m_escapeButtonClicked) {
		emit escapeButtonReleased();
	}
}

void SingularityWarningDialog::onJointMinusButtonClicked()
{
	emit jointStepMinusClicked();
}

void SingularityWarningDialog::onJointPlusButtonClicked()
{
	emit jointStepPlusClicked();
}
void SingularityWarningDialog::onSingularityRobotArmResetClicked()
{
	emit singularityRobotArmResetClicked();
}