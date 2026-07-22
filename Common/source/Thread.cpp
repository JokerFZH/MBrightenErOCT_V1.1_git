#include "../pubh/Thread.h"


CThread::CThread()
{
    m_hEventSuspend = CreateEvent(0,TRUE,FALSE,NULL);//创建事件句柄,且为非激发状态
    m_status = TRUE;

    //创建线程
    m_hthread = (HANDLE)_beginthreadex(NULL,0,CThread::start_address,this,0,&m_thrdaddr);
}

CThread::~CThread()
{
    CloseHandle(m_hEventSuspend);
    CloseHandle( m_hthread );
}

BOOL CThread::StartThread()
{
    return SetEvent(m_hEventSuspend);
}

BOOL CThread::SuspendThread()
{
    return ResetEvent(m_hEventSuspend);
}

BOOL CThread::Run()
{
    return TRUE;
}

BOOL CThread::StopThread()
{
    m_status = FALSE;//将线程状态置为退出
    StartThread();   //把线程唤醒,以免挂死在休眠处
    WaitForSingleObject(m_hthread,INFINITE); //等待线程退出

    return TRUE;
}

unsigned __stdcall CThread::start_address( void * obj)
{
    CThread* pthread = static_cast<CThread*>(obj);

    while(pthread->m_status)
    {
        WaitForSingleObject(pthread->m_hEventSuspend,INFINITE);//控制挂起，运行
        //如果自动退出
        if (!pthread->Run())
            break;
    }
    _endthreadex(0);

    return 0;
}