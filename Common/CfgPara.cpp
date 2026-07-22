#include "./Pubh/CfgPara.h"
#include "./pubh/tinyxml.h"
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <windows.h>
const uint64_t TOTAL_SIZE = 64ULL * 1024 * 1024 * 1024; // 149 GB
const uint64_t RAW_DATA_OFFSET = sizeof(SelfMem);         // raw 数据紧跟结构体后
const uint64_t RAW_DATA_SIZE = 10ULL * 1024 * 1024 * 1024; // 最大 137.4GB(2000*6144*2000*3*2)
const uint64_t IMAGE_DATA_OFFSET = RAW_DATA_OFFSET + RAW_DATA_SIZE;
const uint64_t IMAGE_DATA_SIZE = TOTAL_SIZE - IMAGE_DATA_OFFSET; // 剩余给图像 11.2  (2000*3000*2000)

std::string getCurrentDateYYYYMM() {
	std::time_t now = std::time(nullptr);
	std::tm tm;
	localtime_s(&tm, &now);  // 安全版本

	std::ostringstream oss;
	oss << std::put_time(&tm, "%Y%m");
	return oss.str();
}

void CfgPara::LoadData(std::string path) {

	if (doc == nullptr)
	{
		doc = new TiXmlDocument();
	}

	if (path == "") {
		path = "../conf/OCT_params_default.xml";
	}
	if (!doc->LoadFile(path.c_str())) {
		// 处理加载失败的情况
		return;
	}

	fXRangeV = doc->GetNodeChildValueDouble("Config/ScanProcess/fXRangeV/Data");
	fYRangeV = doc->GetNodeChildValueDouble("Config/ScanProcess/fYRangeV/Data");
	fXRangeVCfg = fXRangeV;
	fYRangeVCfg = fYRangeV;
	fXOffsetV = doc->GetNodeChildValueDouble("Config/ScanProcess/fXOffsetV/Data");
	fYOffsetV = doc->GetNodeChildValueDouble("Config/ScanProcess/fYOffsetV/Data");
	fXOffsetVCfg = fXOffsetV;
	fYOffsetVCfg = fYOffsetV;
	fXRangeV_CFG_BG_ENFACE = doc->GetNodeChildValueDouble("Config/ScanProcess/fXRangeV_BG_ENFACE/Data",17);
	fYRangeV_CFG_BG_ENFACE = doc->GetNodeChildValueDouble("Config/ScanProcess/fYRangeV_BG_ENFACE/Data",17);
	uiNumAscan = doc->GetNodeChildValueInt("Config/ScanProcess/uiNumAscan/Data");
	uiNumBscan = doc->GetNodeChildValueInt("Config/ScanProcess/uiNumBscan/Data");
	uiNumBscanCfg = uiNumBscan;
	uiNumBcgrFrame = doc->GetNodeChildValueInt("Config/ScanProcess/uiNumBcgrFrame/Data");
	uiNumPixel = doc->GetNodeChildValueInt("Config/ScanProcess/uiNumPixel/Data");
	uiNumBscanRepeat = doc->GetNodeChildValueInt("Config/ScanProcess/uiNumBscanRepeat/Data");
	uiNumBscanAvg = doc->GetNodeChildValueInt("Config/ScanProcess/uiNumBscanAvg/Data");
	iXDirCfg = doc->GetNodeChildValueInt("Config/ScanProcess/iXDir/Data",-1);
	iYDirCfg = doc->GetNodeChildValueInt("Config/ScanProcess/iYDir/Data",1);
	iXDir = iXDirCfg;
	iYDir = iYDirCfg;
	uiAc = doc->GetNodeChildValueInt("Config/ScanProcess/uiAc/Data");
	uiBc = doc->GetNodeChildValueInt("Config/ScanProcess/uiBc/Data");
	fRi = doc->GetNodeChildValueDouble("Config/ScanProcess/fRi/Data");
	fRo = doc->GetNodeChildValueDouble("Config/ScanProcess/fRo/Data");
	fXc = doc->GetNodeChildValueDouble("Config/ScanProcess/fXc/Data");
	fYc = doc->GetNodeChildValueDouble("Config/ScanProcess/fYc/Data");
	fPc = doc->GetNodeChildValueDouble("Config/ScanProcess/fPc/Data");
	uiNs = doc->GetNodeChildValueInt("Config/ScanProcess/uiNs/Data");
	fRScatter = doc->GetNodeChildValueDouble("Config/ScanProcess/fRScatter/Data");
	stepAcqOverLen = doc->GetNodeChildValueDouble("Config/ScanProcess/stepAcqOverLen/Data");


	doc->GetNodeChildValueIntArray("Config/DataProcess/aiGrayLevel/Data", aiGrayLevel);
	doc->GetNodeChildValueIntArray("Config/DataProcess/aiStartPixel/Data", aiStartPixel);
	doc->GetNodeChildValueIntArray("Config/DataProcess/aiEndPixel/Data", aiEndPixel);
	doc->GetNodeChildValueIntArray("Config/DataProcess/aiCameraStartPixel/Data", aiCameraStartPixel);
	doc->GetNodeChildValueIntArray("Config/DataProcess/aiCameraEndPixel/Data", aiCameraEndPixel);

	// 初始化当前工作变量，默认使用当前模式索引
	int initIndex = ModeIndex;
	if (initIndex < 0 || initIndex >= MAX_CFG_MODE) initIndex = 0;
	startPixel = aiStartPixel[initIndex];
	endPixel = aiEndPixel[initIndex];
	cameraStartPixel = aiCameraStartPixel[initIndex];
	cameraEndPixel = aiCameraEndPixel[initIndex];

	grayLevel = doc->GetNodeChildValueInt("Config/DataProcess/grayLevel/Data");
	contrastA = doc->GetNodeChildValueInt("Config/DataProcess/contrastA/Data");
	contrastB = doc->GetNodeChildValueInt("Config/DataProcess/contrastB/Data");
	batchAscans = doc->GetNodeChildValueInt("Config/DataProcess/batchAscans/Data");
	batchFrames = doc->GetNodeChildValueInt("Config/DataProcess/batchFrames/Data");
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/adDispA2/Data", adDispA2);
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/adDispA3/Data", adDispA3);
	dispA2 = doc->GetNodeChildValueDouble("Config/DataProcess/dispA2/Data");
	dispA3 = doc->GetNodeChildValueDouble("Config/DataProcess/dispA3/Data");
	crop_percent = doc->GetNodeChildValueDouble("Config/DataProcess/crop_percent/Data");
	median_filter_size = doc->GetNodeChildValueInt("Config/DataProcess/median_filter_size/Data");
	uiPolarInnerNum = doc->GetNodeChildValueInt("Config/DataProcess/uiPolarInnerNum/Data");
	uiPolarOuterNum = doc->GetNodeChildValueInt("Config/DataProcess/uiPolarOuterNum/Data");
	uiPolarDir = doc->GetNodeChildValueInt("Config/DataProcess/uiPolarDir/Data");
	uiPolarScaling = doc->GetNodeChildValueInt("Config/DataProcess/uiPolarScaling/Data");
	h_cutting_num = doc->GetNodeChildValueInt("Config/DataProcess/h_cutting_num/Data");
	t_cutting_num = doc->GetNodeChildValueInt("Config/DataProcess/t_cutting_num/Data");
	bg_noise = doc->GetNodeChildValueDouble("Config/DataProcess/bg_noise/Data");
	bg_mask_correct = doc->GetNodeChildValueDouble("Config/DataProcess/bg_mask_correct/Data");
	IsOCTImgCorrection = doc->GetNodeChildValueBool("Config/DataProcess/IsOCTImgCorrection/Data",true);
	GetDoubleArray(OCTImgCorrectionPara, "Config/DataProcess/OCTImgCorrectionPara/Data");

	pythonModelType = doc->GetNodeChildValueInt("Config/PythonModelType/Data",2);

	fXMaxV = doc->GetNodeChildValueDouble("Config/SignalContrl/fXMaxV/Data");
	fYMaxV = doc->GetNodeChildValueDouble("Config/SignalContrl/fYMaxV/Data");
	fXScaleVM = doc->GetNodeChildValueDouble("Config/SignalContrl/fXScaleVM/Data");
	fYScaleVM = doc->GetNodeChildValueDouble("Config/SignalContrl/fYScaleVM/Data");
	uiUpdateRate = doc->GetNodeChildValueInt("Config/SignalContrl/uiUpdateRate/Data");
	fWaveEffi = doc->GetNodeChildValueDouble("Config/SignalContrl/fWaveEffi/Data");
	sPhyChannel = doc->GetNodeChildValue("Config/SignalContrl/sPhyChannel/Data");
	fExposureTime = doc->GetNodeChildValueDouble("Config/SignalContrl/fExposureTime/Data");
	grabertb = doc->GetNodeChildValueInt("Config/SignalContrl/grabertb/Data");
	DACLogFlag = doc->GetNodeChildValueInt("Config/SignalContrl/DACLogFlag/Data");
	DACAcc = doc->GetNodeChildValueInt("Config/SignalContrl/DACAcc/Data");
	DACNegetiveV = doc->GetNodeChildValueInt("Config/SignalContrl/DACNegetiveV/Data");
	fBackFlyStep = doc->GetNodeChildValueDouble("Config/SignalContrl/fBackFlyStep/Data");

	//forderFolder = doc->GetNodeChildValue("Config/Storage/forderFolder/Data"); 
	sysForderFolder = doc->GetNodeChildValue("Config/Storage/forderFolder/Data");
	forderFolder = sysForderFolder + "/" + getCurrentDateYYYYMM();

	// 备份路径，默认为空
	std::string tempBackupPath = doc->GetNodeChildValue("Config/Storage/backupPath/Data");
	backupPath = tempBackupPath.empty() ? "" : tempBackupPath;

	// 主路径最大容量，默认600GB
	maxPrimaryCapacityGB = doc->GetNodeChildValueInt("Config/Storage/maxPrimaryCapacityGB/Data");
	if (maxPrimaryCapacityGB <= 0) {
		maxPrimaryCapacityGB = 600;  // 默认值
	}

	// 自动迁移天数，默认半年
	autoMigrationDays = doc->GetNodeChildValueInt("Config/Storage/autoMigrationDays/Data");
	if (autoMigrationDays <= 0) {
		autoMigrationDays = 178;  // 默认值
	}

	// 启用自动迁移，默认false
	std::string enableAutoStr = doc->GetNodeChildValue("Config/Storage/enableAutoMigration/Data");
	enableAutoMigration = (enableAutoStr == "true" || enableAutoStr == "True" || enableAutoStr == "1");

	// 启用容量迁移，默认false
	std::string enableCapacityStr = doc->GetNodeChildValue("Config/Storage/enableCapacityMigration/Data");
	enableCapacityMigration = (enableCapacityStr == "true" || enableCapacityStr == "True" || enableCapacityStr == "1");

	TiXmlDocument sysDoc;
	if (sysDoc.LoadFile("../conf/System.xml"))
	{
		TiXmlElement* pRoot = sysDoc.FirstChildElement("Config");
		if (pRoot)
		{
			// 读取用户名
			TiXmlElement* pUser = pRoot->FirstChildElement("LastUserName");
			if (pUser && pUser->GetText())
			{
				std::string user = pUser->GetText();
				m_lastUserName = user;
			}
			// 参考臂样品臂螺距和参考臂步长
			TiXmlElement* pRefScrewPitch = pRoot->FirstChildElement("refScrewPitch");
			if (pRefScrewPitch && pRefScrewPitch->GetText()) {
				m_refScrewPitch = std::stod(pRefScrewPitch->GetText());
			}

			TiXmlElement* pPolarizerAScrewPitch = pRoot->FirstChildElement("polarizerAScrewPitch");
			if (pPolarizerAScrewPitch && pPolarizerAScrewPitch->GetText()) {
				m_polarizerAScrewPitch = std::stod(pPolarizerAScrewPitch->GetText());
			}

			TiXmlElement* pRefStepSize = pRoot->FirstChildElement("refStepSize");
			if (pRefStepSize && pRefStepSize->GetText()) {
				m_refStepSize = std::stoi(pRefStepSize->GetText());
			}

			TiXmlElement* pLastMigrationTime = pRoot->FirstChildElement("lastMigrationTime");
			if (pLastMigrationTime && pLastMigrationTime->GetText()) {
				lastMigrationTime = pLastMigrationTime->GetText();
			}

			// 读取 qlabel_Length
			TiXmlElement* pQlabelLength = pRoot->FirstChildElement("qlabel_Length");
			if (pQlabelLength && pQlabelLength->GetText())  // 检查节点存在且有文本值
			{
				// 转换为 int 类型（根据需要调整类型，如 std::stoi）
				qlabel_Length = std::stoi(pQlabelLength->GetText());
			}

			// 读取 qlabel_Width
			TiXmlElement* pQlabelWidth = pRoot->FirstChildElement("qlabel_Width");
			if (pQlabelWidth && pQlabelWidth->GetText())
			{
				qlabel_Width = std::stoi(pQlabelWidth->GetText());
			}

			// 读取 basemap_Lenth
			TiXmlElement* pBasemapLenth = pRoot->FirstChildElement("basemap_Lenth");
			if (pBasemapLenth && pBasemapLenth->GetText())
			{
				basemap_Lenth = std::stoi(pBasemapLenth->GetText());
			}

			// 读取 basemap_Width
			TiXmlElement* pBasemapWidth = pRoot->FirstChildElement("basemap_Width");
			if (pBasemapWidth && pBasemapWidth->GetText())
			{
				basemap_Width = std::stoi(pBasemapWidth->GetText());
			}

			// 读取机器人状态读取开关
			TiXmlElement* pRobotStateRead = pRoot->FirstChildElement("robotStateRead");
			if (pRobotStateRead && pRobotStateRead->GetText()) {
				robotStateRead = std::stoi(pRobotStateRead->GetText());
			}
		}
	}
}


bool CfgPara::snapShotOctSetting() {
	snapshot_scan_mode = scan_mode;
	snapshot_fXRangeV = fXRangeV;
	snapshot_fYRangeV = fYRangeV;
	snapshot_uiNumAscan = uiNumAscan;
	snapshot_uiNumBscan = uiNumBscan;
	snapshot_uiNumBscanRepeat = uiNumBscanRepeat;
	snapshot_fXOffsetV = fXOffsetV;
	snapshot_fYOffsetV = fYOffsetV;
	return true;
}

bool CfgPara::recoverOctSettingWithSnapshot() {
	scan_mode = snapshot_scan_mode;
	fXRangeV = snapshot_fXRangeV;
	fYRangeV = snapshot_fYRangeV;
	uiNumAscan = snapshot_uiNumAscan;
	uiNumBscan = snapshot_uiNumBscan;
	uiNumBscanRepeat = snapshot_uiNumBscanRepeat;
	fXOffsetV = snapshot_fXOffsetV;
	fYOffsetV = snapshot_fYOffsetV;
	return true;
}

template <typename T>
void UpdateXmlDataValue(TiXmlElement* parent, const std::string& elementName, const T& newValue) {
	// 查找指定的子节点  
	TiXmlElement* pElement = parent->FirstChildElement(elementName.c_str());
	if (pElement) {
		TiXmlElement* pData = pElement->FirstChildElement("Data");
		if (pData) {
			// 确保清除原有内容并设置新值  
			pData->Clear();

			// 将值转换为字符串写入 XML  
			std::string valueStr;

			// 如果是数值类型  
			if constexpr (std::is_arithmetic<T>::value) {
				if constexpr (std::is_floating_point<T>::value) {
					// 对浮点数进行格式化尝试，避免多余的小数位  
					std::ostringstream oss;
					oss << std::fixed << std::setprecision(8) << newValue; // 小数点后最多6位  
					auto result = oss.str();
					// 检查小数是否无意义（例如 ".000000"）  
					size_t dotPos = result.find('.');
					if (dotPos != std::string::npos) {
						// 删除小数点后多余的零  
						size_t lastNonZero = result.find_last_not_of('0');
						if (lastNonZero == dotPos) {
							// 如果只有小数点和零，则保留整数部分，去掉小数点  
							result.erase(dotPos);
						}
						else {
							// 否则截取有效数字（保留最后一个非零位）  
							result.erase(lastNonZero + 1);
						}
					}
					valueStr = result;
				}
				else {
					// 非浮点数使用默认的 std::to_string  
					valueStr = std::to_string(newValue);
				}
			}
			// 如果是 std::string 类型  
			else if constexpr (std::is_same<T, std::string>::value) {
				valueStr = newValue;
			}
			else {
				std::cerr << "Unsupported type for XML data update: " << typeid(T).name() << std::endl;
				return;
			}

			// 使用 TiXmlText 更新 <Data> 节点  
			TiXmlText* textNode = new TiXmlText(valueStr.c_str());
			pData->LinkEndChild(textNode);
		}
		else {
			std::cerr << "Error: <Data> element not found in node <" << elementName << ">" << std::endl;
		}
	}
	else {
		std::cerr << "Error: Element <" << elementName << "> not found." << std::endl;
	}
}


template <typename T>                                              
void UpdateXmlDataValueArray(TiXmlElement* parent, const std::string& elementName, const T* newValue,int len) 
{
	std::ostringstream oss;
	for (size_t i = 0; i < len; ++i) {
		if (i > 0) {
			oss << ",";
		}
		oss << newValue[i];
	}
	UpdateXmlDataValue(parent,  elementName, oss.str());
}

void CfgPara::SaveOCTConfigToFile(std::string path) 
{
	// 如果路径为空，使用默认路径  
	if (path.empty()) {  
		path = "../conf/OCT_params_default.xml";
	}

	// 加载原始 XML 文件  
	TiXmlDocument doc;
	if (!doc.LoadFile(path.c_str())) {
		std::cerr << "Failed to load config file: " << path << std::endl;
		return;
	}

	// 获取根节点  
	TiXmlElement* pRoot = doc.FirstChildElement("Config");
	if (!pRoot) {
		std::cerr << "Invalid config format: missing root element <Config>" << std::endl;
		return;
	}
	saveModeCfg();

	// *********** 更新 <ScanProcess> 部分 *********** //  
	TiXmlElement* pScanProcess = pRoot->FirstChildElement("ScanProcess");
	if (pScanProcess) {
		// 更新 fXRangeV  
		UpdateXmlDataValue(pScanProcess, "fXRangeV", fXRangeVCfg);

		// 更新 fYRangeV  
		UpdateXmlDataValue(pScanProcess, "fYRangeV", fYRangeVCfg);

		// 更新 fXOffsetV  
		UpdateXmlDataValue(pScanProcess, "fXOffsetV", fXOffsetVCfg);

		// 更新 fYOffsetV  
		UpdateXmlDataValue(pScanProcess, "fYOffsetV", fYOffsetVCfg);

		// 更新 uiNumAscan  
		UpdateXmlDataValue(pScanProcess, "uiNumAscan", uiNumAscan);

		// 更新 uiNumBscan  
		UpdateXmlDataValue(pScanProcess, "uiNumBscan", uiNumBscan);

		// 更新 uiNumBcgrFrame  
		UpdateXmlDataValue(pScanProcess, "uiNumBcgrFrame", uiNumBcgrFrame);

		// 更新 uiNumPixel  
		UpdateXmlDataValue(pScanProcess, "uiNumPixel", uiNumPixel);

		// 更新 uiNumBscanRepeat  
		UpdateXmlDataValue(pScanProcess, "uiNumBscanRepeat", uiNumBscanRepeat);

		// 更新 uiNumBscanAvg  
		UpdateXmlDataValue(pScanProcess, "uiNumBscanAvg", uiNumBscanAvg);

		// 更新 iXDirCfg
		UpdateXmlDataValue(pScanProcess, "iXDirCfg", iXDirCfg);

		// 更新 iYDirCfg
		UpdateXmlDataValue(pScanProcess, "iYDirCfg", iYDirCfg);

		// 更新 uiAc  
		UpdateXmlDataValue(pScanProcess, "uiAc", uiAc);

		// 更新 uiBc  
		UpdateXmlDataValue(pScanProcess, "uiBc", uiBc);

		// 更新 fRi  
		UpdateXmlDataValue(pScanProcess, "fRi", fRi);

		// 更新 fRo  
		UpdateXmlDataValue(pScanProcess, "fRo", fRo);

		// 更新 fXc  
		UpdateXmlDataValue(pScanProcess, "fXc", fXc);

		// 更新 fYc  
		UpdateXmlDataValue(pScanProcess, "fYc", fYc);

		// 更新 fPc  
		UpdateXmlDataValue(pScanProcess, "fPc", fPc);

		// 更新 uiNs  
		UpdateXmlDataValue(pScanProcess, "uiNs", uiNs);

		// 更新 fRScatter  
		UpdateXmlDataValue(pScanProcess, "fRScatter", fRScatter);
	}

	// *********** 更新 <DataProcess> 部分 *********** //  
	TiXmlElement* pDataProcess = pRoot->FirstChildElement("DataProcess");
	if (pDataProcess) {
		// 更新 grayLevel  
		UpdateXmlDataValue(pDataProcess, "grayLevel", grayLevel);

		// 更新 contrastA  
		UpdateXmlDataValue(pDataProcess, "contrastA", contrastA);

		// 更新 contrastB  
		UpdateXmlDataValue(pDataProcess, "contrastB", contrastB);

		// 更新 batchAscans  
		UpdateXmlDataValue(pDataProcess, "batchAscans", batchAscans);

		// 更新 batchFrames  
		UpdateXmlDataValue(pDataProcess, "batchFrames", batchFrames);


		// 更新 dispA2  
		UpdateXmlDataValue(pDataProcess, "dispA2", dispA2);

		// 更新 dispA3  
		UpdateXmlDataValue(pDataProcess, "dispA3", dispA3);

		// 更新 dispA2  
		UpdateXmlDataValue(pDataProcess, "adDispA2", adDispA2);

		// 更新 dispA3  
		UpdateXmlDataValue(pDataProcess, "adDispA3", adDispA3);


		// 更新 crop_percent  
		UpdateXmlDataValue(pDataProcess, "crop_percent", crop_percent);

		// 更新 median_filter_size  
		UpdateXmlDataValue(pDataProcess, "median_filter_size", median_filter_size);

		// 更新 h_cutting_num  
		UpdateXmlDataValue(pDataProcess, "h_cutting_num", h_cutting_num);

		// 更新 t_cutting_num  
		UpdateXmlDataValue(pDataProcess, "t_cutting_num", t_cutting_num);

		// 更新 bg_noise  
		UpdateXmlDataValue(pDataProcess, "bg_noise", bg_noise);

		// 更新 bg_mask_correct  
		UpdateXmlDataValue(pDataProcess, "bg_mask_correct", bg_mask_correct);
	
		UpdateXmlDataValueArray(pDataProcess, "aiGrayLevel", aiGrayLevel, MAX_CFG_MODE);
		UpdateXmlDataValueArray(pDataProcess, "aiStartPixel", aiStartPixel, MAX_CFG_MODE);
		UpdateXmlDataValueArray(pDataProcess, "aiEndPixel", aiEndPixel, MAX_CFG_MODE);
		UpdateXmlDataValueArray(pDataProcess, "aiCameraStartPixel", aiCameraStartPixel, MAX_CFG_MODE);
		UpdateXmlDataValueArray(pDataProcess, "aiCameraEndPixel", aiCameraEndPixel, MAX_CFG_MODE);
		UpdateXmlDataValueArray(pDataProcess, "adDispA2", adDispA2, MAX_CFG_MODE);
		UpdateXmlDataValueArray(pDataProcess, "adDispA3", adDispA3, MAX_CFG_MODE);
	}

	// *********** 更新 <SignalContrl> 部分 *********** //  
	TiXmlElement* pSignalContrl = pRoot->FirstChildElement("SignalContrl");
	if (pSignalContrl) {
		// 更新 fXMaxV  
		UpdateXmlDataValue(pSignalContrl, "fXMaxV", fXMaxV);

		// 更新 fYMaxV  
		UpdateXmlDataValue(pSignalContrl, "fYMaxV", fYMaxV);

		// 更新 fXScaleVM  
		UpdateXmlDataValue(pSignalContrl, "fXScaleVM", fXScaleVM);

		// 更新 fYScaleVM  
		UpdateXmlDataValue(pSignalContrl, "fYScaleVM", fYScaleVM);

		// 更新 uiUpdateRate  
		UpdateXmlDataValue(pSignalContrl, "uiUpdateRate", uiUpdateRate);

		// 更新 fWaveEffi  
		UpdateXmlDataValue(pSignalContrl, "fWaveEffi", fWaveEffi);

		// 更新 sPhyChannel  
		UpdateXmlDataValue(pSignalContrl, "sPhyChannel", sPhyChannel);

		// 更新 fExposureTime  
		UpdateXmlDataValue(pSignalContrl, "fExposureTime", fExposureTime);

		// 更新 grabertb  
		UpdateXmlDataValue(pSignalContrl, "grabertb", grabertb);

		// 更新 DACLogFlag  
		UpdateXmlDataValue(pSignalContrl, "DACLogFlag", DACLogFlag);

		// 更新 DACAcc  
		UpdateXmlDataValue(pSignalContrl, "DACAcc", DACAcc);

		// 更新 DACNegetiveV  
		UpdateXmlDataValue(pSignalContrl, "DACNegetiveV", DACNegetiveV);

		// 更新 fBackFlyStep  
		UpdateXmlDataValue(pSignalContrl, "fBackFlyStep", fBackFlyStep);
	}
	// *********** 更新 <StorageConfiguration> 部分*********** //  
	TiXmlElement* pStorage = pRoot->FirstChildElement("Storage");
	if (pStorage) {
		// 更新原有的 forderFolder（主存储路径）
		UpdateXmlDataValue(pStorage, "forderFolder", sysForderFolder);

		// 更新备份相关配置
		UpdateXmlDataValue(pStorage, "backupPath", backupPath);
		UpdateXmlDataValue(pStorage, "maxPrimaryCapacityGB", maxPrimaryCapacityGB);
		UpdateXmlDataValue(pStorage, "autoMigrationDays", autoMigrationDays);

		// 布尔值转换为字符串
		std::string enableAutoStr = enableAutoMigration ? "true" : "false";
		std::string enableCapacityStr = enableCapacityMigration ? "true" : "false";

		UpdateXmlDataValue(pStorage, "enableAutoMigration", enableAutoStr);
		UpdateXmlDataValue(pStorage, "enableCapacityMigration", enableCapacityStr);
	}
	TiXmlElement* pPythonModelType = pRoot->FirstChildElement("PythonModelType");
	if (pPythonModelType) 
	{
		// 更新加载pythen模型
		UpdateXmlDataValue(pPythonModelType, "Data", pythonModelType);
	}
	// 保存文件  
	if (!doc.SaveFile(path.c_str())) {
		std::cerr << "Failed to save config file: " << path << std::endl;
	}
	m_cfgIsChange = 1;
}

void CfgPara::SaveSystemConfigToFile(std::string path) {
	if (path.empty()) {
		path = "../conf/System.xml";
	}

	TiXmlDocument sysDoc;
	if (!sysDoc.LoadFile(path.c_str())) {
		std::cerr << "Failed to load config file: " << path << std::endl;
		return;
	}

	TiXmlElement* pRoot = sysDoc.FirstChildElement("Config");
	if (!pRoot) {
		std::cerr << "Invalid system config: missing <Config> root." << std::endl;
		return;
	}

	// LastUserName 节点  
	TiXmlElement* pUser = pRoot->FirstChildElement("LastUserName");
	if (pUser) {
		// 清空内容写入用户名  
		pUser->Clear();
		TiXmlText* textNode = new TiXmlText(m_lastUserName.c_str());
		pUser->LinkEndChild(textNode);
	}
	else {
		// 新增一个节点  
		TiXmlElement* newUser = new TiXmlElement("LastUserName");
		TiXmlText* textNode = new TiXmlText(m_lastUserName.c_str());
		newUser->LinkEndChild(textNode);
		pRoot->LinkEndChild(newUser);
	}

	// 参考臂螺距
	TiXmlElement* pRefScrewPitch = pRoot->FirstChildElement("refScrewPitch");
	if (pRefScrewPitch) {
		pRefScrewPitch->Clear();
		TiXmlText* textNode = new TiXmlText(std::to_string(m_refScrewPitch).c_str());
		pRefScrewPitch->LinkEndChild(textNode);
	}
	else {
		TiXmlElement* newRefScrewPitch = new TiXmlElement("refScrewPitch");
		TiXmlText* textNode = new TiXmlText(std::to_string(m_refScrewPitch).c_str());
		newRefScrewPitch->LinkEndChild(textNode);
		pRoot->LinkEndChild(newRefScrewPitch);
	}

	// 偏振器螺距
	TiXmlElement* pPolarizerAScrewPitch = pRoot->FirstChildElement("polarizerAScrewPitch");
	if (pPolarizerAScrewPitch) {
		pPolarizerAScrewPitch->Clear();
		TiXmlText* textNode = new TiXmlText(std::to_string(m_polarizerAScrewPitch).c_str());
		pPolarizerAScrewPitch->LinkEndChild(textNode);
	}
	else {
		TiXmlElement* newPolarizerAScrewPitch = new TiXmlElement("polarizerAScrewPitch");
		TiXmlText* textNode = new TiXmlText(std::to_string(m_polarizerAScrewPitch).c_str());
		newPolarizerAScrewPitch->LinkEndChild(textNode);
		pRoot->LinkEndChild(newPolarizerAScrewPitch);
	}

	// 参考臂步长
	TiXmlElement* pRefStepSize = pRoot->FirstChildElement("refStepSize");
	if (pRefStepSize) {
		pRefStepSize->Clear();
		TiXmlText* textNode = new TiXmlText(std::to_string(m_refStepSize).c_str());
		pRefStepSize->LinkEndChild(textNode);
	}
	else {
		TiXmlElement* newRefStepSize = new TiXmlElement("refStepSize");
		TiXmlText* textNode = new TiXmlText(std::to_string(m_refStepSize).c_str());
		newRefStepSize->LinkEndChild(textNode);
		pRoot->LinkEndChild(newRefStepSize);
	}

	TiXmlElement* pLastMigrationTime = pRoot->FirstChildElement("lastMigrationTime");
	if (pLastMigrationTime) {
		// 如果节点已存在，清空并更新内容
		pLastMigrationTime->Clear();
		TiXmlText* textNode = new TiXmlText(lastMigrationTime.c_str());
		pLastMigrationTime->LinkEndChild(textNode);
	}
	else {
		// 如果节点不存在，创建新节点
		TiXmlElement* newLastMigrationTime = new TiXmlElement("lastMigrationTime");
		TiXmlText* textNode = new TiXmlText(lastMigrationTime.c_str());
		newLastMigrationTime->LinkEndChild(textNode);
		pRoot->LinkEndChild(newLastMigrationTime);
	}

	// 保存文件  
	if (!sysDoc.SaveFile(path.c_str())) {
		std::cerr << "Failed to save system config to: " << path << std::endl;
	}
}

void CfgPara::SetDocItemData(std::string name, std::string value) {
	doc->SetChaildValue(name.c_str(), value.c_str());
}


void CfgPara::LoadDBInfo(std::string path)
{
	if (doc == nullptr)
	{
		doc = new TiXmlDocument();
	}

	if (path == "") {
		path = "../conf/MySqlInfo.xml";
	}
	if (!doc->LoadFile(path.c_str())) {
		std::cerr << "Failed to load config file: " << path << std::endl;
		return;
	}

	TiXmlElement* pRoot = doc->FirstChildElement("Config");
	if (!pRoot) {
		std::cerr << "No <Config> root found in XML." << std::endl;
		return;
	}
	TiXmlElement* pDB = pRoot->FirstChildElement("Database");
	if (!pDB) {
		std::cerr << "No <Database> element found in XML." << std::endl;
		return;
	}

	TiXmlElement* pHost = pDB->FirstChildElement("host");
	TiXmlElement* pPort = pDB->FirstChildElement("port");
	TiXmlElement* pDbName = pDB->FirstChildElement("dbName");
	TiXmlElement* pUser = pDB->FirstChildElement("user");
	TiXmlElement* pPwd = pDB->FirstChildElement("password");

	if (pHost && pHost->GetText()) dbConfig.host = pHost->GetText();
	if (pPort && pPort->GetText()) dbConfig.port = std::stoi(pPort->GetText());
	if (pDbName && pDbName->GetText()) dbConfig.dbName = pDbName->GetText();
	if (pUser && pUser->GetText()) dbConfig.user = pUser->GetText();
	if (pPwd && pPwd->GetText()) dbConfig.password = pPwd->GetText();
}

void CfgPara::loadScanDepthConfig(const std::string& configKey, int& cameraEndPixel, int& endPixel)
{
	// 根据configKey确定模式索引
	int modeIndex = -1;
	if (configKey == "3") {
		modeIndex = 0;  // 3mm mode
	}
	else if (configKey == "6") {
		modeIndex = 1;  // 6mm mode
	}
	else if (configKey == "12") {
		modeIndex = 2;  // 12mm mode
	}
	else {
		// 默认使用第一个模式
		modeIndex = 0;
	}

	// 直接从数组中读取对应深度的像素参数
	if (modeIndex >= 0 && modeIndex < MAX_CFG_MODE) {
		cameraEndPixel = aiCameraEndPixel[modeIndex];
		endPixel = aiEndPixel[modeIndex];
	}
}

void CfgPara::updateLastMigrationTime() {
	std::time_t now = std::time(nullptr);
	std::tm tm;
	localtime_s(&tm, &now);

	std::ostringstream oss;
	oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
	lastMigrationTime = oss.str();

	// 自动保存到配置文件
	SaveSystemConfigToFile("");
}

bool CfgPara::needScheduledMigration() const {
	if (!enableAutoMigration || autoMigrationDays <= 0) {
		return false;
	}

	if (lastMigrationTime.empty()) {
		return true; // 如果从未迁移过，认为需要迁移
	}

	// 这里需要解析 lastMigrationTime 字符串并计算时间差
	// 具体实现取决于您的时间处理偏好
	// 可以使用 std::chrono 或其他时间库

	return false; // 简化实现，实际需要计算时间差
}

void CfgPara::setStartEndPixels(double start, double end)
{
	// 范围保护
	int s = static_cast<int>(start + 0.5);
	int e = static_cast<int>(end + 0.5);
	// 先确保顺序
	if (s > e) { int tmp = s; s = e; e = tmp; }
	// 范围裁剪
	if (cameraEndPixel > 0)
	{
		if (s < 0) s = 0;
		if (s > cameraEndPixel) s = cameraEndPixel;
		if (e < 0) e = 0;
		if (e > cameraEndPixel) e = cameraEndPixel;
	}
	startPixel = s;
	endPixel = e;
	m_cfgIsChange = 1;
}

void CfgPara::apply3mmCrop(double start, double end)
{
    int s = static_cast<int>(start + 0.5);
    int e = static_cast<int>(end + 0.5);

    // 约束：start >= 1，end <= 2048，且 start < end，否则不生效
    if (s < 1 || e > 2048 || s >= e) {
        return;
    }

    // 仅调整当前使用的 start/end，不改动配置数组
    startPixel = s;
    endPixel = e;
    m_cfgIsChange = 1;
}

void CfgPara::LoadModoeCfg(int index)
{
	ModeIndex = index;
	grayLevel = aiGrayLevel[index];
	//contrastA = aiContrastA[index];
	//contrastB = aiContrastB[index];

	// 加载对应深度的像素参数
	startPixel = aiStartPixel[index];
	endPixel = aiEndPixel[index];
	cameraStartPixel = aiCameraStartPixel[index];
	cameraEndPixel = aiCameraEndPixel[index];

	dispA2 = adDispA2[index];
	dispA3 = adDispA3[index];
	m_cfgIsChange = 1;
	
}
void CfgPara::saveModeCfg()
{
	aiGrayLevel[ModeIndex] = grayLevel;
	//aiContrastA[ModeIndex] = contrastA;
	//aiContrastB[ModeIndex] = contrastB;

	// 保存对应深度的像素参数
	aiStartPixel[ModeIndex] = startPixel;
	aiEndPixel[ModeIndex] = endPixel;
	aiCameraStartPixel[ModeIndex] = cameraStartPixel;
	aiCameraEndPixel[ModeIndex] = cameraEndPixel;

	adDispA2[ModeIndex] = dispA2;
	adDispA3[ModeIndex] = dispA3;
}

void CfgPara::mangSelfMem()
{
	HANDLE hMapping = nullptr;
	LPVOID pBase = nullptr;
	// 创建一个支持 192GB 的内存映射对象（使用分页文件）
	//hMapping = CreateFileMapping(
	//	INVALID_HANDLE_VALUE,   // 使用分页文件（pagefile-backed）
	//	nullptr,
	//	PAGE_READWRITE,         // 可读写
	//	(DWORD)(TOTAL_SIZE >> 32), // High DWORD of size
	//	(DWORD)(TOTAL_SIZE & 0xFFFFFFFF), // Low DWORD
	//	nullptr                 // 匿名映射
	//);
	//if (hMapping != nullptr)
	//{
	//	// 映射整个视图到进程地址空间
	//	pBase = MapViewOfFile(
	//		hMapping,
	//		FILE_MAP_ALL_ACCESS,
	//		0, 0,
	//		0  // 映射全部大小
	//	);

	//	// 此时 pBase 指向一块 192GB 的虚拟内存起始地址
	//	m_pSelfMem = new (pBase) SelfMem(); // 在起始位置构造 SelfMem 对象


	//	//初始化结构体字段
	//	m_pSelfMem->NumPixel = 16;
	//	m_pSelfMem->Ascan = 1024;
	//	m_pSelfMem->Bscan = 512;
	//	m_pSelfMem->repeat = 1;
	//	m_pSelfMem->imageW = 1024;
	//	m_pSelfMem->imageH = 512;

	//	// 设置指针指向预留区域
	//	m_pSelfMem->rawAddr = static_cast<char*>(pBase) + RAW_DATA_OFFSET;
	//	m_pSelfMem->imageAddr = static_cast<char*>(pBase) + IMAGE_DATA_OFFSET;

	//}

	pBase = VirtualAlloc(NULL, TOTAL_SIZE,
		MEM_RESERVE | MEM_COMMIT,
		PAGE_READWRITE);

	if (pBase != nullptr)
	{


		// 此时 pBase 指向一块 192GB 的虚拟内存起始地址
		m_pSelfMem = new (pBase) SelfMem(); // 在起始位置构造 SelfMem 对象


		//初始化结构体字段
		m_pSelfMem->NumPixel = 16;
		m_pSelfMem->Ascan = 1024;
		m_pSelfMem->Bscan = 512;
		m_pSelfMem->repeat = 1;
		m_pSelfMem->imageW = 1024;
		m_pSelfMem->imageH = 512;

		// 设置指针指向预留区域
		m_pSelfMem->rawAddr = static_cast<char*>(pBase) + RAW_DATA_OFFSET;
		m_pSelfMem->imageAddr = static_cast<char*>(pBase) + IMAGE_DATA_OFFSET;

	}
}