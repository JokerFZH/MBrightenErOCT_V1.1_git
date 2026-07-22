//#pragma once
#ifndef __FixationTrackCtrl_H__
#define __FixationTrackCtrl_H__


#ifdef CPPCONTROL_EXPORTS
#define FixationTrackCtrlAPIDLL __declspec(dllexport) 
#else
#define FixationTrackCtrlAPIDLL __declspec(dllimport) 
#endif

#include "../../Util/WzSerialPort.h"
#include <mutex>

#define NULL  0

class  FixationTrackCtrl:public WzSerialPort
{
private:


	FixationTrackCtrl() {
		m_LightX = 240;
		m_LightY = 240;
	};
public:
	static FixationTrackCtrl* _instance;
	static FixationTrackCtrlAPIDLL  FixationTrackCtrl* GetInstance()
	{
		if (_instance == NULL)
		{
			_instance = new FixationTrackCtrl();
		}
		return _instance;
	}
	 void FixationTrackCtrlAPIDLL lightInit();
	 void FixationTrackCtrlAPIDLL cottuShow(int id);
	 void FixationTrackCtrlAPIDLL audioPlay(int audio_id); // �Բ�����Ƶ�ķ�ʽ���沥������
	 void FixationTrackCtrlAPIDLL stopAudio(); // 停止音频播放
	 void FixationTrackCtrlAPIDLL pauseAudio(); // 暂停当前声音
	 void FixationTrackCtrlAPIDLL resumeAudio(); // 恢复当前声音
	 void  FixationTrackCtrlAPIDLL lightCtrl() { lightCtrl(m_LightX, m_LightY); };
	 void  FixationTrackCtrlAPIDLL lightCtrl(int x, int y);

	int m_LightX;
	int m_LightY;
	int m_LightType;
	long long cottuShow_clock;
	std::mutex m_mtxSet;
	bool m_AudioState = true;

};
#endif
