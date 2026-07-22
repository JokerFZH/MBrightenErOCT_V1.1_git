#include "stereoMatch.h"
#include "stdlib.h"
//Size imageSize = Size(1600, 1200);
//#include "opencv2/core.hpp"
#include "opencv2/imgcodecs/legacy/constants_c.h"
#include "opencv2/imgproc/types_c.h"
#include "opencv2/calib3d/calib3d.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include "opencv2/core/utility.hpp"


using namespace cv;
using namespace std;

cv::Ptr<StereoBM> bm;

static void saveXYZ(const char* filename, const Mat& mat)
{
    const double max_z = 1.0e4;
    FILE* fp;
    fopen_s(&fp, filename, "wt");
    //FILE* fp = fopen_s(filename, "wt");
    for (int y = 0; y < mat.rows; y++)
    {
        for (int x = 0; x < mat.cols; x++)
        {
            Vec3f point = mat.at<Vec3f>(y, x);
            if (fabs(point[2] - max_z) < FLT_EPSILON || fabs(point[2]) > max_z) continue;
            fprintf(fp, "x:%i y:%i:    %f %f %f\n", x, y, point[0], point[1], point[2]);
        }
    }
    fclose(fp);
}


stereoMatch::stereoMatch(int width, int height)
{
    bm = StereoBM::create(16, 15);
    numDisparities = 0;
    //init(Size(1600*2, 1200*2));
    //init(Size(1920*1.2 , 1200*1.2 ));
    //init(Size(1920, 1100));
    init(Size(width, height));
}



void stereoMatch::init(Size imageSize)
{
    //cv::Size imageSize(1280, 800);

    //双目

    cv::FileStorage fs;
    fs.open("../conf/IAI_Calibration.xml", cv::FileStorage::READ);
    fs["LeftIntrinsics"] >> cameraMatrixL;
    fs["LeftDistortionCoeffs"] >> distCoeffL;
    fs["RightIntrinsics"] >> cameraMatrixR;
    fs["RightDistortionCoeffs"] >> distCoeffR;

    fs["Rotation"] >> R;
    fs["Translation"] >> T;
    fs.release();

    // ========== 新增：保存双目外参到成员变量 ==========
    //R = rec;
    stereoR = R.clone();
    stereoT = T.clone();

    int blockSize = 0, uniquenessRatio = 0;
    this->imageSize = imageSize;


    //Mat Rl, Rr, Pl, Pr;             //校正旋转矩阵R，投影矩阵P 重投影矩阵Q
    //Mat xyz;              //三维坐标


    /*
立体校正
*/ 
                                                             
    stereoRectify(cameraMatrixL, distCoeffL, cameraMatrixR, distCoeffR, imageSize, R, T, R1, R2, P1, P2, Q, CALIB_ZERO_DISPARITY, //CALIB_ZERO_DISPARITY
        1, imageSize , & validROIL, & validROIR);
    initUndistortRectifyMap(cameraMatrixL, distCoeffL, R1, P1, imageSize, CV_32FC1, mapLx, mapLy);
    initUndistortRectifyMap(cameraMatrixR, distCoeffR, R2, P2, imageSize, CV_32FC1, mapRx, mapRy);

    // 立体校正

    //stereoRectify(cameraMatrixL, distCoeffL, cameraMatrixR, distCoeffR, imageSize, R, T,
    //    R1, R2, P1, P2, Q, CALIB_ZERO_DISPARITY, 0, imageSize, &validROIL, &validROIR);


    // 计算相机1的光心 C1 (假设世界坐标系原点在相机1的光心处)
    Point3d C1(0, 0, 0);

    // 计算相机2的光心 C2
    Point3d C2(T.at<double>(0), T.at<double>(1), T.at<double>(2));

    // 光心连线的方向向量 C1C2
    Vec3d C1C2(C2.x - C1.x, C2.y - C1.y, C2.z - C1.z);

    // 左相机光轴方向向量 (假设Z轴为光轴)
    Vec3d left_optical_axis(0, 0, 1);

    // 归一化方向向量
    C1C2 /= norm(C1C2);
    left_optical_axis /= norm(left_optical_axis);

    // 计算两个向量之间的夹角余弦值
    double cos_theta = C1C2.dot(left_optical_axis);

    // 计算夹角 (弧度)
    double angle_rad = acos(cos_theta);

    // 转换为角度 (度)
    angle_deg = angle_rad * 180 / CV_PI;



    bm->setBlockSize(2 * blockSize + 5);     //SAD窗口大小，5~21之间为宜
    bm->setROI1(validROIL);
    bm->setROI2(validROIR);
    bm->setPreFilterCap(31);
    bm->setMinDisparity(0);  //最小视差，默认值为0, 可以是负值，int型
    bm->setNumDisparities(numDisparities * 16 + 16);//视差窗口，即最大视差值与最小视差值之差,窗口大小必须是16的整数倍，int型
    bm->setTextureThreshold(10);
    bm->setUniquenessRatio(uniquenessRatio);//uniquenessRatio主要可以防止误匹配
    bm->setSpeckleWindowSize(100);
    bm->setSpeckleRange(32);
    bm->setDisp12MaxDiff(-1);

    // ========== 新增：构造 Center 坐标系 ==========
    buildCenterRotation();

    //中间相机
    //cv::FileStorage fs;
    fs.open("../conf/camera_parameters.xml", cv::FileStorage::READ);
    fs["CentralIntrinsics"] >> cameraMatrix;
    fs["CentralDistortionCoeffs"] >> distortionCoeffs;
    fs.release();
}


Mat stereoMatch::match_remap(Mat data, int cameraIndex)
{
    if (cameraIndex == 0)
    {
        //grayImageL = data;
        cv::remap(data, rectifyImageL, mapLx, mapLy, INTER_LINEAR);
        return rectifyImageL;
    }
    else if(cameraIndex == 1)
    {
        //grayImageR = data;
        cv::remap(data, rectifyImageR, mapRx, mapRy, INTER_LINEAR);
        return rectifyImageR;
    }
    else
    {
        cv::undistort(data, undistortedImage, cameraMatrix, distortionCoeffs);
        return undistortedImage;
    }
}


//PL，PR分别为物体在左右图像中的匹配坐标点
Vec3d stereoMatch::calXYZ(Point PL, Point PR,bool flag)
{
    if (flag)
    {
        double cx = -Q.at<double>(0, 3);
        double cy = -Q.at<double>(1, 3);
        double f = Q.at<double>(2, 3);
        double Tx = 1 / Q.at<double>(3, 2);
        double d = PL.x - PR.x;
        Vec3d real;
        real[0] = (PL.x - cx) * Tx / d;
        real[1] = (PL.y - cy) * Tx / d;
        real[2] = f * Tx / d;

        //Y轴转为向上，与机器移动配合
        real[1] = -real[1];

        return real;
    }
    else
    {
        // 去畸变和校正图像点
        std::vector<cv::Point2f> left_points = { cv::Point2f(PL) };
        std::vector<cv::Point2f> right_points = { cv::Point2f(PR) };
        std::vector<cv::Point2f> left_undistorted, right_undistorted;

        cv::undistortPoints(left_points, left_undistorted, cameraMatrixL, distCoeffL, R1, P1);
        cv::undistortPoints(right_points, right_undistorted, cameraMatrixR, distCoeffR, R2, P2);

        // 转换为Mat格式并调整形状
        //cv::Mat left_mat = cv::Mat(left_undistorted).reshape(1, 2).t();
        //cv::Mat right_mat = cv::Mat(right_undistorted).reshape(1, 2).t();
        cv::Mat left_mat = cv::Mat(left_undistorted).t();
        cv::Mat right_mat = cv::Mat(right_undistorted).t();

        // 三角测量得到三维坐标
        cv::Mat points4D;
        cv::triangulatePoints(P1, P2, left_mat, right_mat, points4D);

        // 归一化齐次坐标
        cv::Mat point3D = points4D.col(0);
        point3D = point3D / point3D.at<float>(3);

        // 提取三维坐标值
        float X = point3D.at<float>(0);
        float Y = point3D.at<float>(1);
        float Z = point3D.at<float>(2);


        //Z = Z * sin(angle_deg);
        //X = X * sin(angle_deg);
        Vec3d real;
        real[0] = X;
        real[1] = Y;
        real[2] = Z;
        real[1] = -real[1];

        return real;
    }
    
}


// ==================== 新增：Center 坐标系构造 ====================
void stereoMatch::buildCenterRotation()
{
    // 基线方向 c1->c2 在 c1 坐标系下: baseline = -R^T * T
    cv::Mat baseline_c1 = -stereoR.t() * stereoT;
    cv::Vec3d ex, ey, ez;

    double norm = cv::norm(baseline_c1);
    if (norm < 1e-6) norm = 1e-6;
    ex = cv::Vec3d(baseline_c1.at<double>(0, 0), baseline_c1.at<double>(1, 0), baseline_c1.at<double>(2, 0)) / norm;

    // c1 的 Z 轴在 c1 下是 [0,0,1]；c2 的 Z 轴转到 c1 下是 R^T*[0,0,1]
    cv::Vec3d z1(0.0, 0.0, 1.0);
    cv::Mat z2mat = stereoR.t() * (cv::Mat_<double>(3, 1) << 0.0, 0.0, 1.0);
    cv::Vec3d z2(z2mat.at<double>(0, 0), z2mat.at<double>(1, 0), z2mat.at<double>(2, 0));

    // e_z = (z1 + z2) 去掉 e_x 分量，归一化
    ez = z1 + z2;
    ez = ez - ez.dot(ex) * ex;
    double ez_norm = cv::norm(ez);
    if (ez_norm < 1e-6) ez_norm = 1e-6;
    ez = ez / ez_norm;

    // e_y = e_z × e_x (右手定则)
    ey = ez.cross(ex);
    double ey_norm = cv::norm(ey);
    if (ey_norm < 1e-6) ey_norm = 1e-6;
    ey = ey / ey_norm;

    // 重新确保 Z 与 X,Y 严格正交
    ez = ex.cross(ey);

    // R_center_c1 的列向量是 Center 坐标轴在 c1 下的表示
    R_center_c1 = (cv::Mat_<double>(3, 3) <<
        ex[0], ey[0], ez[0],
        ex[1], ey[1], ez[1],
        ex[2], ey[2], ez[2]);
}

// ==================== 新增：HopeNet ZYX 欧拉角转换 ====================
// HopeNet 约定: R = Rz(roll) * Ry(yaw) * Rx(pitch)  (ZYX 内旋)
cv::Mat stereoMatch::eulerZYXToMat(double yaw, double pitch, double roll)
{
    double y = yaw * CV_PI / 180.0;
    double p = pitch * CV_PI / 180.0;
    double r = roll * CV_PI / 180.0;

    double cy = cos(y), sy = sin(y);
    double cp = cos(p), sp = sin(p);
    double cr = cos(r), sr = sin(r);

    cv::Mat R = (cv::Mat_<double>(3, 3) <<
        cr * cy, cr * sy * sp - sr * cp, cr * sy * cp + sr * sp,
        sr * cy, sr * sy * sp + cr * cp, sr * sy * cp - cr * sp,
        -sy, cy * sp, cy * cp);

    return R;
}

cv::Vec3d stereoMatch::matToEulerZYX(const cv::Mat& R)
{
    double yaw, pitch, roll;

    double sy = -R.at<double>(2, 0);
    double cy = sqrt(R.at<double>(0, 0) * R.at<double>(0, 0) + R.at<double>(1, 0) * R.at<double>(1, 0));

    if (cy < 1e-6) { // 万向锁 (yaw ≈ ±90°)
        yaw = atan2(sy, cy);
        roll = 0.0;
        pitch = atan2(-R.at<double>(1, 2), R.at<double>(1, 1));
    }
    else {
        yaw = atan2(sy, cy);
        pitch = atan2(R.at<double>(2, 1), R.at<double>(2, 2));
        roll = atan2(R.at<double>(1, 0), R.at<double>(0, 0));
    }

    return cv::Vec3d(yaw * 180.0 / CV_PI, pitch * 180.0 / CV_PI, roll * 180.0 / CV_PI);
}

// ==================== 新增：四元数辅助 ====================
cv::Vec4d stereoMatch::matToQuat(const cv::Mat& R)
{
    double trace = R.at<double>(0, 0) + R.at<double>(1, 1) + R.at<double>(2, 2);
    cv::Vec4d q; // [x, y, z, w]

    if (trace > 0.0) {
        double s = 0.5 / sqrt(trace + 1.0);
        q[3] = 0.25 / s;
        q[0] = (R.at<double>(2, 1) - R.at<double>(1, 2)) * s;
        q[1] = (R.at<double>(0, 2) - R.at<double>(2, 0)) * s;
        q[2] = (R.at<double>(1, 0) - R.at<double>(0, 1)) * s;
    }
    else {
        if (R.at<double>(0, 0) > R.at<double>(1, 1) && R.at<double>(0, 0) > R.at<double>(2, 2)) {
            double s = 2.0 * sqrt(1.0 + R.at<double>(0, 0) - R.at<double>(1, 1) - R.at<double>(2, 2));
            q[3] = (R.at<double>(2, 1) - R.at<double>(1, 2)) / s;
            q[0] = 0.25 * s;
            q[1] = (R.at<double>(0, 1) + R.at<double>(1, 0)) / s;
            q[2] = (R.at<double>(0, 2) + R.at<double>(2, 0)) / s;
        }
        else if (R.at<double>(1, 1) > R.at<double>(2, 2)) {
            double s = 2.0 * sqrt(1.0 + R.at<double>(1, 1) - R.at<double>(0, 0) - R.at<double>(2, 2));
            q[3] = (R.at<double>(0, 2) - R.at<double>(2, 0)) / s;
            q[0] = (R.at<double>(0, 1) + R.at<double>(1, 0)) / s;
            q[1] = 0.25 * s;
            q[2] = (R.at<double>(1, 2) + R.at<double>(2, 1)) / s;
        }
        else {
            double s = 2.0 * sqrt(1.0 + R.at<double>(2, 2) - R.at<double>(0, 0) - R.at<double>(1, 1));
            q[3] = (R.at<double>(1, 0) - R.at<double>(0, 1)) / s;
            q[0] = (R.at<double>(0, 2) + R.at<double>(2, 0)) / s;
            q[1] = (R.at<double>(1, 2) + R.at<double>(2, 1)) / s;
            q[2] = 0.25 * s;
        }
    }
    return q;
}

cv::Mat stereoMatch::quatToMat(const cv::Vec4d& q)
{
    double x = q[0], y = q[1], z = q[2], w = q[3];
    double xx = x * x, yy = y * y, zz = z * z;
    double xy = x * y, xz = x * z, yz = y * z;
    double wx = w * x, wy = w * y, wz = w * z;

    cv::Mat R = (cv::Mat_<double>(3, 3) <<
        1.0 - 2.0 * (yy + zz), 2.0 * (xy - wz), 2.0 * (xz + wy),
        2.0 * (xy + wz), 1.0 - 2.0 * (xx + zz), 2.0 * (yz - wx),
        2.0 * (xz - wy), 2.0 * (yz + wx), 1.0 - 2.0 * (xx + yy));
    return R;
}

// ==================== 新增：核心接口实现 ====================
cv::Vec3d stereoMatch::calHeadPose(cv::Vec3d inpose1, cv::Vec3d inpose2,
    cv::Vec3d* out_cam1, cv::Vec3d* out_cam2,
    double* out_error)
{
    // 1. HopeNet 角 -> 旋转矩阵 (头部->相机)
    cv::Mat R_head_c1 = eulerZYXToMat(inpose1[0], inpose1[1], inpose1[2]);
    cv::Mat R_head_c2 = eulerZYXToMat(inpose2[0], inpose2[1], inpose2[2]);

    // 2. 构造 Center->c2 旋转
    cv::Mat R_center_c2 = stereoR * R_center_c1;

    // 3. 变换到 Center 坐标系: R_head_center = R_center_cam^T * R_head_cam
    cv::Mat R_head_center_v1 = R_center_c1.t() * R_head_c1; // 通过相机1
    cv::Mat R_head_center_v2 = R_center_c2.t() * R_head_c2; // 通过相机2

    cv::Vec3d pose1 = matToEulerZYX(R_head_center_v1);
    cv::Vec3d pose2 = matToEulerZYX(R_head_center_v2);

    if (out_cam1) *out_cam1 = pose1;
    if (out_cam2) *out_cam2 = pose2;

    // 4. 计算两路结果的旋转差异 (度)
    cv::Mat R_diff = R_head_center_v1 * R_head_center_v2.t();
    double trace = R_diff.at<double>(0, 0) + R_diff.at<double>(1, 1) + R_diff.at<double>(2, 2);
    double angle_diff = acos(std::min(1.0, std::max(-1.0, (trace - 1.0) / 2.0))) * 180.0 / CV_PI;
    if (out_error) *out_error = angle_diff;

    // 5. 四元数融合 (避免欧拉角平均的万向锁问题)
    cv::Vec4d q1 = matToQuat(R_head_center_v1);
    cv::Vec4d q2 = matToQuat(R_head_center_v2);

    // 确保在同一半球
    if (q1.dot(q2) < 0.0) q2 = -q2;

    cv::Vec4d q_avg = q1 + q2;
    double q_norm = sqrt(q_avg.dot(q_avg));
    if (q_norm > 1e-6) q_avg = q_avg / q_norm;

    cv::Mat R_fused = quatToMat(q_avg);
    cv::Vec3d fused = matToEulerZYX(R_fused);

    return fused;
}
/*
Vec3d stereoMatch::calXYZ(Point PL)
{
    enum { STEREO_BM = 0, STEREO_SGBM = 1, STEREO_HH = 2, STEREO_VAR = 3, STEREO_3WAY = 4, STEREO_HH4 = 5 };
    int blockSize = 0, uniquenessRatio = 5;
    int numberOfDisparities = ((imageSize.width / 8)
        + 15) & -16;
    cv::Ptr<cv::StereoSGBM> sgbm = cv::StereoSGBM::
        create(0, 16, 3);
    sgbm->setPreFilterCap(32);
    int SADWindowSize = 9;
    int sgbmWinSize = SADWindowSize > 0 ? SADWindowSize
        : 3;
    sgbm->setBlockSize(sgbmWinSize);
    int cn = rectifyImageL.channels();
    sgbm->setP1(8 * cn * sgbmWinSize * sgbmWinSize);
    sgbm->setP2(32 * cn * sgbmWinSize * sgbmWinSize);
    sgbm->setMinDisparity(0);
    sgbm->setNumDisparities(numberOfDisparities);
    sgbm->setUniquenessRatio(10);
    sgbm->setSpeckleWindowSize(100);
    sgbm->setSpeckleRange(32);
    sgbm->setDisp12MaxDiff(1);
    int alg = STEREO_SGBM;
    if (alg == STEREO_HH)
        sgbm->setMode(cv::StereoSGBM::MODE_HH);
    else if (alg == STEREO_SGBM)
        sgbm->setMode(cv::StereoSGBM::MODE_SGBM);
    else if (alg == STEREO_3WAY)
        sgbm->setMode(cv::StereoSGBM::MODE_SGBM_3WAY);
    Mat disp, xyz;
    sgbm->compute(rectifyImageL, rectifyImageR, disp);

   
    Mat disp8;
    //disp.convertTo(floatDisp, CV_32F, 1.0f / 16);
    disp.convertTo(disp8, CV_8U, 255 / ((numDisparities * 16 + 16) * 16.));
    reprojectImageTo3D(disp8, xyz, Q, true); //在实际求距离时，ReprojectTo3D出来的X / W, Y / W, Z / W都要乘以16(也就是W除以16)，才能得到正确的三维坐标信息。

    saveXYZ("./point.txt", xyz);
    Vec3f point = xyz.at<Vec3f>(PL);
    return point;
}
*/
