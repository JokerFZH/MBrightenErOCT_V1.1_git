//*******************************************************
// this file is easy to understand
//*******************************************************

#include "TrajectoryApi.h"
//#include "DAC_logger.h"
#include "TrajectoryGeneratorCircle.h"
#include "TrajectoryGeneratorScatter.h"

TrajectoryApi::TrajectoryApi(void)
{
	m_pScanPatt = new ScanPattern();
	m_pTrajCali = new TrajectoryCalibration();

	m_pTrajGenor = NULL;

#ifdef SDOCT
	m_pTrajGenor = new TrajectoryGenerator();
	m_pTrajGenorCircle = new TrajectoryGeneratorCircle();
	m_pTrajGenorScatter = new TrajectoryGeneratorScatter();
#endif


}


TrajectoryApi::~TrajectoryApi(void)
{
	delete m_pScanPatt;
	m_pScanPatt = NULL;

	delete m_pTrajCali;
	m_pTrajCali = NULL;

	delete m_pTrajGenor;
	m_pTrajGenor = NULL;

}

void TrajectoryApi::initTrajGener()
{
	m_pTrajGenor->setTrajectoryGenerator(m_pTrajCali, m_pScanPatt);
}

void TrajectoryApi::setTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM,
                                uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV)
{
	m_pTrajCali->setTrajectoryCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM,
                                        uiUpdateRate, fWaveEffi, sPhyChannel, fExposureTime, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fFundusXOffsetV, fFundusYOffsetV);
}
    
void TrajectoryApi::setScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV,
                    uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime)
{
	 m_pScanPatt->setScanPattern(fXRangeV, fYRangeV, fXOffsetV, fYOffsetV,
                                    uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime);
}
    
void TrajectoryApi::setCircleScanPattern(uInt_32  uiAc, uInt_32  uiBc, float fRi, float fRo, float fXc, float fYc, float fPc, uInt_32 uiNs, float fR)
{
	m_pScanPatt->setCircleScanPattern(uiAc, uiBc, fRi, fRo, fXc, fYc, fPc,uiNs,fR);
}

void TrajectoryApi::setAngle(float angle)
{
	m_pScanPatt->setAngle(angle);
}

void TrajectoryApi::setOffsetV(float fXOffsetV, float fYOffsetV)
{
	m_pScanPatt->setOffsetV(fXOffsetV, fYOffsetV);
}
void TrajectoryApi::SetDir(int XDir,int YDir)
{
	m_pScanPatt->setDir(XDir,YDir);
}
void TrajectoryApi::SaveFlag(int logFlag)
{
	m_pTrajCali->m_logFlag = logFlag;
	m_pScanPatt->m_logFlag = logFlag;
}
void TrajectoryApi::setBackFlyStep(float data)
{
	m_pTrajCali->m_fBackFly = data;
}

ScanPattern* TrajectoryApi::getScanPattern()
{
	return m_pScanPatt; 
}

Trajectory* TrajectoryApi::getAcquireTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initAcquireTraj();
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}
Trajectory* TrajectoryApi::getAcquireEnfaceTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initAcquireEnfaceTraj();
	}
	catch (std::exception& ex)
	{
		throw std::invalid_argument(std::string("TrajectoryApi getting acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

Trajectory* TrajectoryApi::getGridAcquireTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initGridAcquireTraj();
	}
	catch (std::exception& ex)
	{
		throw std::invalid_argument(std::string("TrajectoryApi getting acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

Trajectory* TrajectoryApi::getBothPreviewTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initPreviewTraj();
	}
	catch (std::exception &ex)
	{
		throw std::invalid_argument(std::string("TrajectoryApi getting both preview trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}
    
Trajectory* TrajectoryApi::getPreviewTraj(int previewType)
{
	// previewType: 0 for xz preview, 1 for yz preview
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initPreviewTraj(previewType);
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting preview trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

/*
Trajectory* TrajectoryApi::getPreviewTraj_Repeated(int previewType)
{
	// previewType: 0 for xz preview, 1 for yz preview
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initPreviewTraj_Repeated(previewType);
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting preview trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}
*/

Trajectory* TrajectoryApi::getFundusViewTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initFundusViewTraj();
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting fundus trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

Trajectory* TrajectoryApi::getBackgroundTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initBackgoundTraj();
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting background trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

//add by Tao 
Trajectory* TrajectoryApi::getCrossAcquireTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initCrossAcquireTraj();
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting cross acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

//add by Tao
Trajectory* TrajectoryApi::getSingleAcquireTraj()
{
	Trajectory* traj = NULL;
	try
	{
		initTrajGener();
		traj = m_pTrajGenor->initSingleAcquireTraj();
	} catch (std::exception &ex)
	{
		throw std::invalid_argument( std::string("TrajectoryApi getting single acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

//cslong 
Trajectory* TrajectoryApi::getCircleTraj(int type)
{
	Trajectory* traj = NULL;
	try
	{
		m_pTrajGenorCircle->setTrajectoryGenerator(m_pTrajCali, m_pScanPatt);
		traj = m_pTrajGenorCircle->initTraj(type);
	}
	catch (std::exception &ex)
	{
		throw std::invalid_argument(std::string("TrajectoryApi getting single acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}


Trajectory* TrajectoryApi::getScatterTraj()
{
	Trajectory* traj = NULL;
	try
	{
		m_pTrajGenorScatter->setTrajectoryGenerator(m_pTrajCali, m_pScanPatt);
		traj = m_pTrajGenorScatter->initTraj(0);
	}
	catch (std::exception& ex)
	{
		throw std::invalid_argument(std::string("TrajectoryApi getting single acquire trajectory Error  **  ") + std::string(ex.what()));
	}
	return traj;
}

TrajectoryCalibration* TrajectoryApi::getTrajCali() {
	return m_pTrajCali;
};