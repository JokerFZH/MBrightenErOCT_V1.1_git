#pragma once   
//#include <windows.h>  
#include"ControlCAN.h"

typedef signed char         INT8, * PINT8;
typedef signed short        INT16, * PINT16;
typedef signed int          INT32, * PINT32;
typedef signed __int64      INT64, * PINT64;
typedef unsigned char       UINT8, * PUINT8;
typedef unsigned short      UINT16, * PUINT16;
typedef unsigned int        UINT32, * PUINT32;
typedef unsigned __int64    UINT64, * PUINT64;

#ifdef CPPCONTROL_EXPORTS  
#define CANWrapperAPI __declspec(dllexport)  
#else  
#define CANWrapperAPI __declspec(dllimport)  
#endif  

class CANWrapperAPI CANWrapper {
public:
    // 构造函数和析构函数  
    CANWrapper() {};
    ~CANWrapper() {};

    // 打开设备并初始化 CAN  
    bool OpenDevice(unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex,
        unsigned long accCode = 0, unsigned long accMask = 0, UINT8 timing0 = 0x00, UINT8 timing1 = 0x1C);

    // 关闭设备  
    bool CloseDevice(unsigned int deviceType, unsigned int deviceIndex);

    // 检查 CAN 是否处于打开状态  
    bool isOpened();

    // 开始 CAN  
    bool StartCAN(unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex);

    // 发送数据或写数据，成功返回发送数据长度，失败返回0  
    int SendCANFrame(const void* buf, int len, unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex, unsigned int frameID);

    // 接收数据或读数据，成功返回接收数据长度，失败返回0  
    int ReceiveCANFrame(VCI_CAN_OBJ* buf, int frameCount, unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex);

private:
    bool isDeviceOpened = false; 

};