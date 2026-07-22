#pragma once
#ifndef _THREAD_H__
#define _THREAD_H__
#include <process.h>
#include <windows.h>

class CThread
{
public:
public:
    CThread();
    virtual ~CThread();
    
    BOOL StartThread();   //开始线程
    BOOL SuspendThread(); //挂起线程
    virtual BOOL Run();   //线程的入口
    BOOL StopThread();    //等待线程退出再返回
    
    static unsigned __stdcall start_address( void * obj);

public:
    HANDLE m_hthread;        //线程句柄
    HANDLE m_hEventSuspend;  //用于标识线程是工作,还是挂起状态
    BOOL m_status;           //线程状态,FALSE表示线程退出状态,TRUE表示未提出状态
    unsigned  m_thrdaddr;
};

#endif/*_THREAD_H__*/

