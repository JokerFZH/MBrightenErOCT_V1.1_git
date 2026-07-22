#include "FixationLampController.h"

#include "../RobotSystem/CppControl/FixationTrackCtrl.h"
#include "../Pubh/SettingInfo.h"

#include <QDebug>
#include <QtGlobal>
#include <QtMath>

FixationLampController::FixationLampController(QObject *parent)
    : QObject(parent)
{
}

void FixationLampController::onGuidePositionChanged(double guideAngleX, double guideAngleY)
{
    // 将角度转换为网格坐标（FixationLampLabel 的转换逻辑反向推导）
    const int gridX = static_cast<int>(guideAngleX / kDegreesPerGrid + kGridCenter);
    const int gridY = static_cast<int>(-guideAngleY / kDegreesPerGrid + kGridCenter); // Y 轴方向需要取反

    updateHardware(gridX, gridY);
}

void FixationLampController::updateHardware(int gridX, int gridY)
{
    FixationTrackCtrl *lightCtrl = FixationTrackCtrl::GetInstance();
    lightCtrl->m_LightY = static_cast<int>(gridX * kHardwareScale);
    lightCtrl->m_LightX = static_cast<int>(gridY * kHardwareScale);

    // 越界检查
    bool outOfRange = false;
    if (lightCtrl->m_LightX < kMinHardwarePos || lightCtrl->m_LightX > kMaxHardwarePos ||
        lightCtrl->m_LightY < kMinHardwarePos || lightCtrl->m_LightY > kMaxHardwarePos) {
        outOfRange = true;
        lightCtrl->m_LightX = qBound(kMinHardwarePos, lightCtrl->m_LightX, kMaxHardwarePos);
        lightCtrl->m_LightY = qBound(kMinHardwarePos, lightCtrl->m_LightY, kMaxHardwarePos);
    }

    if (outOfRange) {
        qWarning() << "Guide fixation lamp position out of range, clamped to valid range";
    }
	lightCtrl->lightCtrl();
}

double FixationLampController::angleToHardwareGazeX(double angleY)
{
    return (angleY / kDegreesPerGrid + kGridCenter) * kHardwareScale;
}

double FixationLampController::angleToHardwareGazeY(double angleX)
{
    return (angleX / kDegreesPerGrid + kGridCenter) * kHardwareScale;
} 