#include "iAwgTrig.h"

typedef unsigned long       uInt32;

void iAwgTrig::setAwgCard(DacCalibration& pDacCali, int iWorkingModel)
{
	m_pDacCali = pDacCali;
	this->setAwgCalib();
}

void iAwgTrig::setAwgCalib(int boardNum, int lowChan, int highChan, int Gain, int Rate)
{
	this->boardNum = boardNum;
	this->lowChan = lowChan;
	this->highChan = highChan;
	this->Gain = Gain;
	this->Rate = m_pDacCali.m_ulTrajGenRate;
}


void iAwgTrig::normalizeToRange(std::vector<double>& vec, double range)
{
	double max = *max_element(vec.begin(), vec.end());
	double min = *min_element(vec.begin(), vec.end());
	for (size_t i = 0; i < vec.size(); ++i)
	{
		if (max - min != 0)
		{
			vec[i] = ((vec[i] - min) / (max - min)) * 2 * range - range;
		}
	}
}

void iAwgTrig::Convert2AwgIput(std::vector< float64>& awg_input, const std::vector<double>& sqa,
	const std::vector<double>& swt, const std::vector<double>& swt1)
{
	for (size_t i = 0; i < sqa.size(); ++i)
	{
		this->awg_input.push_back(static_cast<float64>(sqa[i]));
		this->awg_input.push_back(static_cast<float64>(swt[i]));
		this->awg_input.push_back(static_cast<float64>(swt1[i]));
	}
}


bool iAwgTrig::createTraj(Trajectory* const traj, int iWorkingModel)
{
	//cslong 
	m_traj = traj;
	if ((m_logFlag & 0x10) != 0)
	{
		std::ofstream sqaout("sqa.txt", std::ofstream::out), xout("x.txt", std::ofstream::out), yout("y.txt", std::ofstream::out);
		for (size_t i = 0; i < m_traj->dacInputData.size(); i += 3)
		{
			if (i + 3 != m_traj->dacInputData.size())
			{
				sqaout << m_traj->dacInputData[i] << ",";// << std::flush;
				xout << m_traj->dacInputData[i + 1] << ",";// << std::flush;
				yout << m_traj->dacInputData[i + 2] << ",";// << std::flush;
			}
			else
			{
				sqaout << m_traj->dacInputData[i];// << std::endl;
				xout << m_traj->dacInputData[i + 1];// << std::endl;
				yout << m_traj->dacInputData[i + 2];// << std::endl;
			}
		}
		sqaout.close();
		xout.close();
		yout.close();
		std::ofstream point("point.txt", std::ofstream::out);
		int i = 0;
		for (std::deque<TrajectoryPoint_t>::iterator iter = m_traj->m_vTrajPoint.begin(); iter != m_traj->m_vTrajPoint.end(); ++iter) {
			if (iter->print) {
				point << i << "," << iter->x << "," << iter->y << "," << static_cast<int>(iter->type) << std::endl;
			}			
			++i;
		}
		point.close();
	}
	return true;
}

void iAwgTrig::Convert2AwgIput(int index, float sqa, float xvec, float yvec)
{
	this->awg_input.push_back((double)sqa);
	this->awg_input.push_back((double)xvec);
	this->awg_input.push_back((double)yvec);

	//this->awg_input[index * 3] = (sqa);
	//this->awg_input[index * 3 + 1] = (xvec);
	//this->awg_input[index * 3 + 2] = (yvec);

}

bool iAwgTrig::setTrajectory(Trajectory* const traj, int iWorkingModel)
{
	bool re = false;
	//bool re = initCard(traj->getTrajactoryLength());
	re = this->createTraj(traj, iWorkingModel);
	return re;

}
void iAwgTrig::SetLogFlag(int flag)
{
	m_logFlag = flag;
}
