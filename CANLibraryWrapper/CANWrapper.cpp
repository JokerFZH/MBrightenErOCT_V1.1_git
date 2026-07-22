#include "CANWrapper.h"
#include<thread>
// 打开设备  
bool CANWrapper::OpenDevice(unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex,
    unsigned long accCode, unsigned long accMask, UINT8 timing0, UINT8 timing1) {
    // 打开设备  
    DWORD status = VCI_OpenDevice(deviceType, deviceIndex, 0);
    if (status != STATUS_OK) {
        return false;
    }

    status = VCI_ClearBuffer(deviceType, deviceIndex, 0);
    status = VCI_ClearBuffer(deviceType, deviceIndex, 1);
    if (status != STATUS_OK) {
        VCI_CloseDevice(deviceType, deviceIndex); // 如果失败，关闭设备以避免遗留状态  
        return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    // 初始化 CAN  
    VCI_INIT_CONFIG initConfig = { 0 };
    initConfig.AccCode = accCode;
    initConfig.AccMask = accMask;
    initConfig.Filter = 1; // 双过滤器  
    initConfig.Timing0 = timing0; // 设置时钟参数  
    initConfig.Timing1 = timing1;
    initConfig.Mode = 0; // 正常模式 

    status = VCI_InitCAN(deviceType, deviceIndex, 0, &initConfig);
    status = VCI_InitCAN(deviceType, deviceIndex, 1, &initConfig);
    if (status != STATUS_OK) {
        VCI_CloseDevice(deviceType, deviceIndex); // 初始化失败时关闭设备  
        return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    // 启动 CAN  
    status = VCI_StartCAN(deviceType, deviceIndex, 0);
    status = VCI_StartCAN(deviceType, deviceIndex, 1);
    if (status != STATUS_OK) {
        VCI_CloseDevice(deviceType, deviceIndex); // 启动失败时关闭设备  
        return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    // 一切正常，将设备状态标记为已打开  
    isDeviceOpened = true;
    return true;
}

bool CANWrapper::CloseDevice(unsigned int deviceType, unsigned int deviceIndex) {
    if (isDeviceOpened) {
        DWORD status = VCI_CloseDevice(deviceType, deviceIndex);
        isDeviceOpened = false; // 更新状态  
        return status == STATUS_OK;
    }
    return false; // 如果设备未打开，直接返回false  
}

// 检查设备是否处于打开状态  
bool CANWrapper::isOpened() {
    return isDeviceOpened;
}

bool CANWrapper::StartCAN(unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex)
{
    if (!isDeviceOpened) {
        return false; // 未打开设备时无法启动  
    }
    DWORD status = VCI_StartCAN(deviceType, deviceIndex, canIndex);
    return status == STATUS_OK;
}

int CANWrapper::SendCANFrame(const void* buf, int len, unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex, unsigned int frameID) {
    if (!isDeviceOpened || buf == nullptr || len <= 0 || len > 8) {
        return 0; // 检查设备是否打开以及参数合法性  
    }

    // 创建 CAN 帧对象  
    VCI_CAN_OBJ canObj = { 0 };

    // 设置帧属性  
    canObj.ID = frameID;             // 使用传入的 frameID  
    canObj.RemoteFlag = 0;           // 数据帧  
    canObj.ExternFlag = 1;           // 标准帧  
    canObj.DataLen = len;            // 数据长度 (≤8)  
    canObj.SendType = 6;             // 正常发送  

    // 将数据逐字节拷贝到帧中  
    const unsigned char* src = static_cast<const unsigned char*>(buf);
    for (int i = 0; i < len; ++i) {
        canObj.Data[i] = src[i];
    }

    // 调用底层发送函数  
    DWORD result = VCI_Transmit(deviceType, deviceIndex, 0, &canObj, 1);

    return (result == 1) ? len : 0; // 如果成功发送一帧，返回数据长度，否则返回 0  
}

int CANWrapper::ReceiveCANFrame(VCI_CAN_OBJ* buf, int frameCount, unsigned int deviceType, unsigned int deviceIndex, unsigned int canIndex) {
    if (!isDeviceOpened || buf == nullptr || frameCount <= 0) {
        return 0; // 检查设备是否打开以及参数合法性  
    }

    // 创建接收缓冲区  
    VCI_CAN_OBJ canObj = { 0 };
   // ULONG frameCount = 1; // 每次只接收一帧  

    // 调用底层接收函数  
    ULONG numReceived = VCI_Receive(deviceType, deviceIndex, 0, buf, frameCount, -1); // 100 毫秒等待  

    //if (numReceived > 0) {
    //    return buf->DataLen; // 返回接收的实际字节数  
    //}
    return numReceived;

   // return 0; // 未收到帧返回 0  
}