#pragma once
#define ANGLE_REDUCE 0.05
#include <algorithm>
#include <cmath> 
#include <vector>
#include "Trajectory.h"
#define M_PI       3.14159265358979323846
//tmp = (1 + (1 - 2 * acos((1 - d)*sin(2 * M_PI*(vec_1[i] * 80 * 2 - 1) / 4 + 0.22)) / M_PI) * 2 * atan(sin(2 * M_PI*vec_1[i] * 80 / 2 + 0.22) / d) / M_PI) / 2 - 0.18;
double smooth_x(double t, double tstart, double tend)
{
	double tt = (t - tstart) / (tend - tstart);
	return (1 + (1 - 2 * acos((1 - ANGLE_REDUCE)*sin(2 * M_PI*(tt  * 2 - 1) / 4 + 0.22)) / M_PI) * 
		2 * atan(sin(2 * M_PI* tt / 2 + 0.22) / ANGLE_REDUCE) / M_PI) / 2 - 0.18;
}

bool comp_point(TrajectoryPoint_t a, TrajectoryPoint_t b)
{
	return a.x < b.x;
}

void normalizeToMinMax(std::vector<TrajectoryPoint_t>& vec, std::vector<double> x_vec)
{
	double max = std::max_element(vec.begin(), vec.end(), comp_point)->x;
	double min = std::min_element(vec.begin(), vec.end(), comp_point)->x;
	double minx = *std::min_element(x_vec.begin(), x_vec.end());
	double maxx = *std::max_element(x_vec.begin(), x_vec.end());
	std::cout << max << "	" << min << std::endl;
	for (size_t i = 0; i < vec.size(); ++i)
	{
		//vec[i] = (vec[i] / max)*10;
		vec[i].x = ((vec[i].x - min) / (max - min)) *(maxx - minx) + minx;
	}
}