// 新增: FixationLampController.h
#pragma once

#include <QObject>

/*!
 * \brief FixationLampController 负责将引导固视点角度转换为硬件坐标并下发至 FixationTrackCtrl，同时同步 SettingInfo。
 *
 * 与 UI 解耦：FixationLampLabel 仅负责呈现与交互，本控制器专注业务逻辑及硬件控制。
 */
class FixationLampController : public QObject
{
    Q_OBJECT
public:
    explicit FixationLampController(QObject *parent = nullptr);

    // 静态转换方法，供其他模块使用
    static double angleToHardwareGazeX(double angleY);
    static double angleToHardwareGazeY(double angleX);

public slots:
    /*! 接收 FixationLampLabel 发出的引导角度变更信号，单位：度 */
    void onGuidePositionChanged(double guideAngleX, double guideAngleY);

private:
    void updateHardware(int gridX, int gridY);

    // 常量定义
    static constexpr int    kGridCenter        = 16;
    static constexpr double kDegreesPerGrid    = 1.75;
    static constexpr double kHardwareScale     = 14.546;   // 与硬件协议一致
    static constexpr int    kMinHardwarePos    = 36;
    static constexpr int    kMaxHardwarePos    = 444;
}; 