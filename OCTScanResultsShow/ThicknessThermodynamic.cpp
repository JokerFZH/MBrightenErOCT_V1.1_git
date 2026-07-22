#include "ThicknessThermodynamic.h"
#include <string>
#include <opencv2/opencv.hpp>
#include <QFile>
#include <QPainter>
#include <QPixmap>
#include "../ImageProcess/PicCommonUtil.h"
#include "../ImageProcess/LayerHandle.h"

ThicknessThermodynamic::ThicknessThermodynamic(QWidget *parent)
	: QWidget(parent)
{
	ui.setupUi(this);
    m_FirstLayerIndex = 0;
    m_SecondLayerIndex = 5;
    connect(ui.horizontalScrollBar, &QScrollBar::valueChanged,
        this, &ThicknessThermodynamic::onOpacityChanged, Qt::QueuedConnection);
}

ThicknessThermodynamic::~ThicknessThermodynamic()
{}

void ThicknessThermodynamic::SetPatientInfoTT(const ExamReport& report, const ExamRecord& record)
{
    if (record.mode_id != 16 && record.mode_id != 10) {
        //非黄斑OCTA
        return;
    }
    if (record.record_id != m_Record.record_id)
    {
        m_overlayLabel.clear();
        m_imgPath.clear();
        memset(&m_etdrs, 0, sizeof(m_etdrs));
        ui.label_allThick->clear();
        ui.label_centerThick->clear();
    }
	m_Report = report;
	m_Record = record;
    LoadBigEnface(record);
    LoadEnface(record);
    LoadThickness();
    LoadColorBar();
    LoadOriginal();
}

void ThicknessThermodynamic::setQlabelBackgroundImage(QLabel* label, QPixmap pixmap)
{
    // 保持比例缩放（不变形）
    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    label->setAlignment(Qt::AlignCenter);
    label->setScaledContents(true); // 适应Label大小
}

void ThicknessThermodynamic::setQlabelBackgroundImage(QLabel* label, const QString& path)
{
    if (!label) {
        qWarning() << "[setQlabelBackgroundImage] 错误：QLabel指针为空！";
        return;
    }

    if (!QFile::exists(path)) {
        qWarning() << "[setQlabelBackgroundImage] 错误：图片文件不存在 -" << path;
        return;
    }

    QPixmap pixmap(path);
    if (pixmap.isNull()) {
        qWarning() << "[setQlabelBackgroundImage] 错误：无法加载图片 -" << path;
        return;
    }
    setQlabelBackgroundImage(label, pixmap);

}

void ThicknessThermodynamic::drawSquareOnLabel(QLabel* label)
{
    if (!label || label->pixmap().isNull())
        return;

    QPixmap pix = label->pixmap().copy();
    int w = pix.width();
    int h = pix.height();

    double startRatio = 5.0 / 17.0;
    double sideRatio = 7.0 / 17.0;

    double x = w * startRatio;
    double y = h * startRatio;
    int sidex = w * sideRatio;
    int sidey = h * sideRatio;

    if (m_Record.offset_x < 1000 && m_Record.offset_y < 1000) {
        x += m_Record.offset_x * w / 400;
        y += m_Record.offset_y * h / 400;
    }

    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);

    QPen pen(Qt::black);
    pen.setWidth(2);
    painter.setPen(pen);

    painter.drawRect(x, y, sidex, sidey);

    label->setPixmap(pix);
}

void ThicknessThermodynamic::LoadBigEnface(const ExamRecord& record)
{
    std::string imgPath;
    QString defaultImgPath;
    imgPath = record.original_file_path.toStdString() + "/enface_merge.png";
    if (record.eye_type == 0)
    {
        //imgPath = record.original_file_path.toStdString() + "/enface_OS_0.tiff";
        defaultImgPath = "../resources/OCTA_left.png";
    }
    else
    {
        //imgPath = record.original_file_path.toStdString() + "/enface_OD_0.tiff";
        defaultImgPath = "../resources/OCTA_right.png";
    }
    cv::Mat mat = cv::imread(imgPath, cv::IMREAD_GRAYSCALE);

    if (!mat.empty())
    {
        QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        QPixmap pixmap = QPixmap::fromImage(img.copy());
        setQlabelBackgroundImage(ui.label_bigenface, pixmap);
    }
    else
    {
        setQlabelBackgroundImage(ui.label_bigenface, defaultImgPath);        
    }

    drawSquareOnLabel(ui.label_bigenface);

}

void ThicknessThermodynamic::LoadEnface(const ExamRecord& record)
{
    QString enfacePath = record.original_file_path + "/enface0.tiff";
    setQlabelBackgroundImage(ui.label_smenface, enfacePath);
}

void ThicknessThermodynamic::LoadThickness()
{

    CreateRetinalThickness();

    m_overlayLabel.setParent(ui.label_smenface);
    m_overlayLabel.setStyleSheet("background-color: transparent;");
    m_overlayLabel.setScaledContents(true);

    m_overlayLabel.resize(ui.label_smenface->size());

    onOpacityChanged(ui.horizontalScrollBar->value());
    if (m_thickMap) {
        m_overlayLabel.show();
    }
    else {
        m_overlayLabel.hide();
    }
}

void ThicknessThermodynamic::LoadColorBar()
{
    setQlabelBackgroundImage(ui.label_colorbar, m_barPath);
}

cv::Mat ThicknessThermodynamic::QPixmapToMat(const QPixmap& pixmap)
{
    if (pixmap.isNull())
        return cv::Mat();

    // 将 QPixmap 转换为 QImage
    QImage image = pixmap.toImage();

    // 确保图像为 8 位灰度格式
    if (image.format() != QImage::Format_Grayscale8)
    {
        image = image.convertToFormat(QImage::Format_Grayscale8);
    }

    // 构造 cv::Mat，共享 QImage 的数据（但随后 clone 深拷贝）
    cv::Mat mat(image.height(), image.width(), CV_8UC1,
        (void*)image.constBits(), image.bytesPerLine());

    // 深拷贝，避免 QImage 释放后数据失效
    return mat.clone();
}

QPixmap ThicknessThermodynamic::MatToQPixmap(const cv::Mat& mat)
{
    if (mat.empty())
        return QPixmap();

    QImage img;
    if (mat.type() == CV_8UC1)
    {
        img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        img = img.copy();			// 深拷贝
    }
    else if (mat.type() == CV_8UC3)
    {
        img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        img = img.rgbSwapped();		// BGR转RGB
        img = img.copy();			// 深拷贝
    }
    else
    {
        // 转换其他格式
        cv::Mat converted;
        mat.convertTo(converted, CV_8UC1);
        img = QImage(converted.data, converted.cols, converted.rows, converted.step, QImage::Format_Grayscale8);
        img = img.copy();			// 深拷贝
    }

    return QPixmap::fromImage(img);
}

void ThicknessThermodynamic::LoadOriginal()
{
    QString path = m_Record.original_file_path + "/original/";
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << (int)(m_etdrs.center_y);
    path += QString::fromStdString(oss.str());
    path += ".tiff";
    if (!QFile::exists(path)) {
        return; 
    }
    QPixmap scaledPixmap(path);
    cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
    cv::Rect averagedRect;
    averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
    if (averagedRect.width > 0 && averagedRect.height > 0) {
        cv::Mat croppedMat = averagedMat(averagedRect).clone();
        scaledPixmap = MatToQPixmap(croppedMat);
    }
    setQlabelBackgroundImage(ui.label_orileft, scaledPixmap);
    //setQlabelBackgroundImage(ui.label_oriright, m_Record.original_file_path + "/original/0001.tiff");
}

void ThicknessThermodynamic::onOpacityChanged(int value)
{
    if (!m_thickMap) {
        return;
    }
    qreal opacity = value / 100.0;

    QPixmap pix(m_imgPath);
    QImage img = pix.toImage();

    QImage transImg(img.size(), QImage::Format_ARGB32);
    transImg.fill(Qt::transparent);

    QPainter painter(&transImg);
    painter.setOpacity(opacity);
    painter.drawImage(0, 0, img);
    painter.end();

    m_overlayLabel.setPixmap(QPixmap::fromImage(transImg));
}

void ThicknessThermodynamic::CreateRetinalThickness()
{
    std::vector<cv::Mat> data;
    QString layerSegPath = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
    if (!LayerHandle::GetLayerSegData(layerSegPath.toStdString(), data)) {
        return;
    }
    QImage img;
    Thermodynamic::GetInstance()->initJetColor(0, 500);
    m_barPath = m_Record.original_file_path + "/LayerSeg/vertical_colorbar.png";
    int wid = ui.label_colorbar->size().width() / 5;
    Thermodynamic::GetInstance()->createVerticalColorBar(m_barPath.toStdString(), ui.label_colorbar->size().height(), 
        wid, ui.label_colorbar->size().width() - wid );
    //todo layer
    if (m_FirstLayerIndex < m_SecondLayerIndex) {
        Thermodynamic::GetInstance()->drawThicknessMapByAll(data, m_FirstLayerIndex, m_SecondLayerIndex, img);
    } 
    else {
        Thermodynamic::GetInstance()->drawThicknessMapByAll(data, m_SecondLayerIndex, m_FirstLayerIndex, img);
    }
    int w = img.width();
    m_etdrs = Thermodynamic::GetInstance()->calculateETDRS(data, 7000.0 / w, m_autoCalCenter);
    
    if (m_etMode) {        
        Thermodynamic::GetInstance()->drawETDRSOnQImage(img, 7000.0 / w, m_etdrs);
    }
    else if (m_gridMode) {
        Thermodynamic::GetInstance()->drawGridThicknessMap(img, 7, 7);
    }
    m_imgPath = m_Record.original_file_path + "/LayerSeg/layerThickness.png";
    QFile::remove(m_imgPath);
    bool ok = img.save(m_imgPath);

}

void ThicknessThermodynamic::slotPaintFirstLine(int index)
{
    m_FirstLayerIndex = index;

    LoadThickness();
    SetData(m_setData);
}

void ThicknessThermodynamic::slotPaintSecondLine(int index)
{
    m_SecondLayerIndex = index;

    LoadThickness();
    SetData(m_setData);
}

void ThicknessThermodynamic::SetThickMap(bool set)
{
    if (m_thickMap == set) {
        return;
    }
    m_thickMap = set;
    if (!set) {
        m_gridMode = false;
        m_etMode = false;
    }
    LoadThickness();
}

void ThicknessThermodynamic::SetEtdrs(bool set)
{
    if (m_etMode == set) {
        return;
    }
    m_etMode = set;
    if (set) {
        m_gridMode = false;
    }
    LoadThickness();
}

void ThicknessThermodynamic::SetGrid(bool set)
{
    if (m_gridMode == set) {
        return;
    }
    m_gridMode = set;
    if (set) {
        m_etMode = false;
    }
    LoadThickness();
}


void ThicknessThermodynamic::updateOCTAStyle(QLabel* lineEdit, QString& outText)
{
    lineEdit->setText(outText);
    //lineEdit->setStyleSheet(R"(
    //        QLineEdit {
    //            background-color: #00E359; 
    //            color: white;            
    //            font-size: 14px;           
    //            padding: 6px;              
    //            border-radius: 4px;        
    //            border: 1px solid #1E7880; 
    //        }
    //        QLineEdit:focus {
    //            border: 1px solid #4FC3D4; 
    //            outline: none;             
    //        }
    //    )");
}

void ThicknessThermodynamic::recoverOCTAStyle(QLabel* lineEdit, QString& outText)
{
    lineEdit->setText(outText);
    //lineEdit->setStyleSheet("");
}


void ThicknessThermodynamic::SetData(bool set)
{
    QString outText;
    m_setData = set;

    if (set) {
        outText = QString::number(m_etdrs.center, 'f', 2) + QStringLiteral("um");
        updateOCTAStyle(ui.label_centerThick, outText);
        outText = QString::number(m_etdrs.all_aver, 'f', 2) + QStringLiteral("um");
        updateOCTAStyle(ui.label_allThick, outText);
    }
    else {
        outText = "";
        recoverOCTAStyle(ui.label_centerThick, outText);
        recoverOCTAStyle(ui.label_allThick, outText);
    }
}

void ThicknessThermodynamic::SetAutoCalCenter(bool set)
{
    if (m_autoCalCenter == set) {
        return;
    }
    m_autoCalCenter = set;
    LoadThickness();
    SetData(m_setData);
}