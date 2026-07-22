//***********************************************
// this file is used for debugging DAQ project
// to debug this project
//	1: DAQ->Proerties->General
//		Target Extension, change .dll to .exe
//		Configuration Type, change .dll to .exe
//	2: DAQ->Set as StartUp project
//	3: Remove UI project, Controller project and ControllerWrap project
//	3: Start Debugging
//	4: build error window, click "No" Button
//***********************************************

#include <iostream>
#include "common.h"
#include "DataAcquisitionApi.h"
#include "../Common//DataBuffer.h"

using namespace std;

uInt_32 uiNumPixel = 2048;
uInt_32 uiNumAscan = 100;
uInt_32 uiNumBscan = 100;
uInt_32 uiNumBscanRepeat = 1;
uInt_32 uiNumBscanAvgRepeat = 1;
float fExposureTime = 0.000050;
 uInt_32 uiPackageSize = uiNumAscan;
int main()
{
	printf("start\n");
	//size_t size = 4096*200*1800;
	size_t size = uiNumPixel*uiNumBscan*uiNumAscan;
	
	int go_on = 1;
	//DataBuffer* pBuf = new DataBuffer(uiNumPixel, uiNumAscan, uiNumBscan, 1);
	while(go_on)
	{
	DataAcquisitionApi* daqApi = new DataAcquisitionApi("ATS7371");
	/*DataAcquisitionApi* daqApi = new DataAcquisitionApi("Test");*/
	daqApi->setDaqCalibration(uiNumPixel, uiNumAscan, uiNumBscan, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime,uiPackageSize);
	daqApi->startDataAcquire();
	//daqApi->stopDataAcquire();
	DataBuffer* pBuf = new DataBuffer(size);
	daqApi->copyData(*pBuf);
	daqApi->stopDataAcquire();
	pBuf->print_buf();
	delete pBuf;
	cout<<"testing daq done."<<endl;
	//system("pause");
	cin>>go_on;
	}
	return 0;
}
