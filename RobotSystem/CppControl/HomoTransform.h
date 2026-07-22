#pragma once

#include <iostream>
#include <math.h>
#include <Eigen/Geometry>
// #define SOPHUS_USE_BASIC_LOGGING
// #include <sophus/se3.hpp>
// #include ".\eigen-3.4.0\Eigen\Geometry"
// #include "./Sophus-1.22.10/sophus/se3.hpp"
// #define PI acos(-1)
// #define EPS 1e-10
// #define FilterOn true
namespace HT
{
    const double PI = acos(-1);
    constexpr double EPS = 1e-10;
    constexpr bool FilterOn = false;
}

// using namespace Eigen;

class HomoTransform
{
private:
    // Sophus::SE3d se3;
    // Eigen::Matrix4d m_tform;
    Eigen::Isometry3d m_tform = Eigen::Isometry3d::Identity();
    // Matrix3d rotm;
    // Vector3d trvec;

public:
    HomoTransform() {};
    HomoTransform(const double pos[], bool useQuaternion = false); // HansRobot位姿描述（笛卡尔空间坐标(x,y,z,rx,ry,rz)）转齐次变换矩阵
    HomoTransform(double x, double y, double z, double Rx, double Ry, double Rz);
    HomoTransform(double x, double y, double z, double Qw, double Qx, double Qy, double Qz); // 平移向量+四元数转齐次变换矩阵
    HomoTransform(const double arr[4][4]);
    HomoTransform(const Eigen::Matrix4d tform_in) : m_tform(tform_in) {};
    // HomoTransform(const Sophus::SE3d se3_in) : se3(se3_in){};
    HomoTransform(const Eigen::Transform<double, 3, Eigen::Isometry> tform_in) : m_tform(tform_in) {};
    void getPos(double pos[6]); // 齐次变换矩阵转HansRobot位姿描述（笛卡尔空间坐标(x,y,z,rx,ry,rz)）
    void getPos(double& x, double& y, double& z, double& Rx, double& Ry, double& Rz);
    void getPosQ(double posQ[7]);
    void getPosQ(double& x, double& y, double& z, double& Qw, double& Qx, double& Qy, double& Qz);
    double getMatElement(int i, int j);
    void printMat();
    void printPos();
    void printPosQ();

    Eigen::Matrix3d getRotm();
    Eigen::Vector3d getTrvec();

    friend HomoTransform operator*(const HomoTransform& t1, const HomoTransform& t2);
    friend HomoTransform operator-(const HomoTransform& t1, const HomoTransform& t2);//返回t1相对t2的位姿(t1,t2参考坐标系须相同)
};

Eigen::Isometry3d TransFormFilter(Eigen::Isometry3d tform);

void HomoTransformTest();