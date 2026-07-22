#include "../Pubh/SettingInfo.h"
#include <sstream>
#include <vector>
#include <algorithm>
#include <string>
#include "../Pubh/tinyxml.h"

void SettingInfo::LoadData(std::string path )
{
    if (doc == nullptr)
    {
        doc = new TiXmlDocument();
    }
    if (path == "")
    {
        doc->LoadFile("../conf/Robot_params_default.xml");
    }
    else
    {
        doc->LoadFile(path.c_str());
    }
    // 布尔类型
    IsFaceRemap = doc->GetNodeChildValueBool("Config/DetailCfg/IsFaceRemap");
    IsEyeMatch = doc->GetNodeChildValueBool("Config/DetailCfg/IsEyeMatch");
    IsPupilRemap = doc->GetNodeChildValueBool("Config/DetailCfg/IsPupilRemap");
    IsPupilMatch = doc->GetNodeChildValueBool("Config/DetailCfg/IsPupilMatch");
    IsRunPrecise = doc->GetNodeChildValueBool("Config/DetailCfg/IsRunPrecise");
    startconscapture = doc->GetNodeChildValueBool("Config/DetailCfg/startconscapture");
    IsConnPos = doc->GetNodeChildValueBool("Config/DetailCfg/IsConnPos");
    IsLefeEyeCheck = doc->GetNodeChildValueBool("Config/DetailCfg/IsLefeEyeCheck");

    // 整数类型
    /*MCamreaExposureTime= doc->GetNodeChildValueInt("Config/DetailCfg/CamreaMExposureTime");
    ElseExposuretime = doc->GetNodeChildValueInt("Config/DetailCfg/CamreaBinocularExposureTime");*/
    CamreaLExposureTime = doc->GetNodeChildValueInt("Config/DetailCfg/CamreaLExposureTime");
    CamreaRExposureTime = doc->GetNodeChildValueInt("Config/DetailCfg/CamreaRExposureTime");
    CamreaMExposureTime = doc->GetNodeChildValueInt("Config/DetailCfg/CamreaMExposureTime");
    EndPosNum = doc->GetNodeChildValueInt("Config/DetailCfg/EndPosNum");
    LightXrange = doc->GetNodeChildValueInt("Config/DetailCfg/LightXrange");
    LightYrange = doc->GetNodeChildValueInt("Config/DetailCfg/LightYrange");
    SampleIndex = doc->GetNodeChildValueInt("Config/DetailCfg/SampleIndex");

    // 双精度浮点类型
    dZPupil = doc->GetNodeChildValueDouble("Config/DetailCfg/dZPupil");
    PupilPixelSize = doc->GetNodeChildValueDouble("Config/DetailCfg/PupilPixelSize");
    PixelOffset_x = doc->GetNodeChildValueDouble("Config/DetailCfg/PixelOffset_x");
    PixelOffset_y = doc->GetNodeChildValueDouble("Config/DetailCfg/PixelOffset_y");
    X_c_o = doc->GetNodeChildValueDouble("Config/DetailCfg/X_c_o");
    Y_c_o = doc->GetNodeChildValueDouble("Config/DetailCfg/Y_c_o");
    Z_c_o = doc->GetNodeChildValueDouble("Config/DetailCfg/Z_c_o");
    Z_c_o_orig = doc->GetNodeChildValueDouble("Config/DetailCfg/Z_c_o_orig");
    Z_c_o_corrected = doc->GetNodeChildValueDouble("Config/DetailCfg/Z_c_o_corrected");
    Z_c_o_min = doc->GetNodeChildValueDouble("Config/DetailCfg/Z_c_o_min");
    Z_c_o_max = doc->GetNodeChildValueDouble("Config/DetailCfg/Z_c_o_max");
    X_t_o = doc->GetNodeChildValueDouble("Config/DetailCfg/X_t_o");
    Y_t_o = doc->GetNodeChildValueDouble("Config/DetailCfg/Y_t_o");
    Z_t_o = doc->GetNodeChildValueDouble("Config/DetailCfg/Z_t_o");
    angleLeftCamera = doc->GetNodeChildValueDouble("Config/DetailCfg/angleLeftCamera",29);
    LightPixel = doc->GetNodeChildValueDouble("Config/DetailCfg/LightPixel");
    MinXY = doc->GetNodeChildValueDouble("Config/DetailCfg/MinXY");
    MinZ = doc->GetNodeChildValueDouble("Config/DetailCfg/MinZ");
    MinR = doc->GetNodeChildValueDouble("Config/DetailCfg/MinR");
    MinR_Light = doc->GetNodeChildValueDouble("Config/DetailCfg/MinR_Light");
    imgAheadTime = doc->GetNodeChildValueDouble("Config/DetailCfg/imgAheadTime");


    // Double 数组类型
    GetDoubleArray(InitPosJData, "Config/DetailCfg/InitPosJData");
    GetDoubleArray(InitPosData, "Config/DetailCfg/InitPosData");
    GetDoubleArray(InitPosData_Tcp, "Config/DetailCfg/InitPosData_Tcp");
    GetDoubleArray(InitPosDataSeat, "Config/DetailCfg/InitPosDataSeat");
    GetDoubleArray(InitPosDataMove, "Config/DetailCfg/InitPosDataMove");
    GetDoubleArray(InitPosDataStand, "Config/DetailCfg/InitPosDataStand");
    GetDoubleArray(InitPosDataLieHalf, "Config/DetailCfg/InitPosDataLieHalf");
    GetDoubleArray(InitPosDataLieFlat, "Config/DetailCfg/InitPosDataLieFlat");
    GetDoubleArray(InitPosDataReversal, "Config/DetailCfg/InitPosDataReversal");

    GetDoubleArray(requiredAngle_pupil, "Config/DetailCfg/requiredAngle_pupil");
    GetDoubleArray(requiredAngle_face, "Config/DetailCfg/requiredAngle_face");
    // 其他类型

    eye_R = doc->GetNodeChildValueDouble("Config/DetailCfg/eye_R");
    gaze_X = doc->GetNodeChildValueDouble("Config/DetailCfg/gaze_X");
    gaze_Y = doc->GetNodeChildValueDouble("Config/DetailCfg/gaze_Y");

    // 字符串类型
    SampleCode = doc->GetNodeChildValue("Config/DetailCfg/SampleCode");

    // 位标志类型
    debugFlag = doc->GetNodeChildValueLL("Config/DetailCfg/debugFlag");
    FlowCtrlFlag = doc->GetNodeChildValueLL("Config/DetailCfg/FlowCtrlFlag");
    CaptureCons = doc->GetNodeChildValueLL("Config/DetailCfg/CaptureCons");

    VelocityNormal = doc->GetNodeChildValueDouble("Config/DetailCfg/VelocityNormal");
    AccNormal = doc->GetNodeChildValueDouble("Config/DetailCfg/AccNormal");
    VelocityPrecise = doc->GetNodeChildValueDouble("Config/DetailCfg/VelocityPrecise");
    AccPrecise = doc->GetNodeChildValueDouble("Config/DetailCfg/AccPrecise");
    AngleVelocityPrecise = doc->GetNodeChildValueDouble("Config/DetailCfg/AngleVelocityPrecise");
    AngleAccPrecise = doc->GetNodeChildValueDouble("Config/DetailCfg/AngleAccPrecise");
    // 机器人奇异点监控阈值
    WristJ5Threshold = doc->GetNodeChildValueDouble("Config/DetailCfg/WristJ5Threshold");
    ShoulderSinThreshold = doc->GetNodeChildValueDouble("Config/DetailCfg/ShoulderSinThreshold");
    ShoulderVelocityThreshold = doc->GetNodeChildValueDouble("Config/DetailCfg/ShoulderVelocityThreshold");
    ElbowJ3Threshold = doc->GetNodeChildValueDouble("Config/DetailCfg/ElbowJ3Threshold");
    VelocityHistorySize = doc->GetNodeChildValueInt("Config/DetailCfg/VelocityHistorySize");
    CollisionJ5Min = doc->GetNodeChildValueDouble("Config/DetailCfg/CollisionJ5Min");
    CollisionJ5Max = doc->GetNodeChildValueDouble("Config/DetailCfg/CollisionJ5Max");
}

void SettingInfo::SaveDocDataToFile(std::string path)
{
    SetDocItemData("Config/DetailCfg/VelocityNormal", std::to_string(VelocityNormal));
    SetDocItemData("Config/DetailCfg/AccNormal", std::to_string(AccNormal));
    SetDocItemData("Config/DetailCfg/VelocityPrecise", std::to_string(VelocityPrecise));
    SetDocItemData("Config/DetailCfg/AccPrecise", std::to_string(AccPrecise));
    SetDocItemData("Config/DetailCfg/AngleVelocityPrecise", std::to_string(AngleVelocityPrecise));
    SetDocItemData("Config/DetailCfg/AngleAccPrecise", std::to_string(AngleAccPrecise));

    SetDocItemData("Config/DetailCfg/MinXY", std::to_string(MinXY));
    SetDocItemData("Config/DetailCfg/MinZ", std::to_string(MinZ));
    SetDocItemData("Config/DetailCfg/MinR", std::to_string(MinR));


    SetDocItemData("Config/DetailCfg/IsFaceRemap", std::to_string(IsFaceRemap));
    SetDocItemData("Config/DetailCfg/IsEyeMatch", std::to_string(IsEyeMatch));
    SetDocItemData("Config/DetailCfg/IsPupilMatch", std::to_string(IsPupilMatch));
    SetDocItemData("Config/DetailCfg/IsPupilRemap", std::to_string(IsPupilRemap));
    SetDocItemData("Config/DetailCfg/PixelOffset_x", std::to_string(PixelOffset_x));
    SetDocItemData("Config/DetailCfg/PixelOffset_y", std::to_string(PixelOffset_y));
   // SetDocItemData("Config/DetailCfg/FlowCtrlFlag", std::to_string(FlowCtrlFlag));

    SetDocItemData("Config/DetailCfg/X_c_o", std::to_string(X_c_o));
    SetDocItemData("Config/DetailCfg/Y_c_o", std::to_string(Y_c_o));
    SetDocItemData("Config/DetailCfg/Z_c_o", std::to_string(Z_c_o));
    SetDocItemData("Config/DetailCfg/Z_c_o_orig", std::to_string(Z_c_o));


    //SetDocItemData("Config/DetailCfg/CamreaBinocularExposureTime", std::to_string(ElseExposuretime));
    //SetDocItemData("Config/DetailCfg/CamreaMExposureTime", std::to_string(MCamreaExposureTime));
    SetDocItemData("Config/DetailCfg/CamreaLExposureTime", std::to_string(CamreaLExposureTime));
    SetDocItemData("Config/DetailCfg/CamreaRExposureTime", std::to_string(CamreaRExposureTime));
    SetDocItemData("Config/DetailCfg/CamreaMExposureTime", std::to_string(CamreaMExposureTime));
    if (path == "")
    {
        doc->SaveFile("../conf/Robot_params_default.xml");
    }
    else
    {
        doc->SaveFile(path.c_str());
    }
}

void SettingInfo::SetDocItemData(std::string name, std::string value)
{
    doc->SetChaildValue(name.c_str(), value.c_str());
}

void SettingInfo::GetDoubleArray(double arr[6], std::string str) {

    std::string docStr = doc->GetNodeChildValue(str.c_str());
    std::stringstream ss(docStr);
    std::string token;
    int i = 0;
    while (std::getline(ss, token, ',')) {
        arr[i] = std::stod(token);
        i++;
    }
}
