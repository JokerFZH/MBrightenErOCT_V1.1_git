#pragma once

#ifdef CPPCONTROL_EXPORTS
#define ROBOTICAPIDLL __declspec(dllexport) 
#else
#define ROBOTICAPIDLL __declspec(dllimport) 
#endif

#include <vector>

class robotic
{
public:
    double VelocityMax;
    double VelocityNormal;
    double AccNormal;
    double VelocityPrecise; // mm/s
    double AccPrecise;
    double AngleVelocityPrecise; // °/s
    double AngleAccPrecise;

    bool isDefaultTcp = false;
    // -64.249, -155.110, 45.77, 90, 0 ,-22.5
    double m_Tcp[6] = { -64.249, -155.110, 45.77, 90, 0 ,-22.5 };// {-dz*sin(22.5)+dx*cos(22.5), -dz*cos(22.5)-dx*sin(22.5), dy, 90, 0 ,-22.5}; //dz:127.89+40, dy:45.77

private:
    double Theta1; //左相机朝向与支架夹角,角度制
    double Theta2; //支架与工具坐标系x轴夹角，角度制，已确定精确值67.50, 22.50(new)
    //double X_c_o; double Y_c_o; double Z_c_o; //OCT相机坐标系中左相机位置
    //double X_t_o; double Y_t_o; double Z_t_o; //OCT相机坐标系中TCP位置,这里的TCP为成像工具，而非机器人默认TCP,相对位移用不到

    double* m_InitPosData;
    
public:
    ROBOTICAPIDLL robotic();
    ROBOTICAPIDLL int Disable();
    ROBOTICAPIDLL bool Enable();

    ROBOTICAPIDLL void InitPosData(double *&data);

    ROBOTICAPIDLL void MoveRelL(int axisID, int dir);

    ROBOTICAPIDLL int Stop();
    ROBOTICAPIDLL bool IsBlendingDone();
    ROBOTICAPIDLL int SetBoxCO(int nBit,int state);

    ROBOTICAPIDLL void Move(int nAxisID, int nDirection, double dDistance, bool isLong= false);

    ////计算静止点位开始的运动轨迹
    //ROBOTICAPIDLL bool CalServoPoints(std::vector<double> startPos, std::vector<double> dstPos, std::vector<std::vector<double>>& ServoPoints);
    ////计算从正在运动的上一轨迹中插入的新轨迹
    //ROBOTICAPIDLL bool CalServoPoints(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints);
    //ROBOTICAPIDLL bool ChangeServoPoints(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints);
    ROBOTICAPIDLL bool StartServo(double servoTime, double lookaheadTime);
    ROBOTICAPIDLL int PushServoP(std::vector<double> pushPos);
    ROBOTICAPIDLL int PushServoJ(std::vector<double> pushPosJ);

    //nrelMoveType: 相对运动类型，0为绝对值，1为叠加值(默认)，取0时一定注意角度dTarget_456的输入！！！
    ROBOTICAPIDLL void WayPointRel(double dTarget_1, double dTarget_2, double dTarget_3, 
        double dTarget_4 = 0.0, double dTarget_5 = 0.0, double dTarget_6 = 0.0, int nrelMoveType = 1, int IsSlowMode = 0);
    //nrelMoveType: 相对运动类型，0为绝对值，1为叠加值(默认)，取0时一定注意角度dTarget_456的输入！！！
    ROBOTICAPIDLL void WayPointRelNoWait(double dTarget_1, double dTarget_2, double dTarget_3, 
        double dTarget_4 = 0.0, double dTarget_5 = 0.0, double dTarget_6 = 0.0, int nrelMoveType = 1, int IsSlowMode = 0);

    ROBOTICAPIDLL void Rotate(double dJ6, double distance, int IsSlowMode = 1);

    ROBOTICAPIDLL void StopLongMove(int axisID, int dir);

    ROBOTICAPIDLL void InitPos();

    ROBOTICAPIDLL bool ReadActPos(double& dX, double& dY, double& dZ, double& dRx, double& dRy, double& dRz, bool readDefaultTcp = true);
    ROBOTICAPIDLL bool ReadActPos(double Pos[6], bool readDefaultTcp = true);
    ROBOTICAPIDLL bool ReadActPosJ(double& J1, double& J2, double& J3, double& J4, double& J5, double& J6);
    ROBOTICAPIDLL bool ReadActPosJ(double PosJ[6]);

    //dJ:参考关节坐标，Pos:待解空间坐标，dTargetJ:目标关节坐标
    ROBOTICAPIDLL bool GetInverseKin(std::vector<double> dJ, std::vector<double> Pos, std::vector<double>& dTargetJ);

    //dCamera_c: 当前相机坐标系(左手)下的目标相机位置, tcp_b: Base坐标系下的当前tcp位置, dTcp_b: Base坐标系下的目标tcp位置
    ROBOTICAPIDLL void Camera2Base(std::vector<double> dCamera_cl, std::vector<double> Tcp_b, std::vector<double>& dTcp_b);
    ROBOTICAPIDLL void Camera2Base(double dCamera_cl[6], double Tcp_b[6], double dTcp_b[6]);// 可优化，舍弃Theta2，统一通过m_Tcp计算转换关系

    ROBOTICAPIDLL void Tcp2Base(double Pos_t[6], double tcpPos[6], double Pos_b[6]);
    ROBOTICAPIDLL void Base2Tcp(double Pos_b[6], double tcpPos[6], double Pos_t[6]);

    ROBOTICAPIDLL void PoseSub(double Pose1[6], double Pose2[6]);

    //以下OCT相机也可以是中间瞳孔识别相机，转换关系相同，偏移位置不同
    //X_c_o:相机坐标系原点在OCT相机坐标系中的位置，默认为零时不考虑固定偏移距离仅考虑方向转换
    ROBOTICAPIDLL void Transfer_CameraToOCT(double x_c, double y_c, double z_c, double& x_o, double& y_o, double& z_o,
        double X_c_o = 0.0, double Y_c_o = 0.0, double Z_c_o = 0.0);
    //X_t_o:TCP坐标系原点在OCT相机坐标系中的位置，默认为零时不考虑固定偏移距离仅考虑方向转换
    ROBOTICAPIDLL void Transfer_OCTToBaseRel(double x_o, double y_o, double z_o, double tcpPos[6],
        double& x_rel_b, double& y_rel_b, double& z_rel_b, double X_t_o = 0.0, double Y_t_o = 0.0, double Z_t_o = 0.0);
    //X_t_o:TCP坐标系原点在OCT相机坐标系中的位置，默认为零时不考虑固定偏移距离仅考虑方向转换
    ROBOTICAPIDLL void Transfer_OCTToBaseAbs(double x_o, double y_o, double z_o, double tcpPos[6], 
        double& x_abs_b, double& y_abs_b, double& z_abs_b, double X_t_o = 0.0, double Y_t_o = 0.0, double Z_t_o = 0.0);

};

