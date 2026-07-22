//#include "findEyeCenter.h"
#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>
#include "IAlgEyeDetect.h"
#include "opencv2/cudaobjdetect.hpp"

using namespace cv::cuda;

/*
bool IAlgEyeDetect::GetEyePrecise(AlgEyeDetect* alg, const cv::Mat& inputData, cv::Rect& face, std::vector<cv::Rect>& golabEyes, std::vector<cv::Point>& golabEyesCenter, bool isPrecise, int index, bool isGetLeftEye)
{

	cv::cuda::GpuMat  frame_gray_gpu;
	GpuMat frame_gpu;
	frame_gpu.upload(inputData);
	std::vector<cv::Rect> eyes;
	int cnt = 2;

	if (isPrecise)
	{
		face.y = 500;
		face.height = 300;
		//双眼
		if ((isGetLeftEye && index == 0) || (!isGetLeftEye && index == 1))
		{
			cnt = 2;
			face.width = 800;//600
			if (index == 0)
			{
				face.x = 1130;//1340
			}
			else
			{
				face.x = 60;
			}
		}
		else
		{
			cnt = 1;
			face.width = 480;//380
			if (index == 0)
			{
				face.x = 1460;//1550
			}
			else
			{
				face.x = 60;
			}
		}
	}
	

	alg->getEyes(frame_gpu(face), eyes, cnt);

	if (eyes.size() == 0)
	{
		return false;
	}
	int Max1Cnt = 0, Max1Index = 0;
	int Max2Cnt = 0, Max2Index = 0;
	int r;
	if (cnt == 1 && eyes.size() == 1)
	{
		r = 0;
	}
	else
	{
		int i;

		for (i = 0; i < eyes.size(); i++)
		{
			if (eyes[i].area() > Max1Cnt)
			{
				//当前与最大是 不重合区域
				if (eyes[i].x > (eyes[Max1Index].x + eyes[Max1Index].width) ||
					(eyes[i].x + eyes[i].width) < eyes[Max1Index].x)
				{
					Max2Cnt = Max1Cnt;
					Max2Index = Max1Index;
				}
				Max1Cnt = eyes[i].area();
				Max1Index = i;
			}
			else if (eyes[i].area() > Max2Cnt)
			{
				//当前与最大是 不重合区域
				if (eyes[i].x > (eyes[Max1Index].x + eyes[Max1Index].width) ||
					(eyes[i].x + eyes[i].width) < eyes[Max1Index].x)
				{
					Max2Cnt = eyes[i].area();
					Max2Index = i;
				}
			}
		}

		//判断取哪边眼睛
		if ((isGetLeftEye && eyes[Max1Index].x > eyes[Max2Index].x) || (!isGetLeftEye && eyes[Max1Index].x < eyes[Max2Index].x))
		{
			r = Max1Index;
		}
		else
		{
			r = Max2Index;
		}
	}
	if (eyes[r].area() < 8000)
	{
		return false;
	}

	//if (index == 0 && eyes.size() == 1)
	//{
	//	int ddd = 90;
	//}
	//if (index == 0 && eyes[r].x < 1635)
	//{
	//	int ddfsfsd = 90;
	//}

	//眼睛在原图的位置
	cv::Rect rect = eyes[r];
	rect.x += face.x;
	rect.y += face.y;
	golabEyes.push_back(rect);

	cv::Point pos = findEyeCenter(inputData(face), eyes[r], "eyeROI findEyeCenter" + index);
	pos.x += rect.x;
	pos.y += rect.y;
	golabEyesCenter.push_back(pos);

}
*/


