#include "HomoTransform.h"

// using namespace Eigen;
// using namespace HT;

HomoTransform::HomoTransform(const double pos[], bool useQuaternion)
{
    if (useQuaternion)
    {
        Eigen::Vector3d trvec = { pos[0], pos[1], pos[2] };
        Eigen::Quaterniond quaternion = { pos[3], pos[4], pos[5], pos[6] };
        m_tform.pretranslate(trvec);
        m_tform.rotate(quaternion);
    }
    else
    {
        // HomoTransform(pos[0], pos[1], pos[2], pos[3], pos[4], pos[5]);
        Eigen::Vector3d trvec = { pos[0], pos[1], pos[2] };
        // 欧拉角转旋转矩阵，可能有更简洁写法
        // HansRobot使用ZYX欧拉角描述位姿但pos中顺序为(rx,ry,rz)，等价于RPY(XYZ)，当作RPY角更易理解/
        Eigen::AngleAxisd rollAngle(Eigen::AngleAxisd(pos[3] * HT::PI / 180.0, Eigen::Vector3d::UnitX()));
        Eigen::AngleAxisd pitchAngle(Eigen::AngleAxisd(pos[4] * HT::PI / 180.0, Eigen::Vector3d::UnitY()));
        Eigen::AngleAxisd yawAngle(Eigen::AngleAxisd(pos[5] * HT::PI / 180.0, Eigen::Vector3d::UnitZ()));
        Eigen::Matrix3d rotm;                     // 涉及类型转换不能在定义时赋值
        rotm = yawAngle * pitchAngle * rollAngle; // RPY顺序左乘，Euler顺序右乘

        // m_tform.setIdentity();
        m_tform.matrix().block<3, 3>(0, 0) = rotm;
        m_tform.matrix().block<3, 1>(0, 3) = trvec;
    }

    // Eigen::Quaterniond quaternion = yawAngle * pitchAngle * rollAngle;
}

HomoTransform::HomoTransform(double x, double y, double z, double Rx, double Ry, double Rz)
{
    Eigen::Vector3d trvec = { x, y, z };
    // 欧拉角转旋转矩阵，可能有更简洁写法
    // HansRobot使用ZYX欧拉角描述位姿但pos中顺序为(rx,ry,rz)，等价于RPY(XYZ)，当作RPY角更易理解
    Eigen::AngleAxisd rollAngle(Eigen::AngleAxisd(Rx * HT::PI / 180.0, Eigen::Vector3d::UnitX()));
    Eigen::AngleAxisd pitchAngle(Eigen::AngleAxisd(Ry * HT::PI / 180.0, Eigen::Vector3d::UnitY()));
    Eigen::AngleAxisd yawAngle(Eigen::AngleAxisd(Rz * HT::PI / 180.0, Eigen::Vector3d::UnitZ()));
    Eigen::Matrix3d rotm;                     // 涉及类型转换不能在定义时赋值
    rotm = yawAngle * pitchAngle * rollAngle; // RPY顺序左乘，Euler顺序右乘

    // m_tform.setIdentity();
    m_tform.matrix().block<3, 3>(0, 0) = rotm;
    m_tform.matrix().block<3, 1>(0, 3) = trvec;
}

HomoTransform::HomoTransform(double x, double y, double z, double Qw, double Qx, double Qy, double Qz)
{
    Eigen::Vector3d trvec = { x, y, z };
    Eigen::Quaterniond quaternion = { Qx, Qy, Qz, Qw };
    m_tform.pretranslate(trvec);
    m_tform.rotate(quaternion);
}

HomoTransform::HomoTransform(const double arr[4][4])
{
    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j < 4; ++j)
        {
            m_tform(i, j) = arr[i][j];
        }
    }
    // rotm = m_tform.block<3, 3>(0, 0);
    // trvec = m_tform.block<3, 1>(0, 3);

    // std::cout << "vec after assignment:" << std::endl;
    // std::cout << trvec << std::endl;
}

double HomoTransform::getMatElement(int i, int j)
{
    return m_tform.matrix()(i, j);
}

void HomoTransform::printMat()
{
    std::cout << "------------------------------------------------" << std::endl;
    std::cout << this->m_tform.matrix() << std::endl;
    std::cout << "------------------------------------------------" << std::endl;
}

void HomoTransform::getPos(double pos[6])
{
    getPos(pos[0], pos[1], pos[2], pos[3], pos[4], pos[5]);
}

void HomoTransform::getPos(double& x, double& y, double& z, double& Rx, double& Ry, double& Rz)
{
    auto tfm = TransFormFilter(m_tform);
    Eigen::Vector3d trvec = tfm.matrix().block<3, 1>(0, 3);
    Eigen::Vector3d rotvec = tfm.matrix().block<3, 3>(0, 0).eulerAngles(2, 1, 0);
    // std::cout << tfm.matrix() << std::endl;

    x = trvec[0];
    y = trvec[1];
    z = trvec[2];
    Rx = rotvec[2] * 180.0 / HT::PI;
    Ry = rotvec[1] * 180.0 / HT::PI;
    Rz = rotvec[0] * 180.0 / HT::PI;
}

void HomoTransform::getPosQ(double posQ[7])
{
    getPosQ(posQ[0], posQ[1], posQ[2], posQ[3], posQ[4], posQ[5], posQ[6]);
}

void HomoTransform::getPosQ(double& x, double& y, double& z, double& Qw, double& Qx, double& Qy, double& Qz)
{
    Eigen::Vector3d trvec = m_tform.translation();
    Eigen::Quaterniond quaternion = Eigen::Quaterniond(m_tform.rotation());
    x = trvec[0];
    y = trvec[1];
    z = trvec[2];
    Qx = quaternion.x();
    Qy = quaternion.y();
    Qz = quaternion.z();
    Qw = quaternion.w();
}

void HomoTransform::printPos()
{
    double pos[6];
    getPos(pos);
    std::cout << pos[0] << ", " << pos[1] << ", " << pos[2] << ", " << pos[3] << ", " << pos[4] << ", " << pos[5] << std::endl;
}


Eigen::Matrix3d HomoTransform::getRotm()
{
    return m_tform.matrix().block<3, 3>(0, 0);
}

Eigen::Vector3d HomoTransform::getTrvec()
{
    return m_tform.matrix().block<3, 1>(0, 3);
}

HomoTransform operator*(const HomoTransform& t1, const HomoTransform& t2)
{
    return HomoTransform(TransFormFilter(t1.m_tform * t2.m_tform));
}

HomoTransform operator-(const HomoTransform& t1, const HomoTransform& t2)
{
    return HomoTransform(TransFormFilter(t2.m_tform.inverse() * t1.m_tform));
}


Eigen::Isometry3d TransFormFilter(Eigen::Isometry3d tform)
{
    Eigen::Isometry3d res(tform);
    if (HT::FilterOn)
    {
        for (int i = 0; i < 4; ++i)
        {
            for (int j = 0; j < 4; ++j)
            {
                if (std::abs(res(i, j)) < HT::EPS)
                {
                    res(i, j) = 0.0;
                }
            }
        }
    }
    
    return res;
}

void HomoTransformTest()
{
    double pos1[6] = { 1, 2, 3, 0, 0, 30 };
    HomoTransform t1(pos1);

    double pos2[6] = { 1, 2, 3, 0, 90, 0 };
    HomoTransform t2(pos2);

    HomoTransform t3 = t1 * t2;

    t1.printMat();
    t1.printPos();
    t2.printMat();
    t2.printPos();
    t3.printMat();
    t3.printPos();

    // double a4[4][4] = {{0, 0, 1, 2}, {0, -1, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 1}};
    // HomoTransform t4(a4);
    // t4.printMat();
    // t4.printPos();

    getchar();
}
#if 0
int main() { HomoTransformTest(); }
#endif