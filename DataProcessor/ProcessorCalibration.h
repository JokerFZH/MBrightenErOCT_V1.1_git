#pragma once
#include <string>
//#include <stdint.h>
class ProcessorCalibration1
{

public:
	int m_batchFrames;					// batch frames. Lowers preview frequency. Lower numbers are fine ~2.
	int m_batchAscans;					// batch A-scans to increase occupancy on GPU. 10 or 20 gets decent results.
	int m_prevFreq;						// 1 means show every frame, 2 means show every other frame, 4 means show 1 in 4 frames, etc. Higher is better, has an decent impact on speed.
	bool m_reslice;						// reslice into enface view								
	// Image settings. Same as MATLAB.

	int m_numAscansPerBscan;
	int m_numBScans;//总计的Bscan 数量
	int m_NumBscanRepeat;//一个Bscan扫描的次数
	int m_avgBscan;
	int m_numCameraPixels;
	int m_numBgFrame;

	int m_startPixel;
	int m_endPixel;

	//revised by Tao remove the alpha, add contrastA and contrastB used for adjusting the contrast
	int m_contrastA, m_contrastB;
	float m_alpha;

	// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
	int m_cameraStartPixel;
	int m_cameraEndPixel;
	int m_numUsedPixels;

	int m_grayLevel;
	bool m_interpLinear;

	bool m_dispModeGS;
	int m_dispFrame;
	int m_dispTests;
	float m_dispA2;
	float m_dispA3;

	float m_crop_percent;
	int m_median_filter_size;
	float m_bg_noise, m_bg_mask_correct;

	std::string m_fnamePhase;
	std::string m_fnameBg;
	std::string m_fnameData;

	int m_h_cutting_num; 
	int m_t_cutting_num;

public:
	ProcessorCalibration1(void) {};
	~ProcessorCalibration1(void) {};

	// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
	void setProcessorCalibration(int batchFrames, int batchAscans, int prevFreq, bool reslice,
		int numAscansPerBscan, int numBScans, int avgBscan, int numCameraPixels, int numBgFrame,
		int cameraStartPixel, int cameraEndPixel, int numUsedPixels,
		int startPixel, int endPixel, int grayLevel, bool interpLinear,
		bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3,
		std::string fnamePhase, std::string fnameData,
		int contrastA, int contrastB, float crop_percent, int median_filter_size, 
		float bg_noise, float bg_mask_correct, int h_cutting_num, int t_cutting_num,
		int NumBscanRepeat)
	{
		// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
		m_cameraStartPixel = cameraStartPixel;
		m_cameraEndPixel = cameraEndPixel;
		m_numUsedPixels = numUsedPixels;

		m_batchFrames = batchFrames;					// batch frames. Lowers preview frequency. Lower numbers are fine ~2.
		m_batchAscans = batchAscans;					// batch A-scans to increase occupancy on GPU. 10 or 20 gets decent results.
		m_prevFreq = prevFreq;						// 1 means show every frame, 2 means show every other frame, 4 means show 1 in 4 frames, etc. Higher is better, has an decent impact on speed.
		m_reslice = reslice;						// reslice into en-face view								
													// Image settings. Same as MATLAB.

		m_numAscansPerBscan = numAscansPerBscan;
		m_numBScans = numBScans;
		m_avgBscan = avgBscan;
		m_numCameraPixels = numCameraPixels;
		m_numBgFrame = numBgFrame;

		m_startPixel = startPixel;
		m_endPixel = endPixel;
		//revised by Tao use fixed alpha:0.5
		m_alpha = 0.5;
		m_contrastA = contrastA;
		m_contrastB = contrastB;

		m_grayLevel = grayLevel;
		m_interpLinear = interpLinear;

		m_dispModeGS = dispModeGS;
		m_dispFrame = dispFrame;
		m_dispTests = dispTests;
		m_dispA2 = dispA2;
		m_dispA3 = dispA3;

		m_fnamePhase = fnamePhase;
		this->m_fnameData = fnameData;

		m_crop_percent = crop_percent;
		m_median_filter_size = median_filter_size;
		this->m_bg_noise = bg_noise;
		this->m_bg_mask_correct = bg_mask_correct;
		m_h_cutting_num = h_cutting_num;
		m_t_cutting_num = t_cutting_num;

		m_NumBscanRepeat = NumBscanRepeat;
	}

	void resetDispersion(bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3)
	{
		m_dispModeGS = dispModeGS;
		m_dispFrame = dispFrame;
		m_dispTests = dispTests;
		m_dispA2 = dispA2;
		m_dispA3 = dispA3;
	}

	void setProcessorCalibration1(const ProcessorCalibration1* obj)
	{
		m_batchFrames = obj->m_batchFrames;					// batch frames. Lowers preview frequency. Lower numbers are fine ~2.
		m_batchAscans = obj->m_batchAscans;					// batch A-scans to increase occupancy on GPU. 10 or 20 gets decent results.
		m_prevFreq = obj->m_prevFreq;						// 1 means show every frame, 2 means show every other frame, 4 means show 1 in 4 frames, etc. Higher is better, has an decent impact on speed.
		m_reslice = obj->m_reslice;						// reslice into enface view								
		// Image settings. Same as MATLAB.

		m_numAscansPerBscan = obj->m_numAscansPerBscan;
		m_numBScans = obj->m_numBScans;
		m_NumBscanRepeat = obj->m_NumBscanRepeat;
		m_avgBscan = obj->m_avgBscan;
		m_numCameraPixels = obj->m_numCameraPixels;
		m_numBgFrame = obj->m_numBgFrame;

		m_startPixel = obj->m_startPixel;
		m_endPixel = obj->m_endPixel;

		//revised by Tao remove the alpha, add contrastA and contrastB used for adjusting the contrast
		m_contrastA = obj->m_contrastA;
		m_contrastB = obj->m_contrastB;
		m_alpha = obj->m_alpha;

		// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
		m_cameraStartPixel = obj->m_cameraStartPixel;
		m_cameraEndPixel = obj->m_cameraEndPixel;
		m_numUsedPixels = obj->m_numUsedPixels;

		m_grayLevel = obj->m_grayLevel;
		m_interpLinear = obj->m_interpLinear;

		m_dispModeGS = obj->m_dispModeGS;
		m_dispFrame = obj->m_dispFrame;
		m_dispTests = obj->m_dispTests;
		m_dispA2 = obj->m_dispA2;
		m_dispA3 = obj->m_dispA3;

		m_crop_percent = obj->m_crop_percent;
		m_median_filter_size = obj->m_median_filter_size;
		m_bg_noise= obj->m_bg_noise;
		m_bg_mask_correct = obj->m_bg_mask_correct;

		m_fnamePhase = obj->m_fnamePhase;
		m_fnameBg = obj->m_fnameBg;
		m_fnameData = obj->m_fnameData;

		m_h_cutting_num = obj->m_h_cutting_num;
		m_t_cutting_num = obj->m_t_cutting_num;
	}

};

