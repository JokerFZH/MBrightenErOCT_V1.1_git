
#include <QImage>
#include <QFile>
#include "Thermodynamic.h"
#include <fstream>
#include <iostream>
#include <vector>
#include <numeric>
#include <QPainter>
#include <QFont>
//#include <opencv2/opencv.hpp>
#include <cmath>
Thermodynamic::Thermodynamic()
{
    //initJetColor();
}

Thermodynamic* Thermodynamic::GetInstance()
{
    static Thermodynamic instance;
    return &instance;
}

void Thermodynamic::initJetColor(int minT, int maxT)
{
    std::vector<QColor> colorSrcVecTmp = {
        QColor(0,   0, 255),
        QColor(0, 255, 255),
        QColor(0, 255,   0),
        QColor(255,255,   0),
        QColor(255,128,   0),
        QColor(255,  0,   0)
    };
    int len = maxT - minT;
    std::vector<int> positionSrcVecTmp = { minT, (int)(minT + len * 0.125), (int)(minT + len * 0.375), (int)(minT + len * 0.625), (int)(minT + len * 0.875), maxT};
    setColorMap(colorSrcVecTmp, positionSrcVecTmp);
}

void Thermodynamic::createVerticalColorBar(const std::string& savePath, int barHeight, int barWidth, int textWidth)
{
    if (colorVec.empty())
        return;
    int heightW = 8;
    int totalWidth = barWidth + textWidth;

    cv::Mat colorBar(barHeight, totalWidth, CV_8UC3, cv::Scalar(0, 0, 0));

    int maxVal = (int)colorVec.size() - 1;

    for (int val = 0; val <= maxVal; ++val)
    {
        double yRatio = 1.0 - (double)val / maxVal;
        int y = cvRound(yRatio * (barHeight - heightW * 2) + heightW);
        int nextY = cvRound((1.0 - (double)(val + 1) / maxVal) * (barHeight - heightW * 2) + heightW);

        QColor qc = colorVec[val];
        cv::Scalar bgr(qc.blue(), qc.green(), qc.red());

        cv::rectangle(colorBar,
            cv::Point(0, nextY),
            cv::Point(barWidth, y),
            bgr, -1);
    }

    for (int val : positionSrcVec)
    {
        if (val < 0 || val > maxVal)
            continue;

        double yRatio = 1.0 - (double)val / maxVal;
        int y = cvRound(yRatio * (barHeight - heightW * 2) + heightW);

        cv::line(colorBar,
            cv::Point(barWidth - 9, y),
            cv::Point(barWidth + 8, y),
            cv::Scalar(255, 255, 255), 2);
        std::string str = std::to_string(val) + "um"; 
        cv::putText(colorBar,str,
            cv::Point(barWidth + 15, y + 5),
            cv::FONT_HERSHEY_SIMPLEX, 0.5,
            cv::Scalar(255, 255, 255), 1);
    }
    QFile::remove(QString::fromStdString(savePath));
    cv::imwrite(savePath, colorBar);
}

bool Thermodynamic::setColorMap(std::vector<QColor>& colorM, std::vector<int>& positionM)
{    
    colorSrcVec = colorM;
    positionSrcVec = positionM;

    if (colorM.empty() || positionM.empty() || colorM.size() != positionM.size())
        return false;

    std::vector<std::pair<int, QColor>> points;

    for (int i = 0; i < colorM.size(); ++i) {
        points.emplace_back(positionM[i], colorM[i]);
    }

    std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
        });

    int minPos = points.front().first;
    int maxPos = points.back().first;
    colorVec.clear();
    colorVec.resize(maxPos + 1);

    QColor minColor = points.front().second;

    for (int i = 0; i < minPos; ++i) {
        colorVec[i] = minColor;
    }

    for (int val = minPos; val <= maxPos; ++val) {
        QColor c = minColor;

        for (int i = 0; i < (int)points.size() - 1; ++i) {
            int p0 = points[i].first;
            int p1 = points[i + 1].first;

            if (val >= p0 && val <= p1) {
                int len = p1 - p0; 

                if (len <= 0) {
                    c = points[i].second;
                    break;
                }

                double k = static_cast<double>(val - p0) / len;
                QColor c0 = points[i].second;
                QColor c1 = points[i + 1].second;

                int r = c0.red() + k * (c1.red() - c0.red());
                int g = c0.green() + k * (c1.green() - c0.green());
                int b = c0.blue() + k * (c1.blue() - c0.blue());

                r = std::clamp(r, 0, 255);
                g = std::clamp(g, 0, 255);
                b = std::clamp(b, 0, 255);

                c = QColor(r, g, b);
                break;
            }
        }

        colorVec[val] = c;
    }

    return true;
}



double average(const std::vector<int>& vec) {
    if (vec.empty()) {
        return 0.0;
    }

    double sum = (std::accumulate(vec.begin(), vec.end(), 0.0)) * 3.3;;
    return sum / vec.size();
}

cv::Point2d Thermodynamic::findFoveaCenter(const cv::Mat& thicknessMat, int searchWindow, int border)
{
    cv::Mat mat = thicknessMat.clone();

    for (int y = 0; y < mat.rows; y++) {
        for (int x = 0; x < mat.cols; x++) {
            if (x < border || x > mat.cols - border || y < border || y > mat.rows - border) {
                mat.at<int>(y, x) = 99999;
                continue;
            }
            int v = mat.at<int>(y, x);
            if (v <= 0)
                mat.at<int>(y, x) = 99999;
        }
    }

    cv::Mat blurred;
    cv::blur(mat, blurred, cv::Size(searchWindow, searchWindow));
    double minVal;
    cv::Point minLoc;
    cv::minMaxLoc(blurred, &minVal, nullptr, &minLoc, nullptr);

    return cv::Point2d(minLoc.x, minLoc.y);
}

double Thermodynamic::calculateAverageThickness(const cv::Mat& thicknessMat)
{
    if (thicknessMat.empty())
        return 0.0f;

    cv::Scalar meanVal = cv::mean(thicknessMat);
    double avgThickness = meanVal[0] * 3.3;
    return avgThickness;
}

ETDRSRegions Thermodynamic::calculateETDRS(std::vector<cv::Mat>& data, double um_per_pixel, bool autoCalCenter)
{
    ETDRSRegions etdrs;
    /*
    std::string filePath = "mat_region.txt";
    std::ofstream file(filePath);
    if (!file.is_open())
    {
        return etdrs;
    }*/


    if (data.empty())
        return etdrs;
    cv::Point2d fovea;
    if (autoCalCenter) {
        cv::Mat centerMat;
        for (auto it = data.begin(); it != data.end(); ++it)
        {
            const cv::Mat& mat = *it;

            if (mat.empty() || mat.rows <= 4)
                continue;

            cv::Mat rowTop = mat.row(4);
            cv::Mat rowBottom = mat.row(0);

            cv::Mat diffRow;
            cv::subtract(rowTop, rowBottom, diffRow);

            centerMat.push_back(diffRow);
        }
        
        fovea = findFoveaCenter(centerMat, 60, 200);
    }
    else {
        fovea.x = m_resultMat.cols / 2;
        fovea.y = m_resultMat.rows / 2;
    }


    etdrs.center_x = fovea.x;
    etdrs.center_y = fovea.y;

    etdrs.all_aver = calculateAverageThickness(m_resultMat);

    int rows = m_resultMat.rows;
    int cols = m_resultMat.cols;

    std::vector<std::vector<int>> regions(9);

    const double r_center = 500.0;
    const double r_inner = 1500.0;
    const double r_outer = 3000.0;

    double px_center = r_center / um_per_pixel;
    double px_inner = r_inner / um_per_pixel;
    double px_outer = r_outer / um_per_pixel;

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            int val = m_resultMat.at<int>(y, x);

            double dx = x - fovea.x;
            double dy = y - fovea.y;
            double dist = std::hypot(dx, dy);
            double angle = std::atan2(dy, dx) * 180.0 / CV_PI; 

            int quad = -1;
            if (angle >= 45 && angle < 135)      quad = 0; 
            else if (angle < -45 && angle >= -135) quad = 1;
            else if (angle >= -45 && angle < 45)  quad = 2; 
            else if (angle >= 135 || angle < -135) quad = 3;

            if (dist <= px_center) {
                //file << "0" << " ";
                regions[0].push_back(val); 
            }
            else if (dist <= px_inner && quad != -1) {
                //file << 1 + quad << " ";
                regions[1 + quad].push_back(val); 
            }
            else if (dist <= px_outer && quad != -1) {
                //file << 5 + quad << " ";
                regions[5 + quad].push_back(val);
            }
            else {
                //file << "a" << " ";
            }
        }
        //file << "\n";
    }
    //file.close();
    etdrs.center = average(regions[0]);
    etdrs.inner_superior = average(regions[2]);
    etdrs.inner_inferior = average(regions[1]);
    etdrs.inner_right = average(regions[3]);
    etdrs.inner_left = average(regions[4]);
    etdrs.outer_superior = average(regions[6]);
    etdrs.outer_inferior = average(regions[5]);
    etdrs.outer_right = average(regions[7]);
    etdrs.outer_left = average(regions[8]);

    return etdrs;
}

void Thermodynamic::drawETDRSOnQImage(QImage& image,double um_per_pixel, const ETDRSRegions& etdrs)
{
    if (image.isNull())
        return;
    double cx = etdrs.center_x;
    double cy = etdrs.center_y;
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true); 
    double r0 = 0.0;
    double r1 = 500.0 / um_per_pixel;  
    double r2 = 1500.0 / um_per_pixel; 
    double r3 = 3000.0 / um_per_pixel; 

    QPen penCircleGreen(QColor(0, 255, 0), 2);   
    QPen penCircleCyan(QColor(0, 255, 255), 2);  
    QPen penCirclePurple(QColor(255, 0, 255), 2);

    painter.setPen(penCircleGreen);
    painter.drawEllipse(QPointF(cx, cy), r1, r1);

    painter.setPen(penCircleCyan);
    painter.drawEllipse(QPointF(cx, cy), r2, r2);

    painter.setPen(penCirclePurple);
    painter.drawEllipse(QPointF(cx, cy), r3, r3);

    QPen penLine(QColor(255, 255, 255), 2);
    painter.setPen(QPen(QColor(255, 255, 255), 2));
    painter.drawLine(
        cx + r1 * cos(M_PI / 4), cy - r1 * sin(M_PI / 4),
        cx + r3 * cos(M_PI / 4), cy - r3 * sin(M_PI / 4)
    );
    // 135°
    painter.drawLine(
        cx - r1 * cos(M_PI / 4), cy - r1 * sin(M_PI / 4),
        cx - r3 * cos(M_PI / 4), cy - r3 * sin(M_PI / 4)
    );
    // 225°
    painter.drawLine(
        cx - r1 * cos(M_PI / 4), cy + r1 * sin(M_PI / 4),
        cx - r3 * cos(M_PI / 4), cy + r3 * sin(M_PI / 4)
    );
    // 315°
    painter.drawLine(
        cx + r1 * cos(M_PI / 4), cy + r1 * sin(M_PI / 4),
        cx + r3 * cos(M_PI / 4), cy + r3 * sin(M_PI / 4)
    );


    QFont font = painter.font();
    font.setPointSize(14);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(QColor(255, 255, 255)); 


    painter.drawText(QRectF(cx - 30, cy - 10, 60, 20),
        Qt::AlignCenter,
        QString::number(etdrs.center, 'f', 1));

    double innerMid = (r1 + r2) / 2;
    painter.drawText(QRectF(cx - 30, cy - innerMid - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.inner_superior, 'f', 1));
    painter.drawText(QRectF(cx - 30, cy + innerMid - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.inner_inferior, 'f', 1));
    painter.drawText(QRectF(cx + innerMid - 30, cy - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.inner_right, 'f', 1));
    painter.drawText(QRectF(cx - innerMid - 30, cy - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.inner_left, 'f', 1));

    double outerMid = (r2 + r3) / 2;
    painter.drawText(QRectF(cx - 30, cy - outerMid - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.outer_superior, 'f', 1));
    painter.drawText(QRectF(cx - 30, cy + outerMid - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.outer_inferior, 'f', 1));
    painter.drawText(QRectF(cx + outerMid - 30, cy - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.outer_right, 'f', 1));
    painter.drawText(QRectF(cx - outerMid - 30, cy - 10, 60, 20), Qt::AlignCenter,
        QString::number(etdrs.outer_left, 'f', 1));
}

void Thermodynamic::drawThicknessMapCustom(const cv::Mat& thicknessMap, QImage& img)
{
    if (thicknessMap.empty() || colorVec.empty())
        return;

    int h = thicknessMap.rows;
    int w = thicknessMap.cols;

    if (img.size() != QSize(w, h))
        img = QImage(w, h, QImage::Format_RGB888);

    int maxValue = colorVec.size() - 1;

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            int val = std::abs(thicknessMap.at<int>(y, x)) * 3.3;

            val = std::max(0, std::min(val, maxValue));

            QColor c = colorVec[val];

            img.setPixel(x, y, c.rgb());
        }
    }
}



void Thermodynamic::drawGridThicknessMap(QImage& img, int row, int col)
{
    if (m_resultMat.empty() || img.isNull() || row <= 0 || col <= 0) {
        return;
    }
    int imgW = img.width();
    int imgH = img.height();
    int mapW = m_resultMat.cols;
    int mapH = m_resultMat.rows;

    double cellW = static_cast<double>(imgW) / col;
    double cellH = static_cast<double>(imgH) / row;

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing, true);  

    painter.setPen(QPen(QColor(255, 255, 255), 1)); 

    for (int c = 1; c < col; ++c) {
        int x = qRound(c * cellW);
        painter.drawLine(x, 0, x, imgH);
    }
    for (int r = 1; r < row; ++r) {
        int y = qRound(r * cellH);
        painter.drawLine(0, y, imgW, y);
    }

    painter.setPen(QColor(255, 255, 255));
    QFont font = painter.font();
    font.setPointSize(14);
    font.setBold(true);
    painter.setFont(font);

    for (int r = 0; r < row; ++r) {
        for (int c = 0; c < col; ++c) {

            int xStart = qRound(c * cellW);
            int yStart = qRound(r * cellH);
            int xEnd = qRound((c + 1) * cellW);
            int yEnd = qRound((r + 1) * cellH);

            int mapX1 = static_cast<int>(xStart * mapW / imgW);
            int mapY1 = static_cast<int>(yStart * mapH / imgH);
            int mapX2 = static_cast<int>(xEnd * mapW / imgW);
            int mapY2 = static_cast<int>(yEnd * mapH / imgH);

            mapX1 = cv::max(0, mapX1);
            mapY1 = cv::max(0, mapY1);
            mapX2 = cv::min(mapW, mapX2);
            mapY2 = cv::min(mapH, mapY2);

            if (mapX1 >= mapX2 || mapY1 >= mapY2) {
                continue;
            }

            cv::Mat roi = m_resultMat(cv::Rect(mapX1, mapY1, mapX2 - mapX1, mapY2 - mapY1));

            cv::Scalar meanVal = cv::mean(roi);
            double avgThickness = meanVal[0] * 3.3; 

            int centerX = (xStart + xEnd) / 2;
            int centerY = (yStart + yEnd) / 2;

            QString text = QString::number(avgThickness, 'f', 2);
            painter.drawText(centerX - 15, centerY + 5, text);
        }
    }

    painter.end();
}

void saveMatToTextFile(const cv::Mat& thicknessMap, const std::string& filePath = "mat_values.txt")
{
    if (thicknessMap.empty())
    {
        return;
    }

    std::ofstream file(filePath);
    if (!file.is_open())
    {
        return;
    }

    for (int i = 0; i < thicknessMap.rows; ++i)
    {
        for (int j = 0; j < thicknessMap.cols; ++j)
        {
            int value = thicknessMap.at<int>(i, j) * 3.3;
            file << value << " "; 
        }
        file << "\n";
    }

    file.close();
}


bool Thermodynamic::drawThicknessMapByAll(std::vector<cv::Mat>& data, int layerBottom, int layerTop, QImage& img)
{
    m_resultMat = cv::Mat();

    if (data.empty())
        return false;

    int cols = data[0].cols;

    for (auto it = data.begin(); it != data.end(); ++it)
    {
        const cv::Mat& mat = *it;

        if (mat.empty() || mat.rows <= layerTop || mat.rows <= layerBottom)
            continue;

        cv::Mat rowTop = mat.row(layerTop);
        cv::Mat rowBottom = mat.row(layerBottom);

        cv::Mat diffRow;
        cv::subtract(rowTop, rowBottom, diffRow);

        m_resultMat.push_back(diffRow);
    }
    double minVal, maxVal;
    cv::Scalar mean, stddev;
    cv::meanStdDev(m_resultMat, mean, stddev);
    minVal = 3.3 * mean[0];
    maxVal = 3.3 * stddev[0];

    
    cv::minMaxLoc(m_resultMat, &minVal, &maxVal);
    minVal *= 3.3;
    maxVal *= 3.3;

    drawThicknessMapCustom(m_resultMat, img);
    //saveMatToTextFile(resultMat);
    //createVerticalColorBar();

    return true;
}

