#pragma once

#include "robotcontrol_global.h"
#include <string>
#include <vector>
#include <cmath>
#include <numeric>

// 奇异点类型枚举
enum class SingularityType {
    NONE = 0,
    WRIST_SINGULARITY = 1,    // 腕关节奇异点
    SHOULDER_SINGULARITY = 2, // 肩关节奇异点  
    ELBOW_SINGULARITY = 3,    // 肘关节奇异点
    COLLISION_SINGULARITY = 4 // 碰撞点
};

// 奇异点检测结果结构
struct SingularityDetectionResult {
    SingularityType type;
    bool is_detected;
    double confidence;        // 检测置信度 0.0-1.0
    std::string description;  // 详细描述
    
    SingularityDetectionResult() 
        : type(SingularityType::NONE), is_detected(false), confidence(0.0), description("") {}
    
    SingularityDetectionResult(SingularityType t, bool detected, double conf, const std::string& desc)
        : type(t), is_detected(detected), confidence(conf), description(desc) {}
};

// 奇异点检测器类
class ROBOTCONTROL_EXPORT RobotSingularityDetector
{
public:
    // 奇异点检测阈值配置
    struct DetectionThresholds {
        // 腕关节奇异点阈值
        double wrist_j5_threshold = 5.0;        // J5关节角度阈值(度)，J5关节角度小于此值时触发
        
        // 肩关节奇异点阈值  
        double shoulder_sin_threshold = 0.1;    // |sin(θ3)|阈值，|sin(θ3)|小于此值时检测速度
        double shoulder_velocity_threshold = 10.0; // J1/J4异常速度阈值(度/秒)，J1或J4平均速度超过此值时触发
        
        // 肘关节奇异点阈值
        double elbow_j3_threshold = 10.0;        // J3关节角度阈值(度)，J3关节角度小于此值时触发
        
        // 碰撞点检测阈值
        double collision_j5_min = -130.0;       // J5关节角度下限(度)，小于此值时触发碰撞警告
        double collision_j5_max = 130.0;        // J5关节角度上限(度)，大于此值时触发碰撞警告
        
        // 通用配置
        int velocity_history_size = 5;          // 速度历史记录长度，用于计算平均速度
    };

public:
    RobotSingularityDetector();
    ~RobotSingularityDetector();
    
    // 核心检测函数
    SingularityDetectionResult detectSingularity(
        const double joint_angles[6], 
        const double joint_velocities[6]
    );
    
    // 配置管理
    void setThresholds(const DetectionThresholds& thresholds);
    DetectionThresholds getThresholds() const;
    
    // 重置历史数据
    void reset();

private:
    // 各奇异点具体检测方法
    SingularityDetectionResult detectWristSingularity(const double joint_angles[6]);
    SingularityDetectionResult detectShoulderSingularity(
        const double joint_angles[6], 
        const double joint_velocities[6]
    );
    SingularityDetectionResult detectElbowSingularity(const double joint_angles[6]);
    SingularityDetectionResult detectCollisionSingularity(const double joint_angles[6]); 
    
    // 辅助函数
    double calculateSinTheta3(double j2, double j3);
    void updateVelocityHistory(double j1_vel, double j4_vel);
    bool isVelocityAbnormal(const std::vector<double>& velocity_history, double threshold);

private:
    DetectionThresholds m_thresholds;
    std::vector<double> m_j1_velocity_history;
    std::vector<double> m_j4_velocity_history;
};

