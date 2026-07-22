/*************************************************
  Copyright (C), 2010-2020, moemillab.
  File name:      SemMgr.h
  Author:  cslong   Date: 2014Äê4ÔÂ22ÈÕ14:55:05
  Description:    
  Others:        
*************************************************/
#ifndef __SEM__MGR_H__
#define __SEM__MGR_H__


#include "windows.h"

class SemMgr
{
public:    
    SemMgr(HANDLE seg)
    {
       m_sem = seg;
       WaitForSingleObject(m_sem, INFINITE);
    }
    ~SemMgr()
    {
		ReleaseSemaphore(m_sem,1,NULL);
    }
	static std::mutex& GetGloalSem() {
		static std::mutex g_SemMgr;
		return g_SemMgr;
	}
    
private:    
    HANDLE  m_sem;
};

#endif