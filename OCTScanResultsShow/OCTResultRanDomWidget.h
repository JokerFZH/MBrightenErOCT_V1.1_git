#pragma once

#include <QWidget>
#include <vector>
#include "../DBControl/Common.h"

QT_BEGIN_NAMESPACE
namespace Ui { class OCTResultRanDomWidget; };
QT_END_NAMESPACE

class OCTResultRanDomWidget : public QWidget
{
    Q_OBJECT

public:
    OCTResultRanDomWidget(QWidget* parent = nullptr);
    ~OCTResultRanDomWidget();

    // 设置病人信息（接口保持和原来完全一致）
    void SetRanDomPatientLastInfo(ExamRecord record);   // 上次眼
    bool SetRanDompatientNowInfo(ExamRecord record);    // 当前眼

    void SetRanDomScaleType(const int& type);

    std::vector<int> GetLastCheckedIndexs();
    std::vector<int> GetNowCheckedIndexs();

    void SetRanDomLayerLineFlag(bool isShow);
    std::vector<ExamRecord> GetRanDomPatientInfo();

    void ResetAllCheckBoxes();

    QString GetLastTiffPath();
    QString GetNowTiffPath();

    void RefreshLayerLineDisplay();
    void usedClearLayerLine();

    void ShowLastImageAt(int index);
    void ShowNowImageAt(int index);

    int GetLastPicNumber() const;
    int GetNowPicNumber() const;

    void SetVerticalLineVisible(bool visible);

    void SetCrossDualAxisMode(bool isCross);
    void UpdateCrossDualAxisImages(int index);
    int GetCrossDualAxisImageCount() const;
    // 获取以前/当前勾选文件数据
    QMap<int, QStringList> GetLastCheckedFileDatas() const;
    QMap<int, QStringList> GetNowCheckedFileDatas() const;

    // 获取以前/当前原始路径（用于保存 JSON 到对应目录）
    QString GetLastOriginalPath() const;
    QString GetNowOriginalPath() const;

	void ClearNowDisplay();
	void ClearLastDisplay();
    void ClearAllFollowUpData();   // 清空随访所有数据和界面
    void SaveCurrentIndexToIni();

signals:
    void signalRandomPicChange(int index);
    void singalActiveEyeChange(bool isLastEye, int index);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void InitWidget();

    Ui::OCTResultRanDomWidget* ui;

    ExamRecord m_LastRecord;
    ExamRecord m_NowRecord;
    bool m_FlagRanDomLayerLine;
    bool m_FlagDoubleLayerLine;
    bool m_verticalLineVisible = false;   // 保存导航线状态
};