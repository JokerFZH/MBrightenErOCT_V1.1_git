#pragma once
//#include "IZmqCallback.h"
#include "iostream"

class IZmqCallback;
//#include "zmq.hpp"
#ifdef CPPCONTROL_EXPORTS
#define MESSAGEPROCESSAPIDLL __declspec(dllexport) 
#else
#define MESSAGEPROCESSAPIDLL __declspec(dllimport) 
#endif
#define MESSAGE_USE 1
class  MESSAGEPROCESSAPIDLL MessageProcess
{
public:
#if MESSAGE_USE
    MessageProcess();
    ~MessageProcess();
    int InitReq(std::string addr);

    int sendMsg(std::string str);
    void *  sendMagReq(unsigned short cmdId, int* data, int len);
    void *  sendMagReq(unsigned short cmdId, double* data, int len);
    void *  sendMagReq(unsigned short cmdId, unsigned char* data, int Datalen);

    int sendMagReq(unsigned short cmdId, unsigned char* data, int len, unsigned char* resData);
    int sendMagReq(unsigned short cmdId, double* data, int len, unsigned char *resData);
    void RegisterResponse(IZmqCallback *);
#else
    MessageProcess() {};
    ~MessageProcess() {};
    int InitReq(std::string addr) { return 0; };

    int sendMsg(std::string str) { return 0; };
    void* sendMagReq(unsigned short cmdId, int* data, int len) { return 0; };
    void* sendMagReq(unsigned short cmdId, double* data, int len) { return 0; };
    void* sendMagReq(unsigned short cmdId, unsigned char* data, int Datalen) { return 0; };

    int sendMagReq(unsigned short cmdId, unsigned char* data, int len, unsigned char* resData) { return 0; };
    int sendMagReq(unsigned short cmdId, double* data, int len, unsigned char* resData) { return 0; };

    void RegisterResponse(IZmqCallback*) {}
#endif
};

