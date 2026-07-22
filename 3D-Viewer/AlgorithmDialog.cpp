#include "AlgorithmDialog.h"
#include <QTableWidgetItem>

using namespace std;
#include <QXmlStreamReader>
#include <QFile>
#include <iostream>
#include <QTreeWidget>
using namespace std;

QString AlgorithmDialog::readConfig(QTreeWidget *tree)
{
    tree->setColumnCount(1); //设置列数
    tree->setHeaderLabel(QString::fromUtf8("图像模型")); //设置头的标题
    tree->expandAll();
    QFile file;         //需要打开的文件
    QString nodename;   //节点的名字
    QString OutPut;     //最终输出的内容
    QString str = qApp->applicationDirPath() + "/algorithm/config.xml";

    file.setFileName(str);   //查找xml文件的路径
    if (!file.exists())
    {
        qDebug() << "testconfig.xml文件不存在";
    }
    else
    {
        //qDebug() << "testconfig.xml文件存在";
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))   //打开文件
    {
        //qDebug() << "打开文件失败!";
    }
    else
    {
        QXmlStreamReader xmlreader(&file);   //读取xml文件的迭代器
        qDebug() << str << " 文件存在,且打开文件成功!";
        xmlreader.readNextStartElement();
        while (!xmlreader.atEnd() || !xmlreader.hasError())   //当文件没有结束且没有出错执行下面的代码
        {

            xmlreader.readNextStartElement();          //找到非根节点下的第一个子节点
            nodename = xmlreader.name().toString();    //第一个子节点Data
            
            if (nodename == "Mode" && xmlreader.isStartElement())    //如果是第一个子节点的开始执行下列代码
            {
                cout << "Mode  --------------" << endl;
                std::cout << xmlreader.attributes().value("name").toString().toStdString()<<endl;        //读取出附加信息
                std::cout << xmlreader.attributes().value("comment").toString().toStdString() << endl;
                QStringList qstrlst;
                qstrlst.append(xmlreader.attributes().value("comment").toString());;
                QTreeWidgetItem* items1 = new QTreeWidgetItem(tree);
                items1->setText(0, QString::fromUtf8(xmlreader.attributes().value("comment").toString().toStdString()));
                items1->setData(1,0,xmlreader.attributes().value("name").toString());
                //items1->setData(1, 1, xmlreader.attributes().value("comment").toString());
                while (!(nodename == "Mode" && xmlreader.isEndElement()))    //如果子节点中的内容没有结束
                {
                    xmlreader.readNextStartElement();
                    nodename = xmlreader.name().toString();
                    if (nodename == "item" && xmlreader.isStartElement())
                    {
                        QTreeWidgetItem* items2 = new QTreeWidgetItem(items1, QStringList(QString("Band1")));
                        items1->addChild(items2);
                        while (!(nodename == "item" && xmlreader.isEndElement()))
                        {
                            xmlreader.readNextStartElement();
                            nodename = xmlreader.name().toString();
                            QString eText =  xmlreader.readElementText();
                            if (nodename != "item")
                            {
                                if (nodename == "name")
                                {
                                    items2->setData(1, 1, eText);
                                }
                                else if (nodename == "comment")
                                {
                                    items2->setText(0, eText);
                                    items2->setData(1, 2, eText);
                                }
                                else if (nodename == "para")
                                {
                                    items2->setData(1, 3, eText);
                                }
                                
                            }

                        }
                    }
                }
            }
        }
        file.close();
        return OutPut;
    }
}










AlgorithmDialog::AlgorithmDialog(QWidget *parent)
    : QDialog(parent)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(QString::fromUtf8(":/logo/resource/3D.ico")));
  //  QString strlistColor = "background-color:#202020;";
   // ui.tbMode->setEditTriggers(QAbstractItemView::NoEditTriggers); //设置表格内容不可编辑
   // ui.tbMode->setSelectionBehavior(QAbstractItemView::SelectRows);//设置选择行为时每次一行
   // ui.tbMode->setShowGrid(false); //设置不显示格子线
  //  ui.tbMode->setFrameShape(QFrame::NoFrame);//设置无边框
    //ui.tbMode->viewport()->setStyleSheet(strlistColor);

    readConfig(ui.tree);


    //ui.tbMode->setColCount(2);
    //int iRow = ui.tbMode->rowCount();
    //ui.tbMode->setRowCount(iRow + 1);//总行数增加1
    //
    ////"denoise"和"seg" 控制选择去噪还是分割

    ////QTableWidgetItem* item00 = new QTableWidgetItem();
    ////item00->setText("denoise");
    ////QTableWidgetItem* item01 = new QTableWidgetItem();
    ////item01->setText(QString::fromLocal8Bit("去噪"));
    ////item->setForeground(QBrush(Qt::white));//#设置字体颜色为绿色
    //ui.tbMode->setItem(iRow, 0, new QTableWidgetItem("denoise"));
    //ui.tbMode->setItem(iRow, 1, new QTableWidgetItem(QString::fromLocal8Bit("去噪")));


    //iRow = ui.tbMode->rowCount();
    //ui.tbMode->setRowCount(iRow + 1);//总行数增加1
    //ui.tbMode->setItem(iRow, 0, new QTableWidgetItem("seg")); //添加到界面
    //QString str = QString::fromUtf8(" 分 割1 ");//分割噪
    //ui.tbMode->setItem(iRow, 1, new QTableWidgetItem(str.toLocal8Bit()));

   // connect(ui.btnOK, SIGNAL(clicked()), this, SLOT(accept()));
    connect(ui.btnCancel, SIGNAL(clicked()), this, SLOT(reject()));

  //  QTreeWidget* tree = new QTreeWidget();
}

AlgorithmDialog::~AlgorithmDialog()
{}

void AlgorithmDialog::on_btnOK_clicked()
{
    QTreeWidgetItem* itemTree = ui.tree->currentItem();
    if (itemTree == nullptr) return;
    if (itemTree->parent() == nullptr)
    {
        //reject();
    }
    else
    {
        accept();
    }
}

string AlgorithmDialog::getMode()
{
    QTreeWidgetItem  *itemTree =  ui.tree->currentItem();
    //itemTree->parent()->data(1, 0);
    QString name = itemTree->data(1, 0).toString();
    QString model = itemTree->data(1, 1).toString();
    //int row = ui.tbMode->currentRow();
   // QTableWidgetItem* item = ui.tbMode->item(row, 0);;
    return model.toStdString();
}
