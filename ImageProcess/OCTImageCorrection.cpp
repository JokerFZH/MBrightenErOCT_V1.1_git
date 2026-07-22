#include "OCTImageCorrection.h"

double g_a = 0.010741;
double g_b = -2.882255;
double g_c = -0.296605;
double g_d = -2.450726;

double  getYOffsetPixel(double x)
{
    return abs(g_a * x * x * x + g_b * x * x + g_c * x + g_d);
}

void  OCTImageCorrection::ImageCorrection(cv::Mat img, float rangV)
{
    double setp = rangV / (img.cols - 1);
    double interV = rangV / 2;

// OpenMP≤¢––º∆À„

    for (int y = 0; y < img.rows; y++)
    {
#pragma omp parallel  for schedule(static)
        for (int x = 0; x < img.cols; x++)
        {
            int offsetPixel = getYOffsetPixel(setp * x - interV) ;

            if (y + offsetPixel < img.rows)
            {
                img.at<uchar>(y, x) = img.at<uchar>(y + offsetPixel, x);
            }
            else
            {
                //img.at<uchar>(y, x) = img.at<uchar>(y, x);
            }
            
        }
    }
}
void OCTImageCorrection::ImageCorrection(unsigned char* data, int width, int height, int picCnt, float rangV)
{
    for (int i = 0; i < picCnt; ++i)
    {
        cv::Mat mat(height, width, CV_8UC1, data +  i * width * height);
        ImageCorrection(mat, rangV);
    }
}
void OCTImageCorrection::SetCorrectionPara(double para[])
{
    g_a = para[0];
    g_b = para[1];
    g_c = para[2];
    g_d = para[3];
}