#pragma once

#include <QDialog>
#include "ui_Help.h"

class Help : public QDialog
{
    Q_OBJECT

public:
    Help(QWidget *parent = nullptr);
    ~Help();

private:
    Ui::HelpClass ui;
};
