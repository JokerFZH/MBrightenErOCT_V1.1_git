//#include "ImageQuality.h"
#include "PicCommonUtil.h"

int main()
{
	cv::Mat image = cv::imread("J:\\医院拍图备份\\四川省医院\\PAT202512120001\\0009\\original\\0220.tiff", cv::IMREAD_GRAYSCALE);

    cv::Rect rt=  PicCommonUtil::getPicCriticalArea(image, 6);
	cv::imwrite("c://getPicCriticalArea.png", image(rt));
	//cv::imshow("ct", image(rt));
	// 
	// 
	
	//ImageQuality* imageQuality;
	//int count = 10;
	//try
	//{
	//	imageQuality = new ImageQuality();
	//	imageQuality->init();
	//	ImageQualityResult* IQres;
	//	while (count-- > 0)
	//	{
	//		//IQres = ImageQuality->image_quality("D:/TaoXu/SDOCT/SDOCT_Controller-ver-0.2.10/SDOCT_Controller/data/GPU_processed/previewxz/previewxz.tiff", 0);
	//		std::cout << IQres->img_result_flag << std::endl;
	//	}
	//	imageQuality->reset(0.1, 1, 20);
	//	count = 10;
	//	while (count-- > 0)
	//	{
	//		//IQres = ImageQuality->image_quality("D:/TaoXu/SDOCT/SDOCT_Controller-ver-0.2.10/SDOCT_Controller/data/GPU_processed/previewxz/previewxz.tiff", 0);
	//		std::cout << IQres->img_result_flag << std::endl;
	//	}

	//}
	//catch (const std::exception& e)
	//{
	//	std::cerr << e.what() << std::endl;
	//}

	return 1;
	
}