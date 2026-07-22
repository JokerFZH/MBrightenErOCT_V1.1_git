#pragma once

#include <QDialog>
#include "ui_AlgorithmDialog.h"

class AlgorithmDialog : public QDialog
{
    Q_OBJECT

public:
    AlgorithmDialog(QWidget *parent = nullptr);
    ~AlgorithmDialog();
    std::string getMode();

    QString readConfig(QTreeWidget* tree);
private:
    Ui::AlgorithmDialogClass ui;
public slots:
    void on_btnOK_clicked();
};
