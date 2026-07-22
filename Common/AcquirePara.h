#ifndef __ACQUIREPARA__H
#define __ACQUIREPARA__H

#ifdef _WINDLL
#define ACQUIREPARA_APIDLL __declspec(dllexport) 
#else
#define ACQUIREPARA_APIDLL __declspec(dllimport) 
#endif


class ACQUIREPARA_APIDLL AcquirePara
{
public:
	AcquirePara();
	static AcquirePara* GetInstance();
	int currentExamId; // 病人id
	int sampleIndex;   // 序号
	int  mode_id;      // 检测模式
	bool IsLefeEyeCheck;
	bool is_fixed;
	void saveAcquirePara(int examId, int sampleIdx);

private:
    AcquirePara(const AcquirePara&) = delete;
    AcquirePara& operator=(const AcquirePara&) = delete;
};

#endif 
