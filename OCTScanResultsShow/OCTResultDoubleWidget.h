#pragma once

#include <QWidget>
#include <QResizeEvent>
#include <vector>
#include "../DBControl/Common.h"

QT_BEGIN_NAMESPACE
namespace Ui { class OCTResultDoubleWidget; };
QT_END_NAMESPACE

class ScanStructWidget;

class OCTResultDoubleWidget : public QWidget
{
    Q_OBJECT

public:
    OCTResultDoubleWidget(QWidget* parent = nullptr);
    ~OCTResultDoubleWidget();

    void SetDoublePatientLeftInfo(ExamRecord record);
    void SetDoublePatientRightInfo(ExamRecord record);
    void SetDoubleScaleType(const int& type);

    std::vector<int> GetLeftCheckedIndexs();
    std::vector<int> GetRightCheckedIndexs();

    void SetDoubleLayerLineFlag(bool isShow);
    std::vector<ExamRecord> GetDoublePatientInfo();
    void ResetAllCheckBoxes();

    QString GetLeftTiffPath();
    QString GetRightTiffPath();

    void RefreshLayerLineDisplay();
    void usedClearLayerLine();

    void ShowLeftImageAt(int index);
    void ShowRightImageAt(int index);

    int GetLeftPicNumber() const;
    int GetRightPicNumber() const;

    void SetVerticalLineVisible(bool visible);

    void SetCrossDualAxisMode(bool isCross);
    void UpdateCrossDualAxisImages(int index);
    int GetCrossDualAxisImageCount() const;
    // 获取左右眼勾选文件数据
    QMap<int, QStringList> GetLeftCheckedFileDatas() const;
    QMap<int, QStringList> GetRightCheckedFileDatas() const;

    // 获取左右眼原始路径（用于保存 JSON 到对应目录）
    QString GetLeftOriginalPath() const;
    QString GetRightOriginalPath() const;
    QString GetLeftExamMode() const;
    QString GetRightExamMode() const;
    void ClearLeftDisplay();
    void ClearRightDisplay();
    void SyncOtherSideLayout(int activeSide, const QString& targetMode);
    void SaveCurrentIndexToIni();

signals:
    void singalDoublePicChange(int index);
    void singalActiveEyeChange(bool isLeftEye, int index);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void InitWidget();

    Ui::OCTResultDoubleWidget* ui;
    bool m_FlagDoubleLayerLine;

    ExamRecord m_LeftRecord;
    ExamRecord m_RightRecord;
    bool m_FlagRanDomLayerLine;
    bool m_verticalLineVisible = false;   //
};