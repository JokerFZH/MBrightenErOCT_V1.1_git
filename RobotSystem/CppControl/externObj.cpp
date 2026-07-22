#include "externObj.h"
#include <filesystem>

#include "AIYoloSAM.h"
#include "YOLOv8Detector.h"

using namespace cv;
//using namespace std::filesystem;


IAlgEyeDetect* NewAlgEyeDetectObj(int index)
{ 
    return new YOLOv8Detector();
    //return new AIYoloSAM();
}

