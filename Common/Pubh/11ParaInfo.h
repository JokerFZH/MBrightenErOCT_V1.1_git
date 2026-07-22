#pragma once
#include "math.h"
struct EoctDocParaInfo
{
    int Length;//扫描总长度   mm
    int ALine;//扫描一圈的像素
    int Frame;//扫描的帧数
    double Exposure;//报告时间 s
    int PackageSize;//对应相机的Line Number
    int LineSpeed;
    int RotationSpeend;
    bool operator ==(EoctDocParaInfo p)
    {
        if (this->Length != p.Length) return false;
        if (this->ALine != p.ALine) return false;
        if (this->Frame != p.Frame) return false;
        if (abs((long)((this->Exposure - p.Exposure)*10000000)) >0) return false;
        if (this->PackageSize != p.PackageSize) return false;
        if (this->LineSpeed != p.LineSpeed) return false;
        if (this->RotationSpeend != p.RotationSpeend) return false;
        return true;
    }
};

//
//const long PackageSize = 64000;
////一个连续拍图可以获取到的图片张数
//int GetOneFramePicNum(int PicWidth)
//{
//    int line = PackageSize / PicWidth;
//    return line;
//}
//
////相机一次性拍图的Line num
//int GetCameraLineNum(int PicWidth)
//{
//    int LineNum = GetOneFramePicNum(PicWidth)* PicWidth;
//    return LineNum;
//}
//
////需要触发的拍图个数
//int GetTriggrNum(int PicWidth,int PicHeight)
//{
//    int OneHeightNum = GetOneFramePicNum(PicWidth);
//
//    int one = PicHeight / OneHeightNum;
//    int two = PicHeight % OneHeightNum;
//    if (two != 0)
//    { 
//        one++;
//    }
//}
//
//
//int GetLastFramePicNum(int PicWidth, int PicHeight)
//{
//    int OneHeightNum = GetOneFramePicNum(PicWidth);
//    int two = PicHeight % OneHeightNum;
//    return two;
//}
