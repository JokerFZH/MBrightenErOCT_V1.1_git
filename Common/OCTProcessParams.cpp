#include "./Pubh/OCTProcessParams.h"
#include "./pubh/tinyxml.h"
#include <iomanip>
const int MAX_CFG_MODE = 5;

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
void UpdateXmlDataValueArray1(TiXmlElement* parent, const std::string& elementName, const T* newValue, int len)
{

	std::ostringstream oss;
	for (size_t i = 0; i < len; ++i) {
		if (i > 0) {
			oss << ",";
		}
		oss << newValue[i];
	}
	UpdateXmlDataValue(parent, elementName, oss.str());
}


//OCTProcessParams* OCTProcessParams::GetInstance() {
//	static OCTProcessParams* g_instance = NULL;
//	if (g_instance == NULL)
//	{
//		g_instance = new OCTProcessParams();
//		g_instance->LoadDBInfo();
//	}
//	return g_instance;
//}
void OCTProcessParams::LoadDBInfo()
{
	if (doc == nullptr)
	{
		doc = new TiXmlDocument();
	}
	std::string	path = "../conf/OCT_process_params.xml";
	if (!doc->LoadFile(path.c_str())) {
		// 处理加载失败的情况
		return;
	}
	NumEV = doc->GetNodeChildValueInt("Config/DataProcess/NumEV/Data");
	do_img_reg = doc->GetNodeChildValueBool("Config/DataProcess/do_img_reg/Data");
	do_covariance_norm = doc->GetNodeChildValueBool("Config/DataProcess/do_covariance_norm/Data");
	cov_norm_coef = doc->GetNodeChildValueDouble("Config/DataProcess/cov_norm_coef/Data");
	mask_threshold = doc->GetNodeChildValueDouble("Config/DataProcess/mask_threshold/Data");

	oct_auto_range = doc->GetNodeChildValueBool("Config/DataProcess/oct_auto_range/Data");
	oct_clip_mode = doc->GetNodeChildValueInt("Config/DataProcess/oct_clip_mode/Data");
	oct_clip_min_prctile = doc->GetNodeChildValueDouble("Config/DataProcess/oct_clip_min_prctile/Data");
	oct_clip_max_prctile = doc->GetNodeChildValueDouble("Config/DataProcess/oct_clip_max_prctile/Data");
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/oct_clip_min_value/Data", oct_clip_min_value);
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/oct_clip_max_value/Data", oct_clip_max_value);

	omag_oct_auto_range = doc->GetNodeChildValueBool("Config/DataProcess/omag_oct_auto_range/Data");
	omag_octa_auto_range = doc->GetNodeChildValueBool("Config/DataProcess/omag_octa_auto_range/Data");
	omag_oct_clip_mode = doc->GetNodeChildValueInt("Config/DataProcess/omag_oct_clip_mode/Data");
	omag_octa_clip_mode = doc->GetNodeChildValueInt("Config/DataProcess/omag_octa_clip_mode/Data");
	omag_oct_clip_min_prctile = doc->GetNodeChildValueDouble("Config/DataProcess/omag_oct_clip_min_prctile/Data");
	omag_oct_clip_max_prctile = doc->GetNodeChildValueDouble("Config/DataProcess/omag_oct_clip_max_prctile/Data");
	omag_octa_clip_min_prctile = doc->GetNodeChildValueDouble("Config/DataProcess/omag_octa_clip_min_prctile/Data");
	omag_octa_clip_max_prctile = doc->GetNodeChildValueDouble("Config/DataProcess/omag_octa_clip_max_prctile/Data");

	doc->GetNodeChildValueDoubleArray("Config/DataProcess/omag_oct_clip_min_value/Data", omag_oct_clip_min_value);
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/omag_oct_clip_max_value/Data", omag_oct_clip_max_value);
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/omag_octa_clip_min_value/Data", omag_octa_clip_min_value);
	doc->GetNodeChildValueDoubleArray("Config/DataProcess/omag_octa_clip_max_value/Data", omag_octa_clip_max_value);
	doc->GetNodeChildValueIntArray("Config/DataProcess/use_mode_cfg/Data", use_mode_cfg);
}

void OCTProcessParams::SaveConfigToFile(std::string path)
{
	// 如果路径为空，使用默认路径  
	if (path.empty()) {
		path = "../conf/OCT_process_params.xml";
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

	TiXmlElement* pDataProcess = pRoot->FirstChildElement("DataProcess");
	if (pDataProcess) {
		UpdateXmlDataValue(pDataProcess, "NumEV", NumEV);
		UpdateXmlDataValue(pDataProcess, "do_img_reg", do_img_reg);
		UpdateXmlDataValue(pDataProcess, "do_covariance_norm", do_covariance_norm);
		UpdateXmlDataValue(pDataProcess, "cov_norm_coef", cov_norm_coef);
		UpdateXmlDataValue(pDataProcess, "mask_threshold", mask_threshold);

		UpdateXmlDataValue(pDataProcess, "oct_auto_range", oct_auto_range);
		UpdateXmlDataValue(pDataProcess, "oct_clip_mode", oct_clip_mode);
		UpdateXmlDataValue(pDataProcess, "oct_clip_min_prctile", oct_clip_min_prctile);
		UpdateXmlDataValue(pDataProcess, "oct_clip_max_prctile", oct_clip_max_prctile);
		UpdateXmlDataValueArray1(pDataProcess, "oct_clip_min_value", oct_clip_min_value, MAX_CFG_MODE);
		UpdateXmlDataValueArray1(pDataProcess, "oct_clip_max_value", oct_clip_max_value, MAX_CFG_MODE);

		UpdateXmlDataValue(pDataProcess, "omag_oct_auto_range", omag_oct_auto_range);
		UpdateXmlDataValue(pDataProcess, "omag_oct_clip_mode", omag_oct_clip_mode);
		UpdateXmlDataValue(pDataProcess, "omag_oct_clip_min_prctile", omag_oct_clip_min_prctile);
		UpdateXmlDataValue(pDataProcess, "omag_oct_clip_max_prctile", omag_oct_clip_max_prctile);
		UpdateXmlDataValueArray1(pDataProcess, "omag_oct_clip_min_value", omag_oct_clip_min_value, MAX_CFG_MODE);
		UpdateXmlDataValueArray1(pDataProcess, "omag_oct_clip_max_value", omag_oct_clip_max_value, MAX_CFG_MODE);

		UpdateXmlDataValue(pDataProcess, "omag_octa_auto_range", omag_octa_auto_range);
		UpdateXmlDataValue(pDataProcess, "omag_octa_clip_mode", omag_octa_clip_mode);
		UpdateXmlDataValue(pDataProcess, "omag_octa_clip_min_prctile", omag_octa_clip_min_prctile);
		UpdateXmlDataValue(pDataProcess, "omag_octa_clip_max_prctile", omag_octa_clip_max_prctile);
		UpdateXmlDataValueArray1(pDataProcess, "omag_octa_clip_min_value", omag_octa_clip_min_value, MAX_CFG_MODE);
		UpdateXmlDataValueArray1(pDataProcess, "omag_octa_clip_max_value", omag_octa_clip_max_value, MAX_CFG_MODE);
	}
	// 保存文件  
	if (!doc.SaveFile(path.c_str())) {
		std::cerr << "Failed to save config file: " << path << std::endl;
	}
}

void OCTProcessParams::SetClipValue(int mode, double minValue, double maxValue, bool isOCTA)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	if (mode < 0 || mode >= 5) return;

	if (isOCTA) {
		omag_oct_clip_min_value[mode] = minValue;   // OCTA -> omag_oct_
		omag_oct_clip_max_value[mode] = maxValue;
	}
	else {
		oct_clip_min_value[mode] = minValue;      // OCT -> oct_
		oct_clip_max_value[mode] = maxValue;
	}
}