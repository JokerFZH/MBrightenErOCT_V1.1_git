#include "WaitDialog.h"
#include <QMovie>
#include <QPainter>
#include <QFile>
#include <QPainterPath>

WaitDialog::WaitDialog(QWidget *parent)
    : QDialog(parent)
{
    ui.setupUi(this);

    movie = new QMovie(":/run/resource/run.gif");
    ui.label->setMovie(movie); // 1. 设置要显示的 GIF 动画图片
    movie->start();         // 2. 启动动画
    setFixedSize(300,220);
    setWindowModality(Qt::NonModal);
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint);		//不显示进度条上的“最小化”“最大化”“关闭”
    this->setWindowTitle("Please wait ...");
}

WaitDialog::~WaitDialog()
{
    ui.label->movie()->stop();
}

void WaitDialog::paintEvent(QPaintEvent* event)
{
    //设置背景色;
    QPainter painter(this);
    QPainterPath pathBack;
    pathBack.setFillRule(Qt::WindingFill);
    pathBack.addRoundedRect(QRect(0, 0, this->width(), this->height()), 3, 3);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    //painter.fillPath(pathBack, QBrush(QColor(0x4a, 0x4a, 0x4a)));
    painter.fillPath(pathBack, QBrush(QColor(5, 3, 6)));

    return QWidget::paintEvent(event);
}
