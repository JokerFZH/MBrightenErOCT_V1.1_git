#ifndef THERMODYNAMIC_H
#define THERMODYNAMIC_H

#include <QColor>
#include <Vector>
#include <QImage>
#include "opencv2/opencv.hpp"

#ifdef _WINDLL
#define ThermodynamicDLL __declspec(dllexport) 
#else
#define ThermodynamicDLL __declspec(dllimport) 
#endif

struct ETDRSRegions {
    double all_aver;
    double center_x;
    double center_y;
    double center;
    double inner_superior;
    double inner_inferior;
    double inner_right;
    double inner_left;

    double outer_superior;
    double outer_inferior;
    double outer_right;
    double outer_left;
};

class ThermodynamicDLL Thermodynamic {
public:
    Thermodynamic();
    static Thermodynamic* GetInstance();
    void initJetColor(int minT = 0, int maxT = 800);
    void drawThicknessMapCustom(const cv::Mat& thicknessMap, QImage& img);
    bool drawThicknessMapByAll(std::vector<cv::Mat>& data, int layerBottom, int layerTop, QImage& img);
    bool setColorMap(std::vector<QColor>& colorM, std::vector<int>& positionM);
    void drawGridThicknessMap(QImage& img, int row, int col);
    double calculateAverageThickness(const cv::Mat& thicknessMat);
    ETDRSRegions calculateETDRS(std::vector<cv::Mat>& data, double um_per_pixel, bool autoCalCenter);
    void drawETDRSOnQImage(QImage& image, double um_per_pixel, const ETDRSRegions& etdrs);
    void createVerticalColorBar(const std::string& savePath = "vertical_colorbar.png", int barHeight = 800, int barWidth = 60, int textWidth = 160);
private:
    cv::Point2d findFoveaCenter(const cv::Mat& thicknessMat, int searchWindow = 60, int border = 80);
    cv::Mat m_resultMat;
    std::vector<QColor> colorVec;
    std::vector<int> positionSrcVec;
    std::vector<QColor> colorSrcVec;
    Thermodynamic(const Thermodynamic&) = delete;
    Thermodynamic& operator=(const Thermodynamic&) = delete;
};

#endif // THERMODYNAMIC_H