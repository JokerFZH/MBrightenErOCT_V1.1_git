#pragma once
#pragma execution_character_set("utf-8")
#include <QtWidgets/QWidget>
#include <QComboBox>
#include <QLabel>
#include <QMovie>
#include <memory>
#include "octscanresultshow_global.h"
#include "../DBControl/Common.h"
#include "../3D-Viewer/GOYI_3DViewer.h"
#include "../ImageProcess/LayerHandle.h"

QT_BEGIN_NAMESPACE
namespace Ui { class OCTScanResultsShow; };
QT_END_NAMESPACE

class LayerSegInference;
class RealTimeDenoised;
class DenoLayerThread;
class ProcessingDialog;
class AlignmentThread; 
class OCTAPrintWidget;
class MeasureOperaDialog;
class GenerateEnfaceThread;
//class LayerHandle;

class OCTSCANRESULTSHOW_EXPORT OCTScanResultsShow : public QWidget
{
    Q_OBJECT

public:
    OCTScanResultsShow(QWidget *parent = nullptr);
    ~OCTScanResultsShow();

public:
    // 获取勾选的复选框索引值单眼
    std::vector<int> GetCheckBoxIndex();
    // 双眼左眼
    std::vector<int> GetLeftCheckBoxIndexs();
    // 双眼右眼
    std::vector<int> GetRightCheckBoxIndex();
    // 随访上次
    std::vector<int> GetLastCheckBoxIndexs();
    // 随访现在
    std::vector<int> GetNowCheckBoxIndex();
    // 获取下拉框的索引
    int GetComboxReportIndex();
    // 获取复选框的状态 分层
	Qt::CheckState GetCheckBoxAxesDelaminStatus();
	// 获取复选框的状态 分层
	Qt::CheckState GetCheckBoxLeadingLineStatus();
    // 获取按钮组的选中id
    int GetHeadBtnGroupCheckedId();

    void SetPatientInfo(const ExamRecord& rec);

    Qt::CheckState Get3DViewCheckedState();

    QWidget* GetViewVolume(); 

    // 检查并清理3D渲染模型内存
    void CheckAndClear3DModel();

    bool checkAndThreadStop();
    void initLoadingOverlay();

protected:
    void keyPressEvent(QKeyEvent* event);
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void InitWidget();

    // 播放控制相关
    void UpdateImageDisplayByIndex(int index);                                  // 根据索引更新图像显示
    void UpdatePlaybackControls();                                              // 更新播放控制按钮状态
    void UpdateLabelPage();                                                     // 更新label_page的显示
    int GetCurrentModeImageCount() const;                                       // 获取当前模式下的图像总数

    bool CompareString(const QString& s1, const QString& s2);

    void MkAllNeedDirAndFiles();

    void MkdirStruct(const QString& dir);

    int CurrentIsDenois(ExamRecord record);
    QString SelectImagePath(ExamRecord record);


    bool IsDenoiseComplete();
    bool IsLayerSegComplete();

    void cleanupAllThreads();
    // 检查是否需要跳过切换确认
    bool ShouldSkipSwitchConfirm() const;

    bool CheckAndConfirmSwitch();
    // 确保切换确认
    bool EnsureSwitchConfirmed(); 
    // 重置切换确认标志
    void ResetSwitchConfirmFlag();

    void CleanupScreenshotDirectory(const QString& recordPath);
    
    void ShowRightWidget(bool isShow);

    QComboBox* initLayerComboBox(QWidget* parent, const QStringList& items, int defaultIndex, const QString comboBoxStyle);

    void CleanupModeData(int mode);
    void CleanupCurrentRecordData();

    void PrepareStructViewShell();

    void backBtnStatus();
    void setGroupAnaQuaShow(int id);
    void setOCTAMode(int id);             //设置OCTA模式,提取公共代码
    void exitOCTAMode();            //退出OCTA模式,提取公共代码
    void LoadCrossDualAxisModeImages();
    void UpdateCrossDualAxisModeImages(int index);
    void SaveCheckedFileDatasToJson(const QMap<int, QStringList>& checkedFileDatas,const QString& originalPath);

public slots:
    // 外部获取病人信息
    void slotGetPatientInfo(const ExamRecord& rec);

    void slotGetRanDomPatientInfo(int recordIndex, const ExamRecord& record);

    void updateCalcPicUI(int state);

    void updateExamUI(int curExamId);

    void showLoadingOverlay();
    void hideLoadingOverlay();

private slots:
    void slotReportPreView();
    
    void slotBtnGroupToggled(int id,bool ischecked);

    void slotOCTInfoWidgetToggled(int id, bool isChecked, const QString& oripath);

    // 分层去噪按钮点击
    void slotBtnDelaminationClicked();
    void slotBtnDenoisingClicked();

    // 测量按钮点击
    void slotBtnTwoPointRangeClicked();

    //// 滑动条响应
    //void slotSliderTiffValueChanged(int value);

    //// 设置当前图片索引
    //void slotSetSliderTiff(const int& index);

    //// 更新HSliderTiff的槽函数
    //void slotUpdateHSliderFromOCTA(int index);

    //void slotUpdateSliderAndLabel(int maxValue, int curIndex);

    // 播放控制相关
    void slotBtnPreviousClicked();                                              // 点击上一张按钮
    void slotBtnNextClicked();                                                  // 点击下一张按钮
    void slotBtnPlayClicked();                                                  // 点击播放按钮
    void slotBtnPauseClicked();                                                 // 点击暂停按钮
    void slotPlaybackTimerTimeout();                                            // 播放定时器超时
    
    // 长按控制相关
    void slotPreviousButtonTimerTimeout();                                      // 上一张按钮长按定时器超时
    void slotNextButtonTimerTimeout();                                          // 下一张按钮长按定时器超时

    // 设置当前图片索引
    void slotSetSliderTiff(const int& index);
    // 更新滑块和标签
    void slotUpdateSliderAndLabel(int maxValue, int curIndex);

    // 缩放按钮槽函数
    void slotBtnProportScaleClicked();
    void slotBtnPhysicalScaleClicked();
    void slotBtnAdaptiveScaleClicked();

    // 重设信息
    void slotResetScanModelInfo(int exam_id, int record_id);

    // 双眼随访信息类点击
    void slotDoubleScanModelClicked(const QString& ScanMode, const QString& Date, const int& EyeInfo);

    // isAdmin = 0
    // 去噪界面更新的槽函数
    void slotDenoSliderMaxValue(int maxValue);
    void slotDenoSliderCurValue(int value);
    void slotDenoFinished();
    // 分层界面更新的槽函数
    void slotLayerSliderMaxValue(int maxValue);
    void slotLayerSliderCurValue(int value);
    void slotLayerFinish();

    // isAdmin = 1
    // 去噪
    void slotAdminDenoProgress(double progress);
    void slotAdminDenoProgressWithCount(int processedCount, int totalCount);
    void slotAdminDenoProgress2(double progress);
    void slotAdminDenoProgressWithCount2(int processedCount, int totalCount);
    void slotAdminDenoFinished();
    void slotAdminDenoFinished2();
    // 分层
    void slotAdminLayerProgress(double progress);
    void slotAdminLayerFinished(const std::vector<std::vector<std::vector<int>>>& layerData);
    // 管理员模式取消处理
    void slotCancelProcess();

    void slotPicChange(const int& index);
    void slotOCTAModeActivated();

    void slotProcessLog(const QString& log);
    void slotLayerThreadFinished();

    // 更新图像显示（根据去噪完成状态）
    void UpdateImageDisplay();
    // 所有处理完成的槽函数
    void OnAllProcessingFinished();

    void slotCheckThreadStatus();                                               // 检查线程状态的槽函数
    void slotUserCheckThreadStatus();                                           // 检查线程状态的槽函数

    void slotDoubleEyeActiveChange(bool isLeftEye, int index);
    void slotRandomEyeActiveChange(bool isLastEye, int index);

    void slotEnfaceGenerated(bool success, const QString& enfacePath);

    void slotHandleNoData();

    // 拖动enface图中的横线时如果在播放状态需停止播放
    void slotEnfacePausePlay();

    void slotTailorHandle(bool checked);
    void slotETDRSCheckBoxToggled(bool checked);
    void slotGridCheckBoxToggled(bool checked);
    void slotDataCheckBoxToggled(bool checked);
    void slotautoCalCenterToggled(bool checked);
    void slotThickMapCheckBoxToggled(bool checked);
    void slotLeadingLineCheckBoxToggled(bool checked);
    void slotAxesDelaminationToggled(bool checked);

    void slotFollowUpRecordSelected(bool isLastRecord, const ExamRecord& record);

private:
    Ui::OCTScanResultsShow *ui;

    std::unique_ptr<MeasureOperaDialog> m_measureDialog;

    ExamReport m_Report;

    ExamRecord m_Record;

    ExamItem m_ExamItem;

    int m_fileCount;

    bool m_FlagSame;

    ExamRecord m_RanDomRecord;

    // isAdmin = 0
    DenoLayerThread* p_DenoThread;                                              // 去噪线程
    DenoLayerThread* p_LayerThread;                                             // 分层线程
    AlignmentThread* p_AlignmentThread;                                         // 对齐线程

    // isAdmin = 1
    DenoLayerThread* p_AdminDenoThread;
    DenoLayerThread* p_AdminDenoThread2;
    DenoLayerThread* p_AdminLayerThread;

    GenerateEnfaceThread* p_GenerateEnfaceThread;                               // 生成enface线程

    // 提示弹窗
    ProcessingDialog* p_ProcessingDialog;
    // 双线程去噪相关
    int m_AdminDenoFinishedCount;                                               // 完成的线程数量（0-2）
    int m_AdminDenoProcessed1;                                                  // 线程1已处理的图像数量
    int m_AdminDenoProcessed2;                                                  // 线程2已处理的图像数量
    int m_AdminDenoTotalCount;                                                  // 总图像数量

    bool m_FlagLayerLine;

    std::vector<std::vector<std::vector<int>>> m_LayerLineData;
    bool m_IsProcessing;
    bool m_SuppressSwitchCheck;                                                 // 用于屏蔽切换检查
    int m_DenoFinishCount;
    int m_LayerFinishCount;
    int m_AlignmentFinishCount;                                                 //对齐完成的标志

    // -------------------暂时停止自动去噪和分层功能（删除即可）-------------------
    bool m_EnableStructDenoise;
    bool m_EnableStructLayer;
    // -------------------暂时停止自动去噪和分层功能（删除即可）-------------------

    int m_CurrentHeadBtnId;

    int m_isAdmin;
    
    bool m_IsSwitchingHeadBtn;                                                  // 标记是否正在切换头部按钮
    bool m_IsWaitingForThreadStop;                                              // 标记是否正在等待线程停止
    bool m_IsCleaningThread;                                                    // 标记是否正在清理线程
    QTimer* p_CheckThreadTimer;                                                 // 定时器，用于检查线程状态
    QTimer* p_UserCheckThreadTimer;                                             // 定时器，用于检查线程状态
    std::function<void()> m_PendingAction;                                      // 待执行的操作

    int m_infoButtonId = 0;

    QComboBox* p_FirstLayerComboBox1;
    QComboBox* p_SecondLayerComboBox2;
    QStringList m_ComboBoxTexts;

    bool m_isOkStatus = false;
    bool m_isRandomStatus = false;

    enum class DoubleSliderBinding { Left, Right};
    DoubleSliderBinding m_doubleSliderBinding = DoubleSliderBinding::Left;

    enum class RandomSliderBinding { Last, Now };
    RandomSliderBinding m_randomSliderBinding = RandomSliderBinding::Last;

    // 播放控制相关
    QTimer* m_playbackTimer;                                                    // 播放定时器（10ms间隔）
    int m_currentImageIndex;                                                    // 当前图像索引（从0开始）
    int m_totalImageCount;                                                      // 图像总数
    int m_isPlaying;                                                            // 是否正在播放

    // 长按方向键相关
    QTimer* m_previousButtonTimer;                                              // 上一张长按触发定时器
    QTimer* m_nextButtonTimer;                                                  // 下一张长按触发定时器

    // 随机眼和双眼模式的图片数量（用于播放控制）
    int m_randomLastPicCount;                                                   // 随机眼模式-上次图片数量
    int m_randomNowPicCount;                                                    // 随机眼模式-现在图片数量
    int m_doubleLeftPicCount;                                                   // 双眼模式-左眼图片数量
    int m_doubleRightPicCount;                                                  // 双眼模式-右眼图片数量
    bool m_isLeadingLineVisible;                                                // 竖线显示状态
    bool m_LeadingLine;                                                         // 竖线状态能否被改变

	QWidget* m_pLoadingOverlay = nullptr;
	QLabel* m_pLoadingGif = nullptr;
	QLabel* m_pLoadingText = nullptr;
	QMovie* m_pLoadingMovie = nullptr;

};
