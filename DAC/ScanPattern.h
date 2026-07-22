#pragma once

#include "common.h"

// params for scan pattern on the main page
class ScanPattern
{
	friend class TrajectoryGenerator;
public:
	float m_fXRangeV;
	float m_fYRangeV;
	float m_fXOffsetV;
	float m_fYOffsetV;
	float m_fAngle = 0.0;

	uInt_32 m_uiNumPixel;
	uInt_32 m_uiNumAscan;
	uInt_32 m_uiNumBscan;
	uInt_32 m_uiNumBcgrFrame; // background frames, reserved param, not used
	uInt_32 m_uiNumBscanRepeat;

	uInt_32 m_uiNumBscanAvgRepeat;
	float   m_fExposureTime;



	//cslong 圆及螺旋扫描 Circle scan & Spiral scan
	uInt_32  m_uiAc;// Ascan
	uInt_32  m_uiBc;//Bscan 
	uInt_32  m_uiNs;//Spiral circle number
	float  m_fRi;//Inner Circle Radius
	float  m_fRo;//Outer Circle Radius
	float  m_fXc;//X of center
	float  m_fYc;//Y of center
	float  m_fPc; //0~2*pi
	float  m_fR;// scatter scanning   R
	int  m_logFlag;
	int   m_iXDir=1; //X 运动方向+1正向，-1负向
	int   m_iYDir=1; //Y+1正向，-1负向
public:
	ScanPattern() {};

	//ScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV,
	//            uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime)
	//{
	//    setScanPattern(fXRangeV, fYRangeV, fXOffsetV, fYOffsetV,
	//            uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime);
	//}

	~ScanPattern() {};
	void setScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV,
		uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime)
	{
		m_fXRangeV = fXRangeV;
		m_fYRangeV = fYRangeV;
		m_fXOffsetV = fXOffsetV;
		m_fYOffsetV = fYOffsetV;

		m_uiNumPixel = uiNumPixel;
		m_uiNumAscan = uiNumAscan;
		m_uiNumBscan = uiNumBscan;
		m_uiNumBcgrFrame = uiNumBcgrFrame;
		m_uiNumBscanRepeat = uiNumBscanRepeat;

		m_uiNumBscanAvgRepeat = uiNumBscanAvgRepeat;

		m_fExposureTime = fExposureTime;
	}

	void setCircleScanPattern(uInt_32  uiAc, uInt_32  uiBc, float fRi, float fRo, float fXc, float fYc, float fPc, uInt_32 uiNs, float fR)
	{
		m_uiAc = uiAc;// Ascan
		m_uiBc = uiBc;//Bscan 
		m_fRi = fRi;//Inner Circle Radius
		m_fRo = fRo;//Outer Circle Radius
		m_fXc = fXc;//X of center
		m_fYc = fYc;//Y of center
		m_fPc = fPc; //0~2*pi

		m_uiNs = uiNs;//Spiral circle number
		m_fR = fR;
	}

	void setOffsetV(float fXOffsetV, float fYOffsetV)
	{
		m_fXOffsetV = fXOffsetV;
		m_fYOffsetV = fYOffsetV;
	}

	void setAngle(float angle)
	{
		m_fAngle = angle;
	}
	//m_iXDir; //X 运动方向+正向，-负向
	// m_iYDir; //Y+正向，-负向
	void setDir(int XDir, int YDir)
	{
		m_iXDir = XDir;
		m_iYDir = YDir;
	}

	bool operator==(const ScanPattern & obj)
	{
#define CMP(DATA) (this->DATA != obj.DATA)
		if (CMP(m_fXRangeV)
			|| CMP(m_fYRangeV)
			|| CMP(m_fXOffsetV)
			|| CMP(m_fYOffsetV)
			|| CMP(m_uiNumPixel)
			|| CMP(m_uiNumAscan)
			|| CMP(m_uiNumBscan)
			|| CMP(m_uiNumBcgrFrame)
			|| CMP(m_uiNumBscanRepeat)
			|| CMP(m_uiNumBscanAvgRepeat)
			|| CMP(m_fExposureTime)
			|| CMP(m_uiAc)
			|| CMP(m_uiBc)
			|| CMP(m_uiNs)
			|| CMP(m_fRi)
			|| CMP(m_fRo)
			|| CMP(m_fXc)
			|| CMP(m_fYc)
			|| CMP(m_fPc)
			|| CMP(m_fR)
			|| CMP(m_logFlag)
			|| CMP(m_iXDir)
            || CMP(m_iYDir)
			|| CMP(m_fAngle)
			)
		{
			return false;
		}

		return true;
	}
};
