#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <functional>
#include <mutex>
#include "tinyxml.h"
#define NOMINMAX
#include <windows.h>

class TiXmlDocument;

#ifndef __OCTProcessParams__
#define __OCTProcessParams__

#ifdef COMMON_EXPORTS
#define APIDLL __declspec(dllexport) 
#else
#define APIDLL __declspec(dllimport) 
#endif


class APIDLL OCTProcessParams
{
private:
    OCTProcessParams() {};
public:
    int NumEV = 2;
    bool do_img_reg = false;
    bool do_covariance_norm = true;
    float cov_norm_coef;
    float mask_threshold;

    bool oct_auto_range;
    int oct_clip_mode;
    double oct_clip_min_prctile;// 10.5f;
    double oct_clip_max_prctile;// 99.99f;
    double oct_clip_min_value[5]; //120.0f;
    double oct_clip_max_value[5];//190.0f;



    bool omag_oct_auto_range =true;
    bool omag_octa_auto_range = true;
    int omag_oct_clip_mode;
    int omag_octa_clip_mode;
    float omag_oct_clip_min_prctile;
    float omag_oct_clip_max_prctile;
    float omag_octa_clip_min_prctile;
    float omag_octa_clip_max_prctile;
    double omag_oct_clip_min_value[5];
    double omag_oct_clip_max_value[5];
    double omag_octa_clip_min_value[5];
    double omag_octa_clip_max_value[5];
    int use_mode_cfg[5];

//
    int curMode = 0;
    TiXmlDocument* doc = NULL;
public:
    void LoadDBInfo();
    void SaveConfigToFile(std::string path = "");
    void SetClipValue(int mode, double minValue, double maxValue, bool isOCTA = false);
	using DataChangedCallback = std::function<void()>;

	void SetDataChangedCallback(DataChangedCallback callback) {
		m_dataChangedCallback = callback;
	}

	void ClearDataChangedCallback() {
		m_dataChangedCallback = nullptr;
	}
    static OCTProcessParams* GetInstance()
    {
        static OCTProcessParams *g_instance=NULL;
        if (g_instance == NULL)
        {
            g_instance = new OCTProcessParams();
            g_instance->LoadDBInfo();
        }
        return g_instance;
    }
	void NotifyDataChanged() {
		if (m_dataChangedCallback) {
			m_dataChangedCallback();
		}
	}
private:
    DataChangedCallback m_dataChangedCallback = nullptr;
    std::mutex m_mutex;
};
#endif
