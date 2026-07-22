#pragma once
#ifndef UPDATERECORDDIALOG_H
#define UPDATERECORDDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QEvent>
#include "../DBControl/Common.h"

class LabelSelectorDialog;

class UpdateRecordDialog : public QDialog
{
    Q_OBJECT
public:
    explicit UpdateRecordDialog(QWidget* parent = nullptr);
    ~UpdateRecordDialog();

    // 设置当前记录数据（显示用）
    void setRecordData(const ExamRecord& record, const QString& modeName);

    // 获取用户修改后的数据
    int getEyeType() const;           // 0=左眼, 1=右眼
    QString getComment() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void setupUI();
    void setupStyle();

    // 只读显示控件
    QLabel* m_labelRecordId;
    QLabel* m_labelExamId;
    QLabel* m_labelMode;
    QLabel* m_labelExamTime;
    QLabel* m_labelFilePath;
    QLabel* m_labelRecordIndex;

    // 可编辑控件
    QComboBox* m_comboEyeType;
    QLineEdit* m_textComment;  

    // 按钮
    QPushButton* m_btnConfirm;
    QPushButton* m_btnCancel;

    // 标签选择对话框
    LabelSelectorDialog* m_labelDialog;
    QString m_selectedLabels;
};

#endif // UPDATERECORDDIALOG_H