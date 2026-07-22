#pragma once

#ifdef CPPCONTROL_EXPORTS
#define ROBOTICAPIDLL __declspec(dllexport) 
#else
#define ROBOTICAPIDLL __declspec(dllimport) 
#endif
#include <iostream>
#include <vector>
#include <time.h>

class DynamicTargetAdjust;

// 机器人状态枚举（与 MBrightenErOCT::robotState 保持一致）
enum robotState
{
    RS_Ready,                // 就绪
    RS_Move,                 // 运动
    RS_Disabled,             // 去使能
    RS_PowerOff,             // 断电
    RS_ControllerDisconnected, // 控制器断开
    RS_EmergencyStop,        // 急停
    RS_CollisionStop,        // 碰撞停车 
    RS_Error                 // 错误
};

class Robotic
{

public:

    double VelocityMax;
    double VelocityNormal;
    double AccNormal;
    double VelocityPrecise; // mm/s
    double AccPrecise;
    double AngleVelocityNormal; // °/s
    double AngleAccNormal;
    double AngleVelocityPrecise; // °/s
    double AngleAccPrecise;
    int SleepTime;  //millisecond

    double step;
    double anglestep;

    //识别错误后后退距离
    double back_distance;

    bool getCurPosOn = false; // 是否连续读取坐标
    bool isDefaultTcp = false;
    // -64.249, -155.110, 45.77, 90, 0 ,-22.5
    double m_Tcp[6]; //= { 0, 0, 0, 90, 0 ,-22.5 };// {-dz*sin(22.5)+dx*cos(22.5), -dz*cos(22.5)-dx*sin(22.5), dy, 90, 0 ,-22.5}; //dz:127.89+40, dy:45.77
    double m_curPosJ[6] = { 90,0,60,0,100,0 }; //求运动学逆解时参考关节坐标，在每次读点时更新
    double m_curPosP[6] = { 0,0,0,0,0,0 }; //自定义TCP位置
    double m_myUCS[6] = { 0,0,0,0,0,0 }; //自定义UCS位置
    clock_t m_getPosTime;
    std::string ip;

    bool use8892Port = false;
private:

    double Theta1; //左相机朝向与支架夹角,角度制
    double Theta2; //支架与工具坐标系x轴夹角，角度制，已确定精确值67.50, 22.50(new)
    //double X_c_o; double Y_c_o; double Z_c_o; //OCT相机坐标系中左相机位置
    //double X_t_o; double Y_t_o; double Z_t_o; //OCT相机坐标系中TCP位置,这里的TCP为成像工具，而非机器人默认TCP,相对位移用不到

    double* m_InitPosJData;

public:
    DynamicTargetAdjust* m_dynamicTargetAdj;

public:
    ROBOTICAPIDLL Robotic() {};
    ROBOTICAPIDLL Robotic(const char* Ip);
    ROBOTICAPIDLL int Disable();
    ROBOTICAPIDLL bool Enable();
    ROBOTICAPIDLL void SetDynamicTarget(DynamicTargetAdjust* dynamicTargetAdj) { m_dynamicTargetAdj = dynamicTargetAdj; };
    ROBOTICAPIDLL void ResetTCP(double dx, double dy, double dz);

    ROBOTICAPIDLL void InitPosJData(double*& data);

    ROBOTICAPIDLL int Stop();
    ROBOTICAPIDLL bool IsBlendingDone();
    ROBOTICAPIDLL int SetBoxCO(int nBit, int state);
    ROBOTICAPIDLL int ReadEndDI(int nBit, int& nVal);
    ROBOTICAPIDLL int SetEndDO(int nBit, int nVal);
    ROBOTICAPIDLL int ReadEndDO(int nBit, int& nVal);
    ROBOTICAPIDLL int GrpReset();
    ROBOTICAPIDLL int GrpEnable();
    ROBOTICAPIDLL int Electrify();
    ROBOTICAPIDLL int ConnectToBox();
    ROBOTICAPIDLL int ConnectToController();
    ROBOTICAPIDLL bool IsConnected();  // 判断控制器是否连接
    ROBOTICAPIDLL void MoveRelL(int axisID, int dir, bool isBase);

    // 未连接状态的初始化（重连电箱与控制器并复位）
    ROBOTICAPIDLL int InitializeAfterConnect();
    // 断电状态上电封装
    ROBOTICAPIDLL int PowerOn();

    // 关节相对运动
    ROBOTICAPIDLL int MoveRelJ(int nAxisId, int nDirection, double dDistance);

    // 空间相对运动
    ROBOTICAPIDLL int MoveRelAxis(int nPoseId, int nDirection, double dDistance, bool isToolMotion = true);

    ROBOTICAPIDLL void Move(int nAxisID, int nDirection, double dDistance, bool isLong = false, bool isBase = true);
    ROBOTICAPIDLL int SendLongMoveEvent();
    ROBOTICAPIDLL int StartTracking(double P = 3, double I = 0.5, double D = 0); //5, 0.2, 0.1 
    ROBOTICAPIDLL int TrackingUpdate(std::vector<double> targetRel);
    ROBOTICAPIDLL int TrackingUpdate(double targetRel[6]);
    ROBOTICAPIDLL int StopTracking();

    ROBOTICAPIDLL bool StartServo(double servoTime, double lookaheadTime);
    ROBOTICAPIDLL int PushServoP(std::vector<double> pushPos, bool isConvertJoint = false);
    ROBOTICAPIDLL int PushServoJ(std::vector<double> pushPosJ);

    ROBOTICAPIDLL int SetFreeDriverState(bool state);
    ROBOTICAPIDLL void SetFreeDriver();
    // 设置速度比
    ROBOTICAPIDLL int SetOverride(double dOverride);

    // 读取当前速度比
    ROBOTICAPIDLL int ReadOverride(double& dOverride);

    //nrelMoveType: 相对运动类型，0为绝对值，1为叠加值(默认)，取0时一定注意角度dTarget_456的输入！！！
    ROBOTICAPIDLL void WayPointRel(double dTarget_1, double dTarget_2, double dTarget_3,
        double dTarget_4 = 0.0, double dTarget_5 = 0.0, double dTarget_6 = 0.0, int nrelMoveType = 1, int IsSlowMode = 0);
    //nrelMoveType: 相对运动类型，0为绝对值，1为叠加值(默认)，取0时一定注意角度dTarget_456的输入！！！
    ROBOTICAPIDLL void WayPointRelNoWait(double dTarget_1, double dTarget_2, double dTarget_3,
        double dTarget_4 = 0.0, double dTarget_5 = 0.0, double dTarget_6 = 0.0, int nrelMoveType = 1, int IsSlowMode = 0);

    ROBOTICAPIDLL void Rotate(double dJ6, double distance, int IsSlowMode = 1);

    ROBOTICAPIDLL void StopLongMove(int axisID, int dir, bool isBase = false);

    ROBOTICAPIDLL void InitPos();
    ROBOTICAPIDLL int InitPos(double pos[]);
    ROBOTICAPIDLL void BackPos();

    ROBOTICAPIDLL bool getCurPos();
    ROBOTICAPIDLL bool ReadActPos(double& dX, double& dY, double& dZ, double& dRx, double& dRy, double& dRz, bool readDefaultTcp = true, bool defaultUCS = true);
    ROBOTICAPIDLL bool ReadActPos(double Pos[6], bool readDefaultTcp = true, bool defaultUCS = true);
    ROBOTICAPIDLL bool ReadActPosJ(double& J1, double& J2, double& J3, double& J4, double& J5, double& J6);
    ROBOTICAPIDLL bool ReadActPosJ(double PosJ[6]);

    //dJ:参考关节坐标，Pos:待解空间坐标，dTargetJ:目标关节坐标
    ROBOTICAPIDLL bool GetInverseKin(std::vector<double> dJ, std::vector<double> Pos, std::vector<double>& dTargetJ);

    ROBOTICAPIDLL bool GetForwardKin(const double PosJ[6], double dPos[6], bool readDefaultTcp = false);

    //dCamera_c: 当前相机坐标系(左手)下的目标相机位置, tcp_b: Base坐标系下的当前tcp位置, dTcp_b: Base坐标系下的目标tcp位置
    ROBOTICAPIDLL void Camera2Base(std::vector<double> dCamera_cl, std::vector<double> Tcp_b, std::vector<double>& dTcp_b);
    ROBOTICAPIDLL void Camera2Base(double dCamera_cl[6], double Tcp_b[6], double dTcp_b[6]);// 可优化，舍弃Theta2，统一通过m_Tcp计算转换关系
    // 左手相机坐标系下的相对运动转目标Tcp相对Base坐标
    ROBOTICAPIDLL void MoveRel2dTcp(const std::vector<double> dCamera_CameraLeft, const std::vector<double> Tcp_Base, std::vector<double>& dTcp_Base);
    ROBOTICAPIDLL void MoveRel2dTcp(const double dCamera_CameraLeft[6], const double Tcp_Base[6], double dTcp_Base[6]);

    ROBOTICAPIDLL double RotCompensation();

    ROBOTICAPIDLL void Tcp2Base(double Pos_t[6], double tcpPos[6], double Pos_b[6]);
    ROBOTICAPIDLL void Base2Tcp(double Pos_b[6], double tcpPos[6], double Pos_t[6]);

    ROBOTICAPIDLL void PoseSub(double Pose1[6], double Pose2[6]);
    ROBOTICAPIDLL void PoseSub(const double Pose1[6], const double Pose2[6], double PoseOut[6]);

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
    ROBOTICAPIDLL void RobTest();

	// 磁锁操作相关接口
	ROBOTICAPIDLL int SetMaglockState(int state);      // 设置磁锁状态
	ROBOTICAPIDLL int ReadMaglockState(int& state);    // 读取磁锁状态
	ROBOTICAPIDLL int ReadBoxCO(int nBit, int& nVal);  // 读取电箱数字输出状态（通用接口）

	// 磁锁操作便捷方法
	ROBOTICAPIDLL bool OpenMaglock();         // 开启磁锁
	ROBOTICAPIDLL bool CloseMaglock();        // 关闭磁锁
	ROBOTICAPIDLL bool IsMaglockOpen();       // 判断磁锁是否开启
	ROBOTICAPIDLL int GetMaglockState();      // 获取磁锁状态（返回状态值，-1表示读取失败）

	// 槽型光耦传感器相关接口（CI2和CI3）
	ROBOTICAPIDLL int ReadCI0State(int& state);        // 读取CI2状态（槽型光耦2）
	ROBOTICAPIDLL int ReadCI1State(int& state);        // 读取CI3状态（槽型光耦3）
	ROBOTICAPIDLL bool IsCI0Blocked();                 // 判断CI2是否被遮挡（返回true表示被遮挡）
	ROBOTICAPIDLL bool IsCI1Blocked();                 // 判断CI3是否被遮挡（返回true表示被遮挡）

    // 读取机器人状态封装接口
    /**
     * @brief 读取机器人关键状态（HRIF_ReadCurFSM 封装）
     * @param[out] state 返回的机器人状态枚举值
     * @return 0 表示成功，非0为底层接口错误码
     */
    ROBOTICAPIDLL int ReadRobotState(robotState& state);

    /**
     * @brief 机器人回到待机位置（HRIF_XToStandby 封装）
     * @return 0 表示成功，非0为底层接口错误码
     */
    ROBOTICAPIDLL int XToStandby();
};
