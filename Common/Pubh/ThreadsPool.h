/*************************************************
  Copyright (C), 2010-2020, moemillab.
  File name:      ThreadsPool.h
  Author:  cslong   Date: 2015年4月13日12:53:01
  Description:   线程池管理类
  Others:         
*************************************************/
#ifndef _THREADS_POOL_H_
#define _THREADS_POOL_H_

//信息处理资源池
//工作线程先创建好
namespace ThreadsPool
{
#include "SemMgr.h"
#include <assert.h>
#include "process.h"
#include <list>
	typedef void (*ProcessFuncPtr)(void* pThis, void* pPara);
	const WORD MAX_WART_NUM = 10000;//最大的等待队列数
	const WORD MAX_WORK_NUM = 8;//最大的工作线程数  8
	template<typename T, int WOKR_NUM = MAX_WORK_NUM>
	class Manage
	{
	public:
		Manage()
		{
			if (WOKR_NUM != -1)
			{
				m_lstInfo.clear();
				m_semWait = CreateSemaphore(NULL, 0, MAX_WART_NUM, NULL);
				//m_semWork=	CreateSemaphore(NULL, MAX_WORK_NUM, MAX_WORK_NUM, NULL);
				m_semInfo = CreateSemaphore(NULL, 1, 1, NULL);

				m_semWorkNum = CreateSemaphore(NULL, 1, 1, NULL);
				UINT    uiThreadID;
				m_workNum = 0;
				for (WORD i = 0; i < WOKR_NUM; ++i)
				{
					DWORD hThread = _beginthreadex(NULL, 0, ProcessFunc, this, 0, &uiThreadID);
				}
			}
		}
		//不在构造的时候创建
		void Create(int WOKR_NUM = MAX_WORK_NUM)
		{
			m_lstInfo.clear();
			m_semWait = CreateSemaphore(NULL, 0, MAX_WART_NUM, NULL);
			//m_semWork=	CreateSemaphore(NULL, MAX_WORK_NUM, MAX_WORK_NUM, NULL);
			m_semInfo = CreateSemaphore(NULL, 1, 1, NULL);

			m_semWorkNum = CreateSemaphore(NULL, 1, 1, NULL);
			UINT    uiThreadID;
			m_workNum = 0;
			for (WORD i = 0; i < WOKR_NUM; ++i)
			{
				DWORD hThread = _beginthreadex(NULL, 0, ProcessFunc, this, 0, &uiThreadID);
			}
		}
		~Manage()
		{
			release = true;
			ReleaseSemaphore(m_semWait, MAX_WART_NUM, NULL);
			Sleep(10);
			CloseHandle(m_semWait);
			CloseHandle(m_semInfo);
		}

		static unsigned __stdcall ProcessFunc(void* pThis)
		{
			Manage* o = (Manage*)pThis;
			for (;;)
			{
				if (WAIT_FAILED == WaitForSingleObject(o->m_semWait, INFINITE))//;//存在等待队列信息
				{
					return 1 ;
				}
				if (o->release)
				{
					return 1;
				}
				{
					//加入等待队列
					o->m_workNum++;
					T info; //提取等待信息
					{
						SemMgr sem(o->m_semInfo);
						if (o->m_lstInfo.empty())
						{
							assert(false);
						}
						else
						{
							info = *(o->m_lstInfo.begin());
							o->m_lstInfo.pop_front();
						}
					}
					o->m_pFunc(o->m_pThis, (void*)&info);//执行处理
					//加入等待队列
					o->m_workNum--;
                    if (o->m_workNum < 0)
                    {
                        int dd = 90;
                    }
				}
			}
			return 0;
		}

		void push(T pInfo)
		{
			{
				//加入等待队列
				SemMgr sem(m_semInfo);
				m_lstInfo.push_back(pInfo); 
			}
			ReleaseSemaphore(m_semWait, 1, NULL);

		}
		void clear_lstInfo()
		{
			SemMgr sem(m_semInfo);
			m_lstInfo.clear();
			release = true;
		}
		//注册信息处理函数
		void RegProcessFun(ProcessFuncPtr Func, void* pThis)
		{
			m_pFunc = Func;
			m_pThis = pThis;
		}
		bool IsWork()
		{
			int num = m_workNum;
			return (m_workNum > 0 || m_lstInfo.size() != 0) ? true : false;
		}
		int GetWaitQueueNum() { return m_lstInfo.size(); };

	public:
		std::list<T> m_lstInfo;
		HANDLE m_semWait;
		//HANDLE m_semWork;

		HANDLE m_semInfo;
		ProcessFuncPtr m_pFunc;
		void* m_pThis;

		HANDLE m_semWorkNum;
		std::atomic<int> m_workNum;
		bool release = false;
	};
}
#endif