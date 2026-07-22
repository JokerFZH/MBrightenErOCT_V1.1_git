#pragma once

#ifndef __ZEROMQ__h__
#define __ZEROMQ__h__

#include <zmq_addon.hpp>
#include <string.h>
#include <process.h>
#include <iostream>
#include <zmq.hpp>
using namespace std;

#pragma unmanaged

class IZmqCallback {
public:
    //virtual void onServiceFound(const IDMServiceInfo& service_info) {}
    virtual void OnResponse(string str) {}
};
class ZeroMq;
unsigned int  thread_routine_recv(void* arg_);
unsigned int  __stdcall start_thread_proxy(void* arg_);

class ZeroMq
{
private:
    ZeroMq() {};
    void * _descriptor;
    unsigned int _thread_id;
    unsigned int stack;
    char buffer[1024];// = { 0 };
    void* m_context;
    void* m_socket;

    IZmqCallback* _Callback;
    HANDLE m_semInfo;
public:
    string m_strSub;
    string m_strPub;
    string m_strProxyXSub;
    string m_strProxyXPub;

public:
    //strAddr : "tcp://127.0.0.1:55570"
    ZeroMq(string type,string strAddr)
    {
        _Callback = NULL;
        m_context = zmq_ctx_new();
        if (type == "PUB")
        {
            m_socket = zmq_socket(m_context, ZMQ_PUB);
            m_strPub = strAddr;
            //zmq_setsockopt(m_socket, ZMQ_SUBSCRIBE, "", 0);
            zmq_connect(m_socket, strAddr.c_str());//= "tcp://127.0.0.1:55570"
            
        }
        else
        {
            m_strSub = strAddr;
            m_socket = zmq_socket(m_context, ZMQ_SUB);
            zmq_setsockopt(m_socket, ZMQ_SUBSCRIBE, "", 0);
            zmq_connect(m_socket, strAddr.c_str());//"tcp://127.0.0.1:55571"
            
        }
        m_semInfo = CreateSemaphore(NULL, 1, 1, NULL);
    }
    //iProxyXSub = 55570, strProxyPub =55571,strIp="*"
    ZeroMq(int iProxyXSub , int iProxyXPub, string strAddr="tcp://*")
    {
        //"tcp://*:55570"
        m_strProxyXSub = strAddr + ":" + std::to_string(iProxyXSub);
        m_strProxyXPub = strAddr + ":" + std::to_string(iProxyXPub);
        m_strSub = m_strProxyXPub;
        m_strPub = m_strProxyXSub;
        StartProxy();
        m_semInfo = CreateSemaphore(NULL, 1, 1, NULL);
    }
    void StartPub()
    {
        m_context = zmq_ctx_new();
        string strAddr = m_strProxyXSub;
        int index = strAddr.find_first_of('*');
        if (index != -1)
        {
            strAddr.replace(index,1,"127.0.0.1");
        }
        //同时创建一个PUB
        m_socket = zmq_socket(m_context, ZMQ_PUB);
        //zmq_setsockopt(m_socket, ZMQ_SUBSCRIBE, "", 0);
        zmq_connect(m_socket, strAddr.c_str());

    }

    void StartSub()
    {
        m_context = zmq_ctx_new();
        string strAddr = m_strProxyXPub;
        int index = strAddr.find_first_of('*');
        if (index != -1)
        {
            strAddr.replace(index, 1, "127.0.0.1");
        }

        m_socket = zmq_socket(m_context, ZMQ_SUB);
        zmq_setsockopt(m_socket, ZMQ_SUBSCRIBE, "", 0);
        zmq_connect(m_socket, strAddr.c_str());
    }

    ~ZeroMq()
    {
        zmq_close(m_socket);
        zmq_ctx_destroy(m_context);
    }
    void RegisterResponse(IZmqCallback* callback)
    {
        _Callback = callback;
    }
    void Response(string str)
    {
        if (_Callback != NULL)
        {
            _Callback->OnResponse(str);
        }
    }
    void StartRecv()
    {
        stack = 0x400000;
        _descriptor = (void *)_beginthreadex(NULL, stack, &thread_routine_recv, this,
            0, &_thread_id);
    }
    string recv()
    {
        zmq_msg_t msg;
        zmq_msg_init(&msg);
        int size = zmq_msg_recv(&msg, m_socket, 0);
        string str = std::string((char*)zmq_msg_data(&msg), zmq_msg_size(&msg));
        zmq_msg_close(&msg);
        return  str;
    }

    int Send(string str)
    {
        WaitForSingleObject(m_semInfo, INFINITE);

            zmq_msg_t msg;
            int rc = zmq_msg_init_size(&msg, str.length());
            assert(rc == 0);
            /* Fill in message content with 'AAAAAA' */
            memcpy(zmq_msg_data(&msg), str.c_str(), str.length());
            /* Send the message to the socket */
            rc =  zmq_msg_send(&msg, m_socket, 0); //assert(rc == 6);
            ReleaseSemaphore(m_semInfo, 1, NULL);
            return rc;
 
  
    }
private:
    //保证启动一次代理
    void StartProxy()
    {
        int stack = 0x400000;
        _descriptor = (void*)_beginthreadex(NULL, stack, &start_thread_proxy, this,
            0, &_thread_id);
    }
};

static unsigned int  __stdcall thread_routine_recv(void* arg_)
{
    ZeroMq* self = static_cast<ZeroMq*> (arg_);
    while (true)
    {
        string str = self->recv();
        self->Response(str);
    }
    return 0;
}
static unsigned int  __stdcall start_thread_proxy(void* arg_)
{
    ZeroMq* self = static_cast<ZeroMq*> (arg_);
    void* ctx = zmq_ctx_new();
    void* frontend = zmq_socket(ctx, /*ZMQ_ROUTER*/ ZMQ_XSUB);
    void* backend = zmq_socket(ctx, /*ZMQ_DEALER*/ ZMQ_XPUB);
    zmq_setsockopt(frontend, ZMQ_SUBSCRIBE, "", 0);
    //zmq_setsockopt(backend, ZMQ_SUBSCRIBE, "", 0);
    zmq_bind(frontend, (self->m_strProxyXSub).c_str());
    zmq_bind(backend, (self->m_strProxyXPub).c_str());
    zmq_proxy(frontend, backend, NULL);
    return 0;
}



namespace MqMsg {
    //消息模块
    static string UIMode = "UI"; //用户接口模块
    static string ControllerMode = "CTR";
    static string DocMode = "DOC";  //endo de doc 模块
    static string PorcessMode = "PRO";
    static string DAQMode = "DAQ"; //图像数据采集
    static string DACMode = "DAC"; //采集运动控制

    //消息定义命令字类型
    static string CmdId = "CMDID";  //ID类型 消息安 id解析 
    static string CmdString = "CMDSTR";//STR类型 消息为一个字符串类型
    static string CmdMsg = "CMDMSG";//Msg
}
const string CMDID_DATA_ACQUIRE = "acq";//图像处理
const string CMDID_ROBOT = "robot";//机器人运动
const string CMDID_DATA_DAQ = "daq";//采集图像,运动加获取数据
#pragma managed

#endif