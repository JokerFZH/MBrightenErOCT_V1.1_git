#pragma once

#include "robotcontrol_global.h"
#include "RobotSingularityDetector.h"
#include <QObject>
#include <mutex>
#include <chrono>

// 机器人奇异点监控器
class ROBOTCONTROL_EXPORT RobotSingularityMonitor : public QObject
{
    Q_OBJECT

public:
    explicit RobotSingularityMonitor(QObject* parent = nullptr);
    ~RobotSingularityMonitor();
    
    // 监控控制
    void startMonitoring();
    void stopMonitoring();
    bool isMonitoring() const;
    
    // 核心检测接口
    void performDetection(const double joint_angles[6], const double joint_velocities[6]);
    
    // 配置管理
    void setThresholds(const RobotSingularityDetector::DetectionThresholds& thresholds);
    RobotSingularityDetector::DetectionThresholds getThresholds() const;
    
    // 状态查询
    SingularityType getCurrentSingularity() const;
    bool isEmergencyStopTriggered() const;
    bool isEmergencyStopActive() const { return isEmergencyStopTriggered(); }  // 别名方法
    void resetEmergencyStop();
    
    // 重置监控器
    void reset();

signals:
    void singularityDetected(SingularityType type, const QString& message, double confidence);
    void emergencyStopTriggered(SingularityType type, const QString& message);

private:
    // 监控状态
    struct MonitorState {
        SingularityType current_singularity = SingularityType::NONE;
        std::chrono::steady_clock::time_point last_detection_time;
        int detection_count = 0;
        bool emergency_stop_triggered = false;
    };
    
    RobotSingularityDetector m_detector;
    MonitorState m_state;
    bool m_is_monitoring;
    mutable std::mutex m_mutex;
};

