#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include "tinyxml.h"
#define NOMINMAX
#include <windows.h>

class TiXmlDocument;

#ifndef __CfgPara__
#define __CfgPara__

#ifdef COMMON_EXPORTS
#define APIDLL __declspec(dllexport) 
#else
#define APIDLL __declspec(dllimport) 
#endif

struct SelfMem {
    uint32_t NumPixel;
    uint32_t Ascan;
    uint32_t Bscan;
    uint32_t repeat;
    uint32_t imageW;
    uint32_t imageH;
    char     filePath[1024];

    char* rawAddr;       // 指向原始数据区域（最大100GB）
    char* imageAddr;     // 指向图像数据区域
};

struct EnfaceAcqParams {
    std::string scanmode;
    uint32_t index;
};

enum AiModeType {
    AIMODE_2D = 1,
    AIMODE_3D = 2,  
    AIMODE_MAX = 3
};

struct AiModeItem {
    int id;
    AiModeType ai_mode_type;
    std::string name;
    std::wstring modelPath;
    std::string inputNodeNames;
    std::string onputNodeNames;
    AiModeItem() :
        id(-1),
        name("2D1"),
        ai_mode_type(AIMODE_2D),
        modelPath(L"../conf/DL_model/RealTimeDenoised_EfficientNet.onnx"),
        inputNodeNames({ "input_3" }),
        onputNodeNames({ "conv2d_45" })
    {}
};


//OCT 模块提供的外部回调功能
typedef int (*OCTFunc)(int*, int);
#define MAX_CFG_MODE 5
class APIDLL  CfgPara
{
public:
    static CfgPara* GetInstance() {
        static CfgPara g_instance;
        return &g_instance;
    }

    struct DBConfig {
        std::string host;
        int port;
        std::string dbName;
        std::string user;
        std::string password;
    };
    DBConfig dbConfig;
    void SaveOCTConfigToFile(std::string path = "");
    void SaveSystemConfigToFile(std::string path);
    void SetDocItemData(std::string name, std::string value);

    void LoadDBInfo(std::string path = "");
    void setFollow(bool isFollow) {
        m_isFollow = isFollow;
    }

    bool isFollow() const {
        return m_isFollow;
    }

    void loadScanDepthConfig(const std::string& configKey, int& cameraEndPixel, int& endPixel);

    // 更新上次迁移时间为当前时间
    void updateLastMigrationTime();

    // 检查是否需要定期迁移
    bool needScheduledMigration() const;
    //加载扫描不同深度模式配置
    //0:3cm  1 6cm  2:12cm
    void LoadModoeCfg(int index);
    // 设置有效像素起止
    void setStartEndPixels(double start, double end);
    // 应用三角裁剪到3mm模式：同时更新数组与当前模式的生效值
    void apply3mmCrop(double start, double end);
    bool snapShotOctSetting();
    bool recoverOctSettingWithSnapshot();
public:
    std::atomic<bool> m_app_exit = false;
    // Login
    std::string m_lastUserName;
    std::string m_RobotIP;
    // 参考臂 偏振片
    double m_refScrewPitch;      // 参考螺距
    double m_polarizerAScrewPitch;   // 偏振片螺距  
    int m_refStepSize;           // 参考步长
    int m_eye_blink_check = 1;
    // follow
    bool m_isFollow;
    std::string m_curPatientName;

    std::string lastMigrationTime;  // 上次迁移时间，格式：yyyy-MM-dd hh:mm:ss  
    // 加载分层模型
    int pythonModelType; // 0: 默认, 1: 黄斑, 2: 视盘
    // scan pattern params: 8
    float m_angle=0;
    double fXRangeV;
    double smEnface_fXRangeV;
    double snapshot_fXRangeV;
    double fYRangeV;
    double fXRangeV_CFG_BG_ENFACE;
    double fYRangeV_CFG_BG_ENFACE;

    double snapshot_fYRangeV;
    double smEnface_fYRangeV;
    double fYRangeVCfg; //配置
    double fXRangeVCfg; //配置
    double fXOffsetV;
    double smEnface_fXOffsetV;
    double snapshot_fXOffsetV;
    //20250529 cslong 一次配置多次扫描完成
    double fYOffsetV;//实际
    double smEnface_fYOffsetV;
    double snapshot_fYOffsetV;
    double fYOffsetVCfg;//配置
    double fXOffsetVCfg; //配置
    long long uiNumAscan;
    long long smEnface_uiNumAscan;
    long long snapshot_uiNumAscan;
    int iPreviewAScan;
    int iXDirCfg = -1; //配置
    int iYDirCfg = 1; //配置
    int iXDir = -1; //实际
    int iYDir = 1; //实际
    //20250529 cslong 一次配置多次扫描完成
    int uiNumBscan;//实际一次扫描的数量
    int snapshot_uiNumBscan;
    int smEnface_uiNumBscan;
    int uiNumBscanCfg;//配置的扫描数量
    //动态调整的x、y 偏移电压
    float fYOffsetVDynamic = 0;
    float fXOffsetVDynamic = 0;
    int uiNumBcgrFrame;
    int uiNumPixel;
    std::string fnamePhase;

    int uiNumBscanRepeat;
    int smEnface_uiNumBscanRepeat;
    int snapshot_uiNumBscanRepeat;
    int uiNumBscanAvg;

    // galvo and camera setting: 9
    double fXMaxV;
    double fYMaxV;
    double fXScaleVM;
    double fYScaleVM;

    unsigned int uiUpdateRate;
    double fWaveEffi;
    std::string sPhyChannel;
    double fExposureTime;
    int grabertb;
    int DACLogFlag;
    int DACAcc;
    int DACNegetiveV;

    int aiGrayLevel[MAX_CFG_MODE];
    int aiContrastA[MAX_CFG_MODE];
    int aiContrastB[MAX_CFG_MODE];
    int aiStartPixel[MAX_CFG_MODE];
    int aiEndPixel[MAX_CFG_MODE];
    int aiCameraStartPixel[MAX_CFG_MODE];
    int aiCameraEndPixel[MAX_CFG_MODE];

    int grayLevel;
    int contrastA;
    int contrastB;
    int batchAscans;  //没有算法变量
    int iPreviewAScanBatch;
    int batchFrames;
    int startPixel;
    int endPixel;
    std::string sysForderFolder;//系统更目录（配置文件保存）
    //检测根更目录 ：系统更目录//年月（sysForderFolder+"\\"+202505）
    std::string forderFolder;
    // dispersion a2, a3
    double dispA2;
    double dispA3;

    double adDispA2[MAX_CFG_MODE];
    double adDispA3[MAX_CFG_MODE];

    // read start pixel and end pixel from file, infer used pixel
    int cameraStartPixel;
    int cameraEndPixel;
    double crop_percent;
    int median_filter_size;

    //image quality standard
    double stdIntensity;
    double stdSampleRate;
    double stdSharpness;
    double picOutWidth;

    int uiAc;
    int uiBc;
    double fRi;
    double fRo;
    double fXc;
    double fYc;

    double fPc;
    int uiNs;
    double fRScatter;

    int uiPolarInnerNum;
    int uiPolarOuterNum;
    int uiPolarDir;
    int uiPolarScaling;

    int h_cutting_num;
    int t_cutting_num;
    bool is_compression = true;

    double bg_noise;
    double bg_mask_correct;

    //wwl
    int qlabel_Length;
    int qlabel_Width;
    int basemap_Lenth;
    int basemap_Width;

    //回车电压步长  快速返回
    double fBackFlyStep;

    bool interpLinear;

    bool flat;
    int PackageSize;
    int cap_imgs_avg_num=3;

    //oct 对OCT图片进行校正
    bool IsOCTImgCorrection;
    double OCTImgCorrectionPara[4];
    //DDDD 增加配置文件
    //样本名称及其编号
    std::string SampleName = "dsdsafsd";
    int  SampleIndex = 0;
    unsigned long s_acqCaptureIndex;
    int enfaceIndex=0;
    int enfaceTimes= 0;
    int enface_double_click_event=0;
    int eyeFlag=1;//1 left 2 right 3 both
    //动态修改，不需要保存
    std::string scan_mode = "3D";//软件驱动控制逻辑使用，对内表现
    std::string snapshot_scan_mode = "3D";
    std::string scan_name = "OCTA";//检测项目，对外表现
    int    bscan_step = 1; //Y轴分几次完成扫描  //OCT扫描分几步完成
    //OCT 对焦状态
    int    m_octRetinalStart = 0;//0 初始态； 1 开始态；2 结束态  ;其他 失败
    int m_cfgIsChange = 1;    //配置是否更改
    //mapFlag.insert(std::pair<int, QString>(1, "only acq raw data"));
    //mapFlag.insert(std::pair<int, QString>(2, "use raw data file"));
    //mapFlag.insert(std::pair<int, QString>(3, "using background"));
    //mapFlag.insert(std::pair<int, QString>(4, "save dac data"));
    //mapFlag.insert(std::pair<int, QString>(5, "move cross preview path"));
    //mapFlag.insert(std::pair<int, QString>(6, "exchange X-Y path"));
    //mapFlag.insert(std::pair<int, QString>(7, "save preview images"));
    //mapFlag.insert(std::pair<int, QString>(8, "save raw data"));
    //mapFlag.insert(std::pair<int, QString>(9, "Continue Preview"));
    //mapFlag.insert(std::pair<int, QString>(10, "Real Time Denoised"));
    //mapFlag.insert(std::pair<int, QString>(11, "save checked images"));
    long long m_log = 0;

    //多次采集间的重复电压
    float stepAcqOverLen = 0.2;
    bool* isSleepOCTAcq;

    //默认配置
    //int batchFrames = 1;					// batch frames. Lowers preview frequency. Lower numbers are fine ~2.
    //int batchAscans = 20;					// batch A-scans to increase occupancy on GPU. 10 or 20 gets decent results.
    int prevFreq = 1;						// 1 means show every frame, 2 means show every other frame, 4 means show 1 in 4 frames, etc. Higher is better, has an decent impact on speed.
    bool reslice = false;					// reslice into enface view		
    int  dispTests = 400;  //色散测试次数
    std::string  fbackground = "../data/background";
    std::string  fpreviewxz = "../data/previewxz";
    std::string  fpreviewyz = "../data/previewyz";

    int iBackgroundAScan = 3000;//
    int iFundusViewAScan = 200;

    bool isStartCapture = false;//是否开始抓图（保留浏览过程中满足要求的图片）
    //dac calinration
    std::string sXChanName;
    std::string sYChanName;
    std::string sSwitchChanName;
    bool bExterClked;
    std::string sExterClkChanName;
    unsigned long ulTrajGenRate;

    //暂时保留
    int fFundusXOffsetV = 4;
    int fFundusYOffsetV = 4;
    std::string fFundusDataSet = "../data/fundusview";

    bool m_isResetDAQBoard = false;
    std::atomic<bool> m_isCollectCancel = false;

    std::string backupPath;               // 备份路径
    int maxPrimaryCapacityGB;             // 主路径最大容量(GB)
    int autoMigrationDays;             // 自动迁移天数
    bool enableAutoMigration;            // 启用自动迁移
    bool enableCapacityMigration;        // 启用容量迁移
    unsigned long m_acqStartTime = 0;
    std::vector< unsigned long > m_triggerIndex;

    int robotStateRead;  // 机器人状态读取开关，0-不开启，1-开启
    int enfaceAcqSwith=0;//<0 disable

    static const int ENFACE_BIG = 1 << 0;  // 0b0001 = 1
    static const int ENFACE_SM = 1 << 1;  // 0b0010 = 2
    static const int ENFACE_SM_MATCH_ADJ = 1 << 2;
    std::vector<int> m_SweepBScanInfo;//[0]  正确扫描的Y轴扫描编号（1开始）；[1……num] 扫描的Y轴扫描编号序列

    //-1 停止；0 正对位；1 眨眼/眼动；2 机器人跟踪
    int *m_sysRobotState; //机器人状态
    
    std::vector<double> m_scanPicOffsetInfo{0,0,0};

    int getSysRobotState() {
   
        //return *m_sysRobotState;
        return 0;
    }

    int  m_StartTracking;

    std::vector<AiModeItem> m_aimode_items;
    AiModeItem m_current_denosise_conf;
    bool isEnfaceBigEnabled() {
        if (enface_double_click_event == 1) {
            return true;
        }
        return (enfaceAcqSwith & ENFACE_BIG) != 0;
    }

    bool isEnfaceSMEnabled() {
        return (enfaceAcqSwith & ENFACE_SM) != 0;
    }

    bool isEnfaceMatchResultVerify() {
        return (enfaceAcqSwith & ENFACE_SM_MATCH_ADJ) != 0;
    }

    bool getIsSleepOCTAcq() {
        return *isSleepOCTAcq;
    };
    bool IsOCTA() {
        if (scan_mode == "3D" && uiNumBscanRepeat == 3) {return  true;}
        return false;
    };

    void setSelfMemNumPixel(int num) {
        if (m_pSelfMem != NULL)    {m_pSelfMem->NumPixel = num;}
    }
    void setSelfMemAScan(int num) {
        if (m_pSelfMem != NULL)    {m_pSelfMem->Ascan = num;}
    }
    void setSelfMemBscan(int num) {
        if (m_pSelfMem != NULL)    {m_pSelfMem->Bscan = num;}
    }
    void setSelfMemRepeat(int num) {
        if (m_pSelfMem != NULL)    {m_pSelfMem->repeat = num;}
    }
    void setSelfMemImageW(int num) {
        if (m_pSelfMem != NULL)    {m_pSelfMem->imageW = num;}
    }
    void setSelfMemImageH(int num) {
        if (m_pSelfMem != NULL)    {m_pSelfMem->imageH = num;}
    }

    std::wstring utf8_to_wstring(const char* utf8_str) {
        if (!utf8_str) return L"";
        
        int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8_str, -1, nullptr, 0);
        if (wlen <= 1) return L""; 
        std::wstring wstr(wlen - 1, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8_str, -1, &wstr[0], wlen);

        return wstr;
    }

    char* getMemRawAddr() {
        if (m_pSelfMem != NULL) {
            return m_pSelfMem->rawAddr;
        }
        else {
            return NULL;
        }
    }
    char* getMemImageAddr() {
        if (m_pSelfMem != NULL) {
            return m_pSelfMem->imageAddr;
        }
        else {
            return NULL;
        }
    }
    std::vector<AiModeItem> getNodesInfoFromXml(const std::string& xmlFilePath, const std::string& groupName) {
        std::vector<AiModeItem> result;

        TiXmlDocument doc;
        if (!doc.LoadFile(xmlFilePath.c_str())) {
            std::cerr << "Failed to load XML file: " << xmlFilePath << std::endl;
            return result;
        }

        // 获取根元素 <ai_mode>
        TiXmlElement* root = doc.FirstChildElement("ai_mode");
        if (!root) {
            std::cerr << "Invalid root element <ai_mode>" << std::endl;
            return result;
        }

        // 查找目标分组节点，如 <denoise>
        TiXmlElement* groupNode = root->FirstChildElement(groupName.c_str());
        if (!groupNode) {
            std::cerr << "Group not found: " << groupName << std::endl;
            return result;
        }

        // 遍历所有 <mode> 子节点
        for (TiXmlElement* modeElem = groupNode->FirstChildElement("mode");
            modeElem != nullptr;
            modeElem = modeElem->NextSiblingElement("mode")) {

            AiModeItem item;

            // 读取属性
            const char* idStr = modeElem->Attribute("id");
            item.id = idStr ? atoi(idStr) : 0;

            const char* nameStr = modeElem->Attribute("name");
            if (nameStr) item.name = nameStr;

            const char* ai_mode_type = modeElem->Attribute("mode_type");
            if (ai_mode_type) item.ai_mode_type = static_cast<AiModeType>(atoi(ai_mode_type));

            // 读取子元素文本
            TiXmlElement* pathElem = modeElem->FirstChildElement("modelPath");
            if (pathElem && pathElem->GetText()) {
                item.modelPath = utf8_to_wstring(pathElem->GetText());
            }

            TiXmlElement* paramA = modeElem->FirstChildElement("inputNodeNames");
            if (paramA && paramA->GetText()) {
                item.inputNodeNames = paramA->GetText();
            }

            TiXmlElement* paramB = modeElem->FirstChildElement("onputNodeNames");
            if (paramB && paramB->GetText()) {
                item.onputNodeNames = paramB->GetText();
            }

            result.push_back(item);
        }

        return result;
    }

private:
    CfgPara() {
        // 初始化配置项
		backupPath = "";
		maxPrimaryCapacityGB = 600; // 默认600G
		autoMigrationDays = 178; // 默认半年
		enableAutoMigration = false;
		enableCapacityMigration = false;
        lastMigrationTime = "";  // 初始化上次迁移时间为空
        LoadData();
        LoadDBInfo();
        //mangSelfMem();
        m_aimode_items=getNodesInfoFromXml("../conf/ai_model_config.xml","denoise");
    }
    void mangSelfMem();
    void LoadData(std::string path = "");
    CfgPara(const CfgPara&) = delete;
    void saveModeCfg();
    CfgPara& operator=(const CfgPara&) = delete;
    TiXmlDocument* doc = NULL;
    struct SelfMem* m_pSelfMem;
    bool isConnectStepAcq = false;//是否连续不间隔采集（不等待）
    int ModeIndex = 0;   //增加多个配置模式; 3cm 6mm 12mm

    void GetDoubleArray(double arr[], std::string str) {

        std::string docStr = doc->GetNodeChildValue(str.c_str());
        std::stringstream ss(docStr);
        std::string token;
        int i = 0;
        while (std::getline(ss, token, ',')) {
            arr[i] = std::stod(token);
            i++;
        }
    }
};
#endif