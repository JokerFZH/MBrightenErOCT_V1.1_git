#include "iDataAcquisition.h"
#include "../Common/DataBuffer.h"
#include "DaqCalibration.h"
#include <fstream>

void iDataAcquisition::copyData(DataBuffer& pBuf) {
	bool   isSimTest = true;
	string strTestFile = "C:\\testData\\202211_3D_2.5x2.5_P0058.bin";
	pBuf.InitLen();
	ifstream is;
	if (isSimTest)
	{
		is.open(strTestFile, ios::in | ios::binary);
	}
	int totalFrame = m_pDaqCali->m_uiNumBscan * m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat;
	if (m_pDaqCali->m_uiTotalPackages != 0)
	{
		totalFrame = m_pDaqCali->m_uiTotalPackages;
	}
	long long iDataLen = m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels;
	uint16_t* ptr = pBuf.GetOriginalDataPoint();
	for (int i = 0; i < totalFrame; ++i)
	{
		if (m_AcquisitionMode == 3)
		{
			srand(clock());
			int num = rand() % 4; //保证测试的数据是privew 的4倍，保证浏览图像有变化
			is.seekg(iDataLen * 2 * num, ios::beg);
		}
		is.read(reinterpret_cast<char*>(&ptr[pBuf.GetFramesNum() * iDataLen]), iDataLen * 2);
		pBuf.AddFramesNum();
	}
	is.close();
    pBuf.Success(true);
} 