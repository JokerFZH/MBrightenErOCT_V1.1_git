#pragma once
#include "Controller.h"
#include <thread>
#include <atomic>
#include <functional>
#include "../Common/Pubh/CfgPara.h"
#include "opencv.hpp"
#include "../ImageProcess/RealTimeDenoised.h"
#include "../ImageProcess/AutoFocusProcess.h"
#include "../ImageProcess/Registrator.h"
#include "lensCtrl.h"
#include "qdatetime.h"
#include <QCoreApplication>
#include <QThreadPool>
#include "MotorCtrl.h"
#include <QObject> 


class ImageQuality;
class RobotWidgets;
class OCTSystemCtrl : public QObject
{
    Q_OBJECT
public:
    OCTSystemCtrl();
    ~OCTSystemCtrl();
    void StartAcquire(char *para=NULL);
    void StartPreview();
    void StopPreview();
    bool SaveMatAsPng(const cv::Mat& srcImage, const std::string& outputPath, int compressionLevel=3);
    bool CopyAndSaveAsPng(const std::string& inputPath, const std::string& outputPath, int compressionLevel=3);
    void ChangeCfg(int Flag);
    //处理返回的图片
    void ProcessPicture(void* pData, int iLen, int iWidth, int iHeigh);
    //处理返回的原始数据
    void ProcessRAWData(void* pData, int iLen, int iWidth, int iHeigh);
    bool readNumFromFile(std::string filename, int& num);
    void MergeFilesSync();
    void DispersionFunc();
    bool getBackground();
    void RefreshBcgrBtnFunc();
    bool DoFollowAdjust();
    void SetArmCtrl(MotorCtrl* ref, MotorCtrl* sampA, MotorCtrl* sampB);
    void SetRobotWidgets(RobotWidgets* robotWidgets);  // 设置RobotWidgets指针
	bool readAvgPicNum(std::string filename, int& picNum);
    cv::Mat PreviewPicAvgProcess(std::deque<cv::Mat>& pic_buffer, cv::Mat& currentSum, const cv::Mat& pic);
    cv::Mat PreviewPicAvgProcessv1(std::deque<cv::Mat>& pic_buffer, cv::Mat& currentSum, const cv::Mat& pic);
    cv::Mat fuseImagesPhaseAlignedv1(const std::deque<cv::Mat>& images,int dirx=1);
    cv::Mat fuseImagesPhaseAligned(const std::deque<cv::Mat>& images);
    void previewXAvgImgsTask();
    void previewYAvgImgsTask();
    bool cacheXImgs(cv::Mat& mat,bool isready);
    bool cacheYImgs(cv::Mat& mat, bool isready);
    Controller* m_Controller;
    int m_asysSendDACDataState = 0;
    CfgPara   *m_octSettinfo;
    RobotWidgets* m_robotWidgets;  // 用于获取眼别信息

    std::thread* m_threadPrivew;
    std::thread * m_threadPrivewXAvg;
    std::thread* m_threadPrivewYAvg;
    std::thread* m_threadAcq;
    bool m_StartPreview = true;
    bool m_StopPreview = true;

    bool m_resetGray = true;
    bool m_acqPreIsDone = false;//是否完成acq的准备功能（acq 分两部进行）
    cv::Mat  m_imageXZ_preview;
    cv::Mat  m_imageXZ;
    cv::Mat  m_imageXZ_Dialog;
    cv::Mat  m_imageYZ_preview;
    cv::Mat  m_imageYZ;
    cv::Mat  m_imageYZ_Dialog;
    cv::Mat  m_imageXZClone;
    cv::Mat  m_imageYZClone;
    std::deque<cv::Mat> m_imageXZDeque;
    std::deque<cv::Mat> m_imageYZDeque;
    cv::Mat m_imageXZCurrentSum;
    cv::Mat m_imageYZCurrentSum;

    int m_previewAVGNum=0;
    void* m_semImageXZ;
    void* m_semImageYZ;
    std::mutex m_cap_x_image_buffer_mutex;
    deque<cv::Mat> m_cap_x_image_buffer;
	std::mutex m_cap_y_image_buffer_mutex;
	deque<cv::Mat> m_cap_y_image_buffer;
    int m_cap_lens[3]={-15,-11,-5};
    int m_lens_auto_adj_switch = 0;

    std::chrono::microseconds m_cap_current_ms_time ;

    vector<short> m_SpectrumViewData;
    void* m_semSpectrumViewData;

    int m_PreviewImageState = 0;
    unsigned long long   m_iViewDataFrameCnt;

    std::string m_current_acquired_img_path;
    std::string m_current_acquired_img_file;
    bool m_3DRegistrator = false;
    int  mode_id;      // 检测模式
    bool IsLefeEyeCheck;
    bool is_fixed;

    // OCT 采集状态位定义
    static constexpr unsigned int ACQ_STATE_MOTION_DONE      = (1 << 0);  // BIT0: 物理运动完成
    static constexpr unsigned int ACQ_STATE_STEP_DATA_DONE   = (1 << 1);  // BIT1: 单步数据处理完成
    static constexpr unsigned int ACQ_STATE_RESERVED_2       = (1 << 2);  // BIT2: 预留
    static constexpr unsigned int ACQ_STATE_RESERVED_3       = (1 << 3);  // BIT3: 预留
    static constexpr unsigned int ACQ_STATE_RESERVED_4       = (1 << 4);  // BIT4: 预留
    static constexpr unsigned int ACQ_STATE_ALL_STEPS_DONE   = (1 << 5);  // BIT5: 所有步骤完成
    
    // 组合状态标志
    static constexpr unsigned int ACQ_STATE_PROCESS_ALL_FINISH = 0x1F;    // BIT0-BIT4: 单次处理完成
    static constexpr unsigned int ACQ_STATE_DATA_FINISH        = 0x03;    // BIT0-BIT1: 数据处理完成，可再次扫描（OCTA需多次扫描）
    
    // 系统状态
    static constexpr unsigned int ACQ_STATE_IDLE               = 0x3F;    // 空闲状态（初始/完成后，可开始采集）
    static constexpr unsigned int ACQ_STATE_CALC = 0x2F;
    static constexpr unsigned int ACQ_STATE_RUNNING            = 0x00;    // 采集运行中（所有位清零）
    static constexpr int ACQ_STATE_ERROR                       = -1;      // 错误状态
    
    std::atomic<unsigned int> m_acqState = ACQ_STATE_IDLE;
    
    bool do_eye_blink_check_switch = true;
    int  m_OneAcqTotalStep = 1;//总步数
    int  m_OneAcqIndex = 1;//当前步数
    int m_enfaceAcqStatus = 2;

    std::string m_strMsgInfo;
    std::thread* m_threadAdjust;
    std::thread* m_threadEnfaceAcq = 0;;

    MotorCtrl* m_comRefArm;//参考臂
    MotorCtrl* m_comPolarizerA;//偏振片A
    MotorCtrl* m_comPolarizerB;//偏振片B
    lensCtrl* m_lensCtrl;
    int            m_octRetinalStart = 0;//0 初始态； 1 开始态；2 结束态  ;其他 失败
    std::atomic<bool> m_shouldStopFocus{false};  // 对焦中断标志
    std::mutex m_focusThreadMutex;               // 对焦线程互斥锁
    int            m_focusRefBeginPos = 112600; //对焦 参考臂起始位置
    int            m_focusRefEndPos = 220000; //对焦 参考臂结束位置
    int			   m_focusPolarizerABeginPos = 65000; //对焦 样本臂开始位置
    int			   m_focusSampEndPos = 109000; //对焦 样本臂结束位置(非0位置)
    int			   m_focusRefDistance = 20000; //眼轴长 参考臂走一遍的距离
    bool		   m_needRefFind = false;	//度数未知，需要自动眼轴匹配
    std::vector < long long>  m_lstPos;

    unsigned int m_SaveFlowPictureTime = 0;
    unsigned int m_SaveFlowPictureCnt = 0;
    long long    m_productVer;
    //flag: 0 ：先调用一下（进行初始配置），后面连续为1
    cv::Mat GetPic(int flag, bool& res);
    bool SetLensValue(float value);
    
    // 获取当前预览状态
    bool IsPreviewRunning() const;

private:
  //  ImageQuality* m_imageProcess;

    Denoised* p_RealTimeDenoised; 
    AutoFocusProcess* m_focusPro;
    Registrator* m_3DReg;
    bool dispModeGS = false; // not used as switch any more since hard coded in Contoller::resetDispersionParams, but should be kept to init GPU code

    bool m_bProcessAcquireFrameDataRes;
    QThreadPool pool;
    int dispFrame = 1;
    int dispTests = 200;

    // 对焦恢复用
    unsigned int m_backupNumAscan = 400;
    float m_backupXRangeV = 5.0f;
    unsigned int m_backupBscanRepeat = 1;
	// 拍摄完成后计算时是否需要对齐处理
	bool m_isAlign = true;

private:
    void OCTPreview();
    void AcquireProcess();
    void AcquireProcessV2();
    void AcquireEnfaceOCTProcess(EnfaceAcqParams enfaceAcqParas);
    void AcquireEnfaceSMOCTProcess(EnfaceAcqParams enfaceAcqParas);
    bool SetEnfaceAcqParemeter(int mode=0);
    int GetBigEnfacePicStatus();
    int GetEnfaceOCTAcquireStatus(int* para);
    int PreAcquireProcess(int* para);
    int PreAcquireEnfaceProcess(int* para);
    //采集数据主要3个流程：1：准备采集；2：采集数据；3：处理采集到的数据
    //1:PreAcquireProcess  
    //2: m_Controller->getAcquireDataSetStart  
    //3:m_Controller->processAcquireFrameData
    void AcquireProcessStepByStep(int* para);
    void AcquireProcessMultScan(int* para);
    //仅处理数据文件
    void AcquireProcessDataFile();

    void AcquireTrjIsDone();

    void showMsgInfo(std::string msg);
	

    void asysSendDACData();
    void eye_blink_task_handler();
public:
	void DiopterSet(int flag);  // 1：远视， 2：近视， 3：高度近视， 4：婴儿， 5：未知
	bool DoMotorAdjust();
	bool DoAutoFocusAdjust();
	bool DoRefArmFind();
	bool DoRefArmAdjust();
	bool DoAutoRefArmAdjust();
	bool DoDualArmlAdjust(int ref, int samp);
	int RobotProcess(int index, void* para);
	float getContrastOnLensValue(float elec_value);
	void StopFocusProcess();  // 停止对焦操作
	void ChangeAlignState(bool checked);
    void setEyeBlinkCheckSwitch(bool checked);
    void StartEnfaceOCTAcquire(EnfaceAcqParams* para);
public slots:
    void onGrayValueChanged(int grayValue);
    void onAcquireComplete();
signals:
    void updateAcqState(QString data);
	void acquireFinished(std::string);
    void acquireRetested(std::string currentPath);  // 重测信号
    void snapCaptured(std::string currentPath); // 仅抓拍
    void stopPreview();

    void Blockstatus(bool status,int currentBlock);//发送参数更新当前块状态  true为1表示失败  false为0 标识成功
    void ProcessDatastatus(bool status,int currentBlock);//获取当前快数据处理状态
    void NotDrag();//不可拖动
	void CanDrag();//可以拖动
    void cropSignal(); // 裁剪
    void EnfaceAcqDone(cv::Mat p);
    void AcqProgressNoticeSignal(unsigned int eye_blink_times,clock_t gap_time,bool clear);
    void enableBtAllArmStatusSig(bool enable);
    void updateCalcPic(int state);
    

};



class MergeFilesSyncTask : public QRunnable {
public:
    void run() override;

};