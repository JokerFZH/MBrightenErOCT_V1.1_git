#pragma once

#include <string>
#include <fstream>
// params for Digital to Analog Converter (Dac) Calibration
class DacCalibration
{
	//friend class NIDacCard;
	friend class AwgTrig;
public:
    float m_fXMaxV; // x max voltage
    float m_fYMaxV; // y max voltage
    float m_fXScaleVM; // [v/mm]
    float m_fYScaleVM; // [v/mm]
    

    
    bool m_bExterClked; // Externally Clocked, reserved param, not used
    unsigned long m_ulTrajGenRate; //[points/sec], defined in code
	
	char m_sXChanName[64]; // x channel name
	char m_sYChanName[64]; // y channel name
	char m_sSwitchChanName[64]; //  switch channel name, for trigger
	char m_sExterClkChanName[64]; // External Clock Channel Name, reserved param, not used

public:
	DacCalibration() {};
    DacCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM,
                        std::string sXChanName, std::string sYChanName, std::string sSwitchChanName,
                        bool bExterClked, std::string sExterClkChanName, unsigned long ulTrajGenRate)
    {
        setDacCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM,
                        sXChanName, sYChanName, sSwitchChanName,
                        bExterClked, sExterClkChanName, ulTrajGenRate);
    }
	~DacCalibration(void)
	{
	}
	void setDacCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM,
                        std::string sXChanName, std::string sYChanName, std::string sSwitchChanName,
                        bool bExterClked, std::string sExterClkChanName, unsigned long ulTrajGenRate)
    {
		//debug @Tao 09/29/16 
		/*std::ofstream logfile("Dac-calibration.txt",std::ofstream::app);
		logfile<<"-----------------------Dac-calibration--------------------"<<std::endl;
		logfile<<"fXMaxV:	"<<fXMaxV<<std::endl;
		logfile<<"fYMaxV:	"<<fYMaxV<<std::endl;
		logfile<<"fXScaleVM:	"<<fXScaleVM<<std::endl;
		logfile<<"fYScaleVM:	"<<fYScaleVM<<std::endl;
		logfile<<"sXChanName:	"<<sXChanName<<std::endl;
		logfile<<"sYChanName:	"<<sYChanName<<std::endl;
		logfile<<"sSwitchChanName:	"<<sSwitchChanName<<std::endl;
		logfile<<"bExterClked:	"<<bExterClked<<std::endl;
		logfile<<"sExterClkChanName:	"<<sExterClkChanName<<std::endl;
		logfile<<"ulTrajGenRate:	"<<ulTrajGenRate<<std::endl;
		logfile.close();*/


        m_fXMaxV = fXMaxV;
        m_fYMaxV = fYMaxV;
        m_fXScaleVM = fXScaleVM;
        m_fYScaleVM = fYScaleVM;
		m_bExterClked = bExterClked;
		m_ulTrajGenRate = ulTrajGenRate;

		strcpy_s(m_sXChanName, sXChanName.c_str());
		strcpy_s(m_sYChanName, sYChanName.c_str());
		strcpy_s(m_sSwitchChanName, sSwitchChanName.c_str());
		strcpy_s(m_sExterClkChanName, sExterClkChanName.c_str());
    }

	DacCalibration& DacCalibration::operator=(const DacCalibration &a)
	{
		if (this == &a) {
			return *this;
		}
		else {
			m_fXMaxV = a.m_fXMaxV; // x max voltage
			m_fYMaxV = a.m_fYMaxV; // y max voltage
			m_fXScaleVM = a.m_fXScaleVM; // [v/mm]
			m_fYScaleVM = a.m_fYScaleVM; // [v/mm]

			m_bExterClked = a.m_bExterClked; // Externally Clocked, reserved param, not used
			m_ulTrajGenRate = a.m_ulTrajGenRate; //[points/sec], defined in code

			strcpy_s(m_sXChanName, a.m_sXChanName);
			strcpy_s(m_sYChanName, a.m_sYChanName);
			strcpy_s(m_sSwitchChanName, a.m_sSwitchChanName);
			strcpy_s(m_sExterClkChanName, a.m_sExterClkChanName);
			return *this;
		}
		

	}
};

