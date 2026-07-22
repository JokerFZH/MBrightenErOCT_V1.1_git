#pragma once

#ifndef __stereoMatch_H
#define __stereoMatch_H


#include <opencv2/core/core.hpp>


#include <stdio.h>
#include <sstream>
#include <iostream>  
#include <omp.h>
#include <cmath>

#ifdef CPPCONTROL_EXPORTS
#define stereoMatchAPIDLL __declspec(dllexport) 
#else
#define stereoMatchAPIDLL __declspec(dllimport) 
#endif


class stereoMatch
{
    cv::Size imageSize;

    cv::Rect validROIL;//图像校正之后，会对图像进行裁剪，这里的validROI就是指裁剪之后的区域  
    cv::Rect validROIR;
    void init(cv::Size imageSize);
    cv::Mat cameraMatrix, distortionCoeffs; //中间相机参数
    //cv::Mat rgbImageL, grayImageL;
    //cv::Mat rgbImageR, grayImageR;
    cv::Mat rectifyImageL, rectifyImageR, undistortedImage; //校正结果
    int  numDisparities;
    cv::Mat mapLx, mapLy, mapRx, mapRy;     //映射表  

    cv::Mat cameraMatrixL, distCoeffL, cameraMatrixR, distCoeffR, R, T;
    cv::Mat R1, R2, P1, P2, Q;
    double angle_deg;//相机夹角

    // ========== 新增：双目姿态融合相关成员 ==========
    cv::Mat stereoR;            // c1 -> c2 旋转矩阵
    cv::Mat stereoT;            // c1原点在c2坐标系下的平移
    cv::Mat R_center_c1;        // Center -> c1 旋转矩阵

    void buildCenterRotation(); // 根据 stereoR/stereoT 构造 R_center_c1

    // HopeNet ZYX 欧拉角 (度) <-> 旋转矩阵
    static cv::Mat eulerZYXToMat(double yaw, double pitch, double roll);
    static cv::Vec3d matToEulerZYX(const cv::Mat& R);

    // 四元数辅助
    static cv::Vec4d matToQuat(const cv::Mat& R);
    static cv::Mat quatToMat(const cv::Vec4d& q);

public:
    stereoMatchAPIDLL  stereoMatch(int width, int height);
    stereoMatchAPIDLL ~stereoMatch() {};
    //0 left ; 1 right; 2
    stereoMatchAPIDLL  cv::Mat match_remap(cv::Mat data, int cameraIndex);
    stereoMatchAPIDLL  cv::Vec3d calXYZ(cv::Point PL, cv::Point PR,bool flag);

    // ========== 新增：HopeNet 双目姿态统一接口 ==========
    /**
     * @brief 将两个 HopeNet 输出的 yaw/pitch/roll 统一到 Center 坐标系
     * @param yaw1,pitch1,roll1  相机1 HopeNet 输出，单位：度
     * @param yaw2,pitch2,roll2  相机2 HopeNet 输出，单位：度
     * @param out_cam1  可选，输出通过相机1计算的 Center 姿态 (度)
     * @param out_cam2  可选，输出通过相机2计算的 Center 姿态 (度)
     * @param out_error 可选，输出两路结果的旋转差异 (度)
     * @return 四元数融合后的 Center 姿态 (yaw, pitch, roll)，单位：度
     *
     * HopeNet 约定：R = Rz(roll) * Ry(yaw) * Rx(pitch)，即 ZYX 内旋
     */
    stereoMatchAPIDLL cv::Vec3d calHeadPose(cv::Vec3d inpose1, cv::Vec3d inpose2,
        cv::Vec3d* out_cam1 = nullptr,
        cv::Vec3d* out_cam2 = nullptr,
        double* out_error = nullptr);

    //cv::Vec3d calXYZ(cv::Point PL);
};

#endif
