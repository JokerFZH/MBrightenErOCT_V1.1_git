#include "MessageProcess.h"
#if MESSAGE_USE
#include "ZeroMq.h"
#include "zmq.hpp"




//ZeroMq* m_mqSend;
//ZeroMq* m_zmqSub;


//zmq::context_t context(1);  // 创建 ZeroMQ 上下文对象，参数1表示实例化一个上下文
//zmq::socket_t socketMq(context, ZMQ_REQ);  // 创建 ZeroMQ 套接字对象，使用 ZMQ_REQ 类型


static zmq::context_t* m_context;// (1);  // 创建 ZeroMQ 上下文对象，参数1表示实例化一个上下文
static zmq::socket_t *m_socketMq; //(context, ZMQ_REQ);  // 创建 ZeroMQ 套接字对象，使用 ZMQ_REQ 类型

zmq::message_t g_recv_msg;
MessageProcess::MessageProcess()
{
    //m_mqSend = new ZeroMq("PUB", "tcp://127.0.0.1:" + to_string(88771));

   // m_zmqSub = new ZeroMq("SUB", "tcp://127.0.0.1:88772");
    m_context = new zmq::context_t(1);  // 创建 ZeroMQ 上下文对象，参数1表示实例化一个上下文
    m_socketMq = new zmq::socket_t(*m_context, ZMQ_REQ);  // 创建 ZeroMQ 套接字对象，使用 ZMQ_REQ 类型

    //InitReq("192.168.1.51:7776");
    //double data[3] = { 34.4,55,67.5};
    //void * res = sendMagReq(0x0101, data, 3);

    //std::cout << ((short*)res)[0] << endl;

}
MessageProcess::~MessageProcess()
{
    delete m_socketMq;
    delete m_context;
   // delete m_mqSend;
    //delete m_zmqSub;
}

int MessageProcess::InitReq(string addr)
{
    //"tcp://172.29.182.27:5577"
    m_socketMq->connect("tcp://"+addr);  // 连接到指定地址和端口

    int timeout = 3000;
    zmq_setsockopt(m_socketMq, ZMQ_RCVTIMEO, &timeout, sizeof(int));
    timeout = 1000;
    zmq_setsockopt(m_socketMq, ZMQ_SNDTIMEO, &timeout, sizeof(int));

    return 0;
}


int MessageProcess::sendMsg(std::string str)
{
    return 0;
}

int MessageProcess::sendMagReq(unsigned short cmdId, double* data, int Datalen, unsigned char* resData)
{
    return sendMagReq(cmdId, (unsigned char*)data, Datalen * sizeof(double), resData);
}

int  MessageProcess::sendMagReq(unsigned short cmdId, unsigned char* data, int Datalen, unsigned char* resData)
{
    void* mqHandle = m_socketMq->handle();
    zmq::message_t request_msg(Datalen + 2);  // 创建消息对象，大小为5字节
    memcpy(request_msg.data(), &cmdId, 2);  // 将cmd id
    memcpy(((char*)request_msg.data()) + 2, data, Datalen);  // 将cmd para
    zmq::send_result_t sendRes = m_socketMq->send(request_msg, zmq::send_flags::dontwait);// 发送消息至服务器端

    zmq::message_t recv_msg;
    zmq::recv_result_t len = m_socketMq->recv(recv_msg);
    if (len.value() >0) //nullopt
    {
        memcpy(resData, recv_msg.data(), len.value());
        return len.value();
    }
    else
    {
        return 0;
    }
}

void *  MessageProcess::sendMagReq(unsigned short cmdId, unsigned char* data, int Datalen)
{

    void*  mqHandle = m_socketMq->handle();
    zmq::message_t request_msg(Datalen+2);  // 创建消息对象，大小为5字节
    memcpy(request_msg.data(), &cmdId, 2);  // 将cmd id
    memcpy(((char *)request_msg.data())+ 2, data, Datalen);  // 将cmd para
    zmq::send_result_t sendRes = m_socketMq->send(request_msg, zmq::send_flags::dontwait);// 发送消息至服务器端
    

    zmq::recv_result_t len = m_socketMq->recv(g_recv_msg);
    if (len.value() > 0)
    {
        return (char *)g_recv_msg.data();
    }
    else
    {
        return NULL;
    }
    
}

void* MessageProcess::sendMagReq(unsigned short cmdId, int* data, int Datalen)
{
    return sendMagReq(cmdId, (unsigned char*)data, Datalen * sizeof(double));
}

void* MessageProcess::sendMagReq(unsigned short cmdId, double* data, int Datalen)
{
    return sendMagReq(cmdId, (unsigned char*)data, Datalen * sizeof(double));
}
void MessageProcess::RegisterResponse(IZmqCallback* callBack)
{
    //m_zmqSub->RegisterResponse(callBack);
    //m_zmqSub->StartRecv();

}
#endif