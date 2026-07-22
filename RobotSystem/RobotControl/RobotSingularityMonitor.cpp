#include "RobotSingularityMonitor.h"
#include <QString>
#include <QDebug>

RobotSingularityMonitor::RobotSingularityMonitor(QObject* parent)
    : QObject(parent)
    , m_is_monitoring(false)
{
    m_state.last_detection_time = std::chrono::steady_clock::now();
}

RobotSingularityMonitor::~RobotSingularityMonitor()
{
    stopMonitoring();
}

void RobotSingularityMonitor::startMonitoring()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_is_monitoring = true;
    m_state.current_singularity = SingularityType::NONE;
    m_state.detection_count = 0;
    m_state.emergency_stop_triggered = false;
    m_detector.reset();
}

void RobotSingularityMonitor::stopMonitoring()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_is_monitoring = false;
}

bool RobotSingularityMonitor::isMonitoring() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_is_monitoring;
}

void RobotSingularityMonitor::performDetection(
    const double joint_angles[6], 
    const double joint_velocities[6]
)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_is_monitoring) {
        return;
    }
    
    // 执行奇异点检测
    SingularityDetectionResult result = m_detector.detectSingularity(joint_angles, joint_velocities);
    
    //// 调试日志：输出检测结果和关节角度
    //qDebug() << "Singularity Detection: is_detected=" << result.is_detected 
    //         << ", type=" << (int)result.type
    //         << ", J5=" << joint_angles[4]
    //         << ", J3=" << joint_angles[2]
    //         << ", emergency_stop=" << m_state.emergency_stop_triggered
    //         << ", current_type=" << (int)m_state.current_singularity;
    
    if (result.is_detected) {
        // 更新状态
        m_state.current_singularity = result.type;
        m_state.last_detection_time = std::chrono::steady_clock::now();
        m_state.detection_count++;
        
        // 转换为QString
        QString message = QString::fromStdString(result.description);
        
        qDebug() << "奇异点检测到：" << message;
        
        // 发送检测信号
        emit singularityDetected(result.type, message, result.confidence);
        
        // 触发紧急停止（只触发一次）
        if (!m_state.emergency_stop_triggered) {
            m_state.emergency_stop_triggered = true;
            qDebug() << "触发紧急停止信号";
            emit emergencyStopTriggered(result.type, message);
        }
    } else {
        // 如果没有检测到奇异点，重置状态
        if (m_state.current_singularity != SingularityType::NONE) {
            qDebug() << "重置 current_singularity from" << (int)m_state.current_singularity << "to NONE";
            m_state.current_singularity = SingularityType::NONE;
        }
        
        // 关键修复：当机器人脱离奇异点时，自动重置紧急停止标志
        // 这样 isEmergencyStopActive() 才会返回 false，对话框才能自动关闭
        if (m_state.emergency_stop_triggered) {
            qDebug() << "重置 emergency_stop_triggered = false，机器人已脱离奇异点";
            m_state.emergency_stop_triggered = false;
        }
    }
}

void RobotSingularityMonitor::setThresholds(const RobotSingularityDetector::DetectionThresholds& thresholds)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_detector.setThresholds(thresholds);
}

RobotSingularityDetector::DetectionThresholds RobotSingularityMonitor::getThresholds() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_detector.getThresholds();
}

SingularityType RobotSingularityMonitor::getCurrentSingularity() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_state.current_singularity;
}

bool RobotSingularityMonitor::isEmergencyStopTriggered() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_state.emergency_stop_triggered;
}

void RobotSingularityMonitor::resetEmergencyStop()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_state.emergency_stop_triggered = false;
    m_state.current_singularity = SingularityType::NONE;
    m_state.detection_count = 0;
}

void RobotSingularityMonitor::reset()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_state.current_singularity = SingularityType::NONE;
    m_state.detection_count = 0;
    m_state.emergency_stop_triggered = false;
    m_detector.reset();
}

