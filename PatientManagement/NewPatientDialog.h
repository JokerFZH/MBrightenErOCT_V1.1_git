#pragma once
#ifndef NEWPATIENTDIALOG_H  
#define NEWPATIENTDIALOG_H  

#include <QDialog>  
#include <QDateTime>
#include <QStringList>

#include "patientmanager_global.h" 
#include "../DBControl/Common.h"
#include "../CustomQtWidgets/BaseDialog.h"
class LabelSelectorDialog;
QT_BEGIN_NAMESPACE
namespace Ui {
    class NewPatientDialog; 
}
QT_END_NAMESPACE

class PATIENTMANAGER_EXPORT NewPatientDialog : public BaseDialog
{
    Q_OBJECT

public:
    explicit NewPatientDialog(QWidget* parent = nullptr);
    ~NewPatientDialog();

signals:
    
    void newPatientAdded(ExamReport& er);

public:
    //页面内容初始化 
    void init_Patient_Interface();

    void connect_all_slots();
    //更新年份页面 
    void updateButtonStates();

    // 为所有页面的年份按钮连接信号 
    void year_btn_connect();

    // 为所有页面的月份按钮连接信号 
    void month_btn_connect();

    // 为所有页面的日按钮连接信号 
    void day_btn_connect();

    // 定义按钮样式（包含悬停和聚焦效果）
    const QString buttonStyle = R"(
        QPushButton {
            background-color: #3e4052;
            color: rgb(255, 255, 255);
            border-radius: 2px;
            border: 1px solid transparent; /* 默认透明边框，避免大小变化 */
        }
        QPushButton:hover, QPushButton:focus {
            border: 2px solid #2d99a1; /* 鼠标悬停或聚焦时高亮边框 */
        }
    )";

    // 当前日期年份 
    const int currentDateYear = QDateTime::currentDateTime().date().year();

private:
    // UI 指针 
    Ui::NewPatientDialog* ui;
    // 内容部件 
    QWidget* m_contentWidget;
    // 性别变量 
    int Gender;

    QPushButton* m_selectedYearButton = nullptr; // 记录当前选中的年按钮
    QPushButton* m_selectedMonthButton = nullptr; // 记录当前选中的月按钮
    QPushButton* m_selectedDayButton = nullptr; // 记录当前选中的日按钮

    // 籍贯 
    QStringList m_nativePlaceList = {
    "北京", "上海", "天津", "重庆",
    "河北", "山西", "辽宁", "吉林", "黑龙江", "江苏", "浙江",
    "安徽", "福建", "江西", "山东", "河南", "湖北", "湖南",
    "广东", "海南", "四川", "贵州", "云南", "陕西", "甘肃",
    "青海", "台湾", "内蒙古", "广西", "西藏", "宁夏", "新疆", "香港", "澳门"
    };
    LabelSelectorDialog* m_labelDialog = nullptr;
protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
private slots:
    void onpre_pushButtonClicked();//上一页 
    void onnext_pushButtonClicked();//下一页 
    void handleButtonClick();//给年按钮做处理 
    void month_handleButtonClick();//给月按钮做处理 
    void day_handleButtonClick();//给日按钮做处理 
    void nationality_comboBox_currentIndexChanged(int index);//国家下拉框 
    void onOk_pushButtononClicked();//确定按钮被点击 
    void onCancel_pushButtonClicked();//取消按钮被点击 
private:   
    void setupButtonGrid();//给页面生成 年份按钮 
    void updateDayButtonsState(); // 根据选中的年月更新日按钮状态
};
#endif // NEWPATIENTDIALOG_H  