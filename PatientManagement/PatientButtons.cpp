#include "PatientButtons.h"
#include <QDate>
#include "AdvancedFilterDialog.h"
#include "FilterDialog.h"
#include "ChangeInfoDialog.h"
#include "NewPatientDialog.h"
#include "../DBControl/CurContext.h"
#include "ui_PatientButtons.h"  
#include "PatientManager.h"
#include "PatientTable.h"

PatientButtons::PatientButtons(QWidget* parent)
	: QWidget(parent)
	, ui(new Ui::PatientButtons)
{
	ui->setupUi(this);
	initUI();
}

PatientButtons::~PatientButtons()
{
}

void PatientButtons::initUI()
{
	ui->start_dateEdit->setCalendarPopup(true);
	ui->end_dateEdit->setCalendarPopup(true);
	updateDateRange();
	connect(ui->new_pushButton, &QPushButton::clicked, this, &PatientButtons::onNewButtonClicked); //连接新建按钮 槽函数
	connect(ui->advanced_pushButton, &QPushButton::clicked, this, &PatientButtons::onAdvancedButtonClicked);
	connect(ui->change_pushButton, &QPushButton::clicked, this, &PatientButtons::onChangeButtonClicked);
	connect(ui->today_pushButton, &QPushButton::clicked, this, &PatientButtons::onTodayButtonClicked);
	connect(ui->filter_pushButton, &QPushButton::clicked, this, &PatientButtons::onFilterButtonClicked);

	// 连接单选按钮信号
	connect(ui->week_radioButton, &QRadioButton::clicked, this, &PatientButtons::updateDateRange);
	connect(ui->month_radioButton, &QRadioButton::clicked, this, &PatientButtons::updateDateRange);
	connect(ui->halfyear_radioButton, &QRadioButton::clicked, this, &PatientButtons::updateDateRange);
	connect(ui->year_radioButton, &QRadioButton::clicked, this, &PatientButtons::updateDateRange);
	connect(ui->search_pushButton, &QPushButton::clicked, this, &PatientButtons::onSearchClicked);

	// 默认按周
	ui->week_radioButton->setChecked(true);

	updateDateRange();
	// 设置日期编辑器的最大日期为今天
	ui->start_dateEdit->setMaximumDate(QDate::currentDate());
	ui->end_dateEdit->setMaximumDate(QDate::currentDate());

	// 安装事件过滤器
	ui->start_dateEdit->installEventFilter(this);
	ui->end_dateEdit->installEventFilter(this);
}

QStringList PatientButtons::generateBackRangeDates(int start, int end) 
{
	QStringList list;
	QDate today = QDate::currentDate();
	for (int i = start; i >= end; --i) 
	{
		QDate d = today.addDays(-i);
		list << d.toString("yyyy/M/d");
	}
	return list;
}

void PatientButtons::onChangeButtonClicked()
{
	emit requestSelectionCheck();
	ui->lbInfo->clear();
	if (!m_hasSelection) 
	{
		ui->lbInfo->setText("请先选择要修改的患者！");
		return;
	}

	ExamReport& currentPatient = CurContext::GetInstance()->curExamReport();

	ChangeInfoDialog dlg(this);
	dlg.setExamReport(currentPatient);
	connect(&dlg, &ChangeInfoDialog::patientInfoChanged,
		this, &PatientButtons::patientInfoChanged);
	dlg.exec();
}

void PatientButtons::onSelectionCheckResult(bool hasSelection)
{
	m_hasSelection = hasSelection;
}

void PatientButtons::onNewButtonClicked()
{
	NewPatientDialog dlg(this);
	
	connect(&dlg, &NewPatientDialog::newPatientAdded,
		this, &PatientButtons::newPatientCreated);
	dlg.exec();  
}

void PatientButtons::onAdvancedButtonClicked()
{
	AdvancedFilterDialog dlg(this);
	connect(&dlg, &AdvancedFilterDialog::advancedSearchRequested,
		this, &PatientButtons::advancedSearchRequested);
	dlg.exec();
}

void PatientButtons::onSearchClicked() 
{
	QString name = ui->name_lineEdit->text().trimmed();
	QString id = ui->id_lineEdit->text().trimmed();
	QString idCard = ui->idCard_lineEdit->text().trimmed();
	QDate start = ui->start_dateEdit->date();
	QDate end = ui->end_dateEdit->date();

	if (start > end) 
	{
		ui->lbInfo->setText("结束时间早于开始时间，请重新选择！");
		return;
	}
	ui->lbInfo->clear();
	emit searchRequested(name, id, idCard, start, end);
}

void PatientButtons::updateDateRange()
{
	QDate today = QDate::currentDate();
	int daysToShow = 0;
	if (ui->week_radioButton->isChecked()) 
	{
		daysToShow = 7;
	}
	else if (ui->month_radioButton->isChecked()) 
	{
		daysToShow = 30;
	}
	else if (ui->halfyear_radioButton->isChecked()) 
	{
		daysToShow = 180;
	}
	else if (ui->year_radioButton->isChecked()) 
	{
		daysToShow = 365;
	}

	QDate startDate = today.addDays(-(daysToShow - 1));
	QDate endDate = today;

	// 设置有效选择区间
	ui->start_dateEdit->setMinimumDate(startDate);
	ui->start_dateEdit->setMaximumDate(endDate);
	ui->start_dateEdit->setDate(startDate);// 默认今天

	ui->end_dateEdit->setMinimumDate(startDate);
	ui->end_dateEdit->setMaximumDate(endDate);
	ui->end_dateEdit->setDate(endDate);  // 默认最早日期
}

void PatientButtons::onTodayButtonClicked()
{
	QDate today = QDate::currentDate();
	emit requestShowTodayPatients(today);
}


bool PatientButtons::eventFilter(QObject* watched, QEvent* event)
{
	if ((watched == ui->start_dateEdit || watched == ui->end_dateEdit) &&
		event->type() == QEvent::MouseButtonPress) 
	{

		// 单次定时器，等待日历控件出现
		QTimer::singleShot(50, this, [this]() 
			{
			QCalendarWidget* calendar = findCalendarWidget();
			if (calendar) {
				customizeCalendar(calendar);
			}
			});
	}
	return QWidget::eventFilter(watched, event);
}

QCalendarWidget* PatientButtons::findCalendarWidget()
{
	// 查找当前由 QDateEdit 弹出的日历控件
	// 当尚未真正弹出日历（只点在边框、无 popup 出现）时，
	// QApplication::activePopupWidget() 可能为 nullptr，直接解引用会导致崩溃。

	QWidget* popup = QApplication::activePopupWidget();
	if (!popup)
	{
		// 当前没有任何 popup，直接返回 nullptr，调用需要做判空处理
		return nullptr;
	}

	QList<QCalendarWidget*> calendars = popup->findChildren<QCalendarWidget*>();
	if (!calendars.isEmpty())
	{
		return calendars.first();
	}
	return nullptr;
}

void PatientButtons::customizeCalendar(QCalendarWidget* calendar)
{
	if (!calendar)
		return;

	// 设置周末颜色
	QTextCharFormat weekendFormat;
	weekendFormat.setForeground(QBrush(QColor("#2d99a1"))); // 与普通日期相同的颜色
	calendar->setWeekdayTextFormat(Qt::Saturday, weekendFormat);
	calendar->setWeekdayTextFormat(Qt::Sunday, weekendFormat);
}

void PatientButtons::onFilterButtonClicked()
{
	FilterDialog dlg(this);

	// 列显示状态改变信号
	emit requestColumnVisibility(&dlg);
	connect(&dlg, &FilterDialog::columnVisibilityChanged,
		this, &PatientButtons::columnVisibilityChanged);

	dlg.exec();
}