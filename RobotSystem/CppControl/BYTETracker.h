#pragma once

#ifndef __BYTETracker__H__
#define __BYTETracker__H__

#include "STrack.h"
#include<iostream>
#include<opencv2/opencv.hpp>

#ifdef CPPCONTROL_EXPORTS
#define BYTETRACKERPIDLL __declspec(dllexport) 
#else
#define BYTETRACKERPIDLL __declspec(dllimport) 
#endif

struct Object
{
	cv::Rect_<float> rect;
	int label;
	float prob;
};

struct Output {
	int id;//结果类别id
	float confidence;//结果置信度
	cv::Rect rect;//矩形框
};


class BYTETRACKERPIDLL BYTETracker
{
public:
	BYTETracker(int frame_rate = 30, int track_buffer = 30, float _track_thresh = 0.5, float _high_thresh = 0.6, float _match_thresh = 0.8);
	~BYTETracker();

	std::vector<STrack> update(const std::vector<Output>& objects);
	cv::Scalar get_color(int idx);
	int get_max_tracked_id();
	void clear_all_stracks();

private:
	std::vector<STrack*> joint_stracks(std::vector<STrack*>& tlista, std::vector<STrack>& tlistb);
	std::vector<STrack> joint_stracks(std::vector<STrack>& tlista, std::vector<STrack>& tlistb);

	std::vector<STrack> sub_stracks(std::vector<STrack>& tlista, std::vector<STrack>& tlistb);
	void remove_duplicate_stracks(std::vector<STrack>& resa, std::vector<STrack>& resb, std::vector<STrack>& stracksa, std::vector<STrack>& stracksb);

	void linear_assignment(std::vector<std::vector<float> >& cost_matrix, int cost_matrix_size, int cost_matrix_size_size, float thresh,
		std::vector<std::vector<int> >& matches, std::vector<int>& unmatched_a, std::vector<int>& unmatched_b);
	std::vector<std::vector<float> > iou_distance(std::vector<STrack*>& atracks, std::vector<STrack>& btracks, int& dist_size, int& dist_size_size);
	std::vector<std::vector<float> > iou_distance(std::vector<STrack>& atracks, std::vector<STrack>& btracks);
	std::vector<std::vector<float> > ious(std::vector<std::vector<float> >& atlbrs, std::vector<std::vector<float> >& btlbrs);

	double lapjv(const std::vector<std::vector<float> >& cost, std::vector<int>& rowsol, std::vector<int>& colsol,
		bool extend_cost = false, float cost_limit = LONG_MAX, bool return_cost = true);

private:

	float track_thresh;
	float high_thresh;
	float match_thresh;
	int frame_id;
	int max_time_lost;

	std::vector<STrack> tracked_stracks;
	std::vector<STrack> lost_stracks;
	std::vector<STrack> removed_stracks;
	byte_kalman::KalmanFilter kalman_filter;
};

#endif // !__BYTETracker__H__