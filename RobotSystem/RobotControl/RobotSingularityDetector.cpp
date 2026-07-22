#include "RobotSingularityDetector.h"
#include <sstream>
#include <iomanip>

#ifndef M_PI
#define M_PI 3.14159265358979353846
#endif

RobotSingularityDetector::RobotSingularityDetector()
{
    m_j1_velocity_history.reserve(m_thresholds.velocity_history_size);
    m_j4_velocity_history.reserve(m_thresholds.velocity_history_size);
}

RobotSingularityDetector::~RobotSingularityDetector()
{
}

void RobotSingularityDetector::reset()
{
    m_j1_velocity_history.clear();
    m_j4_velocity_history.clear();
}

void RobotSingularityDetector::setThresholds(const DetectionThresholds& thresholds)
{
    m_thresholds = thresholds;
    // 如果历史记录大小改变，需要调整容器大小
    if (m_j1_velocity_history.capacity() != m_thresholds.velocity_history_size) {
        m_j1_velocity_history.reserve(m_thresholds.velocity_history_size);
        m_j4_velocity_history.reserve(m_thresholds.velocity_history_size);
    }
}

RobotSingularityDetector::DetectionThresholds RobotSingularityDetector::getThresholds() const
{
    return m_thresholds;
}

SingularityDetectionResult RobotSingularityDetector::detectSingularity(
    const double joint_angles[6], 
    const double joint_velocities[6]
)
{
    // 更新速度历史记录
    updateVelocityHistory(joint_velocities[0], joint_velocities[3]);
    
    // 1. 检测腕关节奇异点 (优先级最高，最常见)
    auto wrist_result = detectWristSingularity(joint_angles);
    if (wrist_result.is_detected) {
        return wrist_result;
    }
    
    // 2. 检测肩关节奇异点 (需要结合速度信息)
    auto shoulder_result = detectShoulderSingularity(joint_angles, joint_velocities);
    if (shoulder_result.is_detected) {
        return shoulder_result;
    }
    
    // 3. 检测肘关节奇异点
    auto elbow_result = detectElbowSingularity(joint_angles);
    if (elbow_result.is_detected) {
        return elbow_result;
    }
    // 4. 检测碰撞点
    auto collision_result = detectCollisionSingularity(joint_angles);
    if (collision_result.is_detected) {
        return collision_result;
    }
    
    return SingularityDetectionResult(SingularityType::NONE, false, 0.0, "正常");
}

SingularityDetectionResult RobotSingularityDetector::detectWristSingularity(
    const double joint_angles[6]
)
{
    double j5_angle = std::abs(joint_angles[4]); // J5关节角度(索引4)
    
    if (j5_angle < m_thresholds.wrist_j5_threshold) {
        double confidence = 1.0 - (j5_angle / m_thresholds.wrist_j5_threshold);
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "腕关节奇异点：J5=" << joint_angles[4] << "° (阈值:" 
            << m_thresholds.wrist_j5_threshold << "°)";
        
        return SingularityDetectionResult(
            SingularityType::WRIST_SINGULARITY,
            true,
            confidence,
            oss.str()
        );
    }
    
    return SingularityDetectionResult();
}

SingularityDetectionResult RobotSingularityDetector::detectShoulderSingularity(
    const double joint_angles[6], 
    const double joint_velocities[6]
)
{
    // 计算 |sin(θ3)| 值
    double sin_theta3 = std::abs(calculateSinTheta3(joint_angles[1], joint_angles[2]));
    
    if (sin_theta3 < m_thresholds.shoulder_sin_threshold) {
        // 检查J1和J4是否有异常速度
        bool j1_abnormal = isVelocityAbnormal(m_j1_velocity_history, m_thresholds.shoulder_velocity_threshold);
        bool j4_abnormal = isVelocityAbnormal(m_j4_velocity_history, m_thresholds.shoulder_velocity_threshold);
        
        if (j1_abnormal || j4_abnormal) {
            double confidence = 1.0 - (sin_theta3 / m_thresholds.shoulder_sin_threshold);
            
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(3);
            oss << "肩关节奇异点：|sin(θ3)|=" << sin_theta3 
                << " (阈值:" << m_thresholds.shoulder_sin_threshold << "), "
                << "J1异常:" << (j1_abnormal ? "是" : "否") << ", "
                << "J4异常:" << (j4_abnormal ? "是" : "否");
            
            return SingularityDetectionResult(
                SingularityType::SHOULDER_SINGULARITY,
                true,
                confidence,
                oss.str()
            );
        }
    }
    
    return SingularityDetectionResult();
}

SingularityDetectionResult RobotSingularityDetector::detectElbowSingularity(
    const double joint_angles[6]
)
{
    double j3_angle = std::abs(joint_angles[2]); // J3关节角度(索引2)
    
    if (j3_angle < m_thresholds.elbow_j3_threshold) {
        double confidence = 1.0 - (j3_angle / m_thresholds.elbow_j3_threshold);
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "肘关节奇异点：J3=" << joint_angles[2] << "° (阈值:" 
            << m_thresholds.elbow_j3_threshold << "°)";
        
        return SingularityDetectionResult(
            SingularityType::ELBOW_SINGULARITY,
            true,
            confidence,
            oss.str()
        );
    }
    
    return SingularityDetectionResult();
}

SingularityDetectionResult RobotSingularityDetector::detectCollisionSingularity(const double joint_angles[6])
{
    // 检测J5关节是否超出安全范围
    double j5_angle = joint_angles[4]; // J5关节
    if (j5_angle < m_thresholds.collision_j5_min || j5_angle > m_thresholds.collision_j5_max) {
        double confidence = 0.9; // 碰撞通常视为高风险
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "碰撞点检测：J5=" << j5_angle << "°，J5轴应该保持在" 
            << m_thresholds.collision_j5_min << "°到" << m_thresholds.collision_j5_max << "°安全范围内";
        return SingularityDetectionResult(
            SingularityType::COLLISION_SINGULARITY,
            true,
            confidence,
            oss.str()
        );
    }
    return SingularityDetectionResult();
}

double RobotSingularityDetector::calculateSinTheta3(double j2, double j3)
{
    // 根据机器人运动学模型计算 sin(θ3)
    // 对于典型的6轴机器人，当J2-J3-J4共线垂直于基座时，sin(J2+J3)≈0
    // 这里使用简化的计算方法，实际可能需要根据具体的DH参数调整
    double theta3 = j2 + j3; // 组合角度
    return std::sin(theta3 * M_PI / 180.0);
}

void RobotSingularityDetector::updateVelocityHistory(double j1_vel, double j4_vel)
{
    // 新的速度值（取绝对值）
    m_j1_velocity_history.push_back(std::abs(j1_vel));
    m_j4_velocity_history.push_back(std::abs(j4_vel));
    
    // 保持历史记录长度
    if (m_j1_velocity_history.size() > static_cast<size_t>(m_thresholds.velocity_history_size)) {
        m_j1_velocity_history.erase(m_j1_velocity_history.begin());
    }
    
    if (m_j4_velocity_history.size() > static_cast<size_t>(m_thresholds.velocity_history_size)) {
        m_j4_velocity_history.erase(m_j4_velocity_history.begin());
    }
}

bool RobotSingularityDetector::isVelocityAbnormal(
    const std::vector<double>& velocity_history, 
    double threshold
)
{
    if (velocity_history.empty()) {
        return false;
    }
    
    // 计算平均速度
    double sum = std::accumulate(velocity_history.begin(), velocity_history.end(), 0.0);
    double avg_velocity = sum / velocity_history.size();
    
    return avg_velocity > threshold;
}

