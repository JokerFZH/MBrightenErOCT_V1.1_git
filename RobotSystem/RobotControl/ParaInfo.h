#pragma once
#ifndef __ParaInfo__
#define __ParaInfo__


class ParaInfo
{
public:
	bool IsFaceRemap;

	double X_c_o_dyna;
	double Y_c_o_dyna;
	double Z_c_o_dyna;

	double EulerAngle_pupil[3];
	double eyeCenter[3];
		

	int capture_num;
	int skip_num;

	int capture_time=60;


	ParaInfo() 
	{
		IsFaceRemap = true;
	}
};

#endif // !__SettingInfo__