#pragma once
#ifndef __SettingInfo__
#define __SettingInfo__

#ifdef COMMON_EXPORTS
#define SETTINGINFO_APIDLL __declspec(dllexport) 
#else
#define SETTINGINFO_APIDLL __declspec(dllimport) 
#endif


#include "iostream"

#define BIT0  1
#define BIT1  2
#define BIT2  4
#define BIT3  8
#define BIT4  16
#define BIT5  32
#define BIT6  64
#define BIT7  128
#define BIT8  (1<<8)
#define BIT9  (1<<9)
#define BIT10  (1<<10)
#define BIT11  (1<<11)


class TiXmlDocument;


class SETTINGINFO_APIDLL  SettingInfo
{
	//static SettingInfo* g_instance=NULL;
public:
	static SettingInfo* GetInstance()
	{
		/*if (g_instance == 0)
		{
			g_instance = new SettingInfo();
			return g_instance;
		}*/
		static SettingInfo g_instance;
		return (SettingInfo*)&g_instance;
	}
    bool IsFaceRemap;
	bool IsEyeMatch;
	bool IsPupilRemap;
	bool IsPupilMatch;

	bool IsRunPrecise;//是否运行精定位
	bool startconscapture;

	int   EndPosNum;//精定位次数
	bool  IsConnPos; //连续运作定位

	int CamreaLExposureTime=15000;
	int CamreaRExposureTime = 15000;
	int CamreaMExposureTime = 5000;
	//瞳孔与OCT相机间的工作距离（OCT坐标系Z轴方向）
	double dZPupil;

	//瞳孔相机成像平面上像素物理尺寸
	double PupilPixelSize;
	//瞳孔相机准星偏移像素
	double PixelOffset_x;
	double PixelOffset_y;

	//OCT相机坐标系中左相机坐标系原点位置
	double X_c_o;
	double Y_c_o;
	double Z_c_o;
	double Z_c_o_orig;
	double Z_c_o_corrected;
	double Z_c_o_min;
	double Z_c_o_max;

	//OCT相机坐标系中TCP位置
	double X_t_o;
	double Y_t_o;
	double Z_t_o;

	double angleLeftCamera;

	double LightPixel;	//固视灯像素与角度的线性关系斜率
	int LightXrange;	//固视灯X轴的范围
	int LightYrange;	//固视灯Y轴的范围

	double MinXY;//精定位最小振荡限制
	double MinZ;//精定位最小振荡限制
	double MinR;//最小旋转角度振荡限制
	double MinR_Light;//最小固视灯振荡限制

	double InitPosJData[6]; 
	double InitPosData[6];// = { 0, 280, 450, 180.000, 0, -22.5 }默认工具中心;
	double InitPosData_Tcp[6];// = { 0, 280, 450, -90, 0, 0 }自定义工具中心;

	double InitPosDataSeat[6];
	double InitPosDataStand[6];
	double InitPosDataLieHalf[6];
	double InitPosDataLieFlat[6];
	double InitPosDataReversal[6];
	double InitPosDataMove[6];

	double requiredAngle_pupil[3];
	double requiredAngle_face[3];
	double eye_R;

	double gaze_X;
	double gaze_Y;

	bool IsLefeEyeCheck;
	bool IsHandTrackMode = false;//是否手动跟踪模式

	//运行速度及加速度(与robotic关联，暂不加入配置文件）
	//double VelocityNormal;
	//double AccNormal;
	//double VelocityPrecise;
	//double AccPrecise;

	double imgAheadTime;

	//BIT1  OCT 参考臂对焦
	//m_debugFlagCtrl->addSetBitFlag(2, "打印各节点时间信息", false);
	//m_debugFlagCtrl->addSetBitFlag(3, "打印机器人对位信息", false);
	//m_debugFlagCtrl->addSetBitFlag(4, "打印机器人伺服点位", false);
	//m_debugFlagCtrl->addSetBitFlag(5, "保存OCT采图时眼球位置", false);
	//m_debugFlagCtrl->addSetBitFlag(6, "保存OCT采图时眼球图片", false);
	//m_debugFlagCtrl->addSetBitFlag(7, "保存各项识别结果到文件", false);
	int debugFlag;


	//流程控制
	//mapFlag.insert(pair<int, QString>(0, QStringLiteral("注视角度判断")));
	//mapFlag.insert(pair<int, QString>(1, QStringLiteral("同步OCT对焦")));
	//mapFlag.insert(pair<int, QString>(2, QStringLiteral("同步OCT采集")));
	//mapFlag.insert(pair<int, QString>(3, QStringLiteral("OCT采集后复位")));
	// m_testFlagCtrl->addSetBitFlag(4, "模拟OCT系统", false);
	//mapFlag.insert(pair<int, QString>(6, QStringLiteral("失败是否重采OCT")));
	//mapFlag.insert(pair<int, QString>(8, QStringLiteral("固视灯自动调节")));
	//mapFlag.insert(pair<int, QString>(9, QStringLiteral("注视角度跟踪")));
	unsigned long long FlowCtrlFlag;



	unsigned long long CaptureCons;

	std::string SampleCode;
	int SampleIndex;

	int m_octBscanStep=1;//cslong 20250530 OCT扫描分几步完成

	//机器人运动控制参数
	double VelocityNormal ;
	double AccNormal ;
	double VelocityPrecise ;
	double AccPrecise;
	double AngleVelocityPrecise;
	double AngleAccPrecise;
	
	// 机器人奇异点监控阈值
	double WristJ5Threshold;
	double ShoulderSinThreshold;
	double ShoulderVelocityThreshold;
	double ElbowJ3Threshold;
	int VelocityHistorySize;
	double CollisionJ5Min;
	double CollisionJ5Max;

	//是否连续OCT采图，中间不间隔
	//true 中间间隔3s才再次启动oct采集
	bool isSleepOCTAcq = true;//
	/**
	 * @brief Sets or clears the specified bit in the given data.
	 *
	 * This function modifies a specific bit (as specified by BitIndex) in the data variable.
	 * If flag is 1, the bit at BitIndex will be set to 1.
	 * If flag is 0, the bit at BitIndex will be cleared to 0.
	 *
	 * @param data A reference to an unsigned long long integer whose bit needs to be modified.
	 * @param BitIndex The index of the bit that needs to be set or cleared (0-indexed).
	 * @param flag The value to set the bit to (either 0 or 1).
	 */
	static void SetBit(unsigned long long& data, int BitIndex, int flag) {
		// 创建一个掩码，该掩码只有BitIndex位置的位是1，其他位都是0
		//unsigned long long mask =    (unsigned long long) (unsigned long long)flag ==1? (  ((unsigned long long)1) << BitIndex) : 0;
		unsigned long long mask = ((unsigned long long)1) << BitIndex;
		// 使用按位或操作符设置目标位
		data =  ((data & (~mask)) | ((unsigned long long)flag << BitIndex));
	}
public:
	void LoadData(std::string path = "");
    void SaveDocDataToFile(std::string path = "");

	//SetDocItemData("Config/DetailCfg/dZPupil", "0");
	void SetDocItemData(std::string name, std::string value);
private:
	SettingInfo() {
		IsFaceRemap = true;
		IsEyeMatch = true;
		IsPupilRemap = false;
		IsPupilMatch = true;
		EndPosNum = 0xffff;
		IsConnPos = true;
		IsRunPrecise = false;

		InitPosData_Tcp[0] = 350;
		InitPosData_Tcp[1] = 390;
		InitPosData_Tcp[2] = 390;
		InitPosData_Tcp[3] = -90;
		InitPosData_Tcp[4] = 0;
		InitPosData_Tcp[5] = -96;

		InitPosData[0] = 140;
		InitPosData[1] = 393;
		InitPosData[2] = 442;
		InitPosData[3] = 180;
		InitPosData[4] = 0;
		InitPosData[5] = -118.5;

		InitPosJData[0] = 69.711;
		InitPosJData[1] = -0.218;
		InitPosJData[2] = 78.934;
		InitPosJData[3] = 0;
		InitPosJData[4] = 100.839;
		InitPosJData[5] = 8.207;
		
		PupilPixelSize = 0.021339; //0.021739;//0.0144; // 0.01678;
		PixelOffset_x = -10;//-55; //;
		PixelOffset_y = 105;//-124; //;

		dZPupil = 0; //20

		//右眼：-56.6，-8.6，-49 左眼：-56.8，-7.5，-49
		Z_c_o_min = -80; //最小
		Z_c_o_max = -60;//最大
		X_c_o = -56;     //-56.8 -57.4
		Y_c_o = -4.3;      //-7.5
		Z_c_o = -76; //-60.5
		Z_c_o_orig = Z_c_o;
		Z_c_o_corrected = 0; //oct 计算出的 会赋值给Z_c_o_orig
		X_t_o = 0;
		Y_t_o = 0;
		Z_t_o = 0;
		MinXY = 0.2;
		MinZ = 0.2;     //1.0
		MinR = 0.5;
		MinR_Light = 1.5;
		LightPixel = 0.108;
		LightXrange = 480;  //原来为380， 有问题
		LightYrange = 480;


		requiredAngle_pupil[0] = 0;
		requiredAngle_pupil[1] = 0;
		requiredAngle_pupil[2] = 0;

		requiredAngle_face[0] = 0;
		requiredAngle_face[1] = 0;
		requiredAngle_face[2] = 0;

		eye_R = 17;

		gaze_X = 200;
		
		
		gaze_Y= 200;

		imgAheadTime = 0.050;
		

		//bit[0] 显示pupil边缘检测
		//bit[1] 保存pupil过程图
		//bit[2] 同步OCT采集
		//bit[3] OCT采集后复位
		//bit[7] 记录眼球信息
		FlowCtrlFlag = 0;


		//bit 0
		//bit 1  保持文件
		//Bit 2  效率测试
		//Bit 3  动态路径，控制逻辑测试
		debugFlag = 0 ;// BIT2 | BIT3 | BIT5;// 0x08;//0000

		CaptureCons = 0;

		startconscapture = false;


		VelocityNormal = 100;
		AccNormal = 200;
		VelocityPrecise = 80;// 100;
		AccPrecise = 100; // 100;
		AngleAccPrecise = 11; // 100;
		AngleVelocityPrecise = 10;// 100;
		
		// 奇异点监控默认阈值
		WristJ5Threshold = 5.0;
		ShoulderSinThreshold = 0.1;
		ShoulderVelocityThreshold = 10.0;
		ElbowJ3Threshold = 15.0;
		VelocityHistorySize = 5;
		CollisionJ5Min = -130.0;
		CollisionJ5Max = 130.0;

	}
	TiXmlDocument *doc=NULL;
	void GetDoubleArray(double arr[6], std::string str);
};

#endif // !__SettingInfo__
