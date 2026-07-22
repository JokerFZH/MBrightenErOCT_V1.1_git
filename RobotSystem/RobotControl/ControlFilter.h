#pragma once
#include <opencv2/opencv.hpp>

class ControlFilter {
public:
    enum class Type { POS_2D, POS_3D, ANGLE_1D, ANGLE_3D };

    /**
     * @param type           滤波器类型
     * @param angle_in_degree 角度模式时是否为度（默认 true）。false 则为弧度。
     */
    explicit ControlFilter(Type type, double dt = 0.035, bool angle_in_degree = true)
        : type_(type), dt_(dt), initialized_(false), angle_in_degree_(angle_in_degree) {}

    // ========== 初始化 ==========

    void init(const cv::Point2d& p) {
        if (type_ != Type::POS_2D) return;
        initMatrices(4, 2);
        kf_.statePost.at<double>(0) = p.x;
        kf_.statePost.at<double>(1) = p.y;
        kf_.statePost.at<double>(2) = 0.0;
        kf_.statePost.at<double>(3) = 0.0;
        initialized_ = true;
    }

    void init(const cv::Vec3d& v) {
        int state_dim = 0, meas_dim = 0;
        if (type_ == Type::POS_3D || type_ == Type::ANGLE_3D) {
            state_dim = 6; meas_dim = 3;
        }
        else { return; }
        initMatrices(state_dim, meas_dim);
        for (int i = 0; i < meas_dim; ++i) kf_.statePost.at<double>(i) = v[i];
        for (int i = meas_dim; i < state_dim; ++i) kf_.statePost.at<double>(i) = 0.0;
        if (type_ == Type::ANGLE_3D) {
            for (int i = 0; i < 3; ++i)
                kf_.statePost.at<double>(i) = normalizeAngle(kf_.statePost.at<double>(i));
        }
        initialized_ = true;
    }

    void reset() { initialized_ = false; }

    void init(double a) {
        if (type_ != Type::ANGLE_1D) return;
        initMatrices(2, 1);
        kf_.statePost.at<double>(0) = normalizeAngle(a);
        kf_.statePost.at<double>(1) = 0.0;
        initialized_ = true;
    }

    // ========== 更新（自动 predict + correct） ==========

    cv::Point2d update(const cv::Point2d& m) {
        if (!initialized_) { init(m); return m; }
        kf_.predict();
        cv::Mat meas(2, 1, CV_64F);
        meas.at<double>(0) = m.x;
        meas.at<double>(1) = m.y;
        cv::Mat est = kf_.correct(meas);
        return cv::Point2d(est.at<double>(0), est.at<double>(1));
    }

    cv::Vec3d update(const cv::Vec3d& m) {
        if (!initialized_) { init(m); return m; }
        kf_.predict();
        cv::Mat meas(3, 1, CV_64F);
        if (type_ == Type::ANGLE_3D) {
            // 角度环绕处理：把观测值对齐到预测值附近

            for (int i = 0; i < 3; ++i) {
                double pred = kf_.statePre.at<double>(i);
                meas.at<double>(i) = alignAngle(m[i], pred);
            }
        }
        else {
            meas.at<double>(0) = m[0];
            meas.at<double>(1) = m[1];
            meas.at<double>(2) = m[2];
        }

        cv::Mat est = kf_.correct(meas);

        // 角度后处理：归一化到标准范围，防止数值漂移

        if (type_ == Type::ANGLE_3D) {
            for (int i = 0; i < 3; ++i) {
                est.at<double>(i) = normalizeAngle(est.at<double>(i));
                kf_.statePost.at<double>(i) = normalizeAngle(kf_.statePost.at<double>(i));
            }
        }
        return cv::Vec3d(est.at<double>(0), est.at<double>(1), est.at<double>(2));
    }

    double update(double m) {
        if (!initialized_) { init(m); return m; }
        kf_.predict();
        double pred = kf_.statePre.at<double>(0);
        double aligned = alignAngle(m, pred);
        cv::Mat meas(1, 1, CV_64F);
        meas.at<double>(0) = aligned;
        cv::Mat est = kf_.correct(meas);
        double val = est.at<double>(0);
        val = normalizeAngle(val);
        kf_.statePost.at<double>(0) = val;
        return val;
    }

    // ========== 获取当前最优估计（statePost） ==========

    cv::Point2d getState2D() const {
        if (!initialized_) return cv::Point2d(0, 0);
        return cv::Point2d(kf_.statePost.at<double>(0), kf_.statePost.at<double>(1));
    }
    cv::Vec3d getState3D() const {
        if (!initialized_) return cv::Vec3d(0, 0, 0);
        return cv::Vec3d(kf_.statePost.at<double>(0),
            kf_.statePost.at<double>(1),
            kf_.statePost.at<double>(2));
    }
    double getState1D() const {
        if (!initialized_) return 0.0;
        return kf_.statePost.at<double>(0);
    }

    // ========== 获取速度/角速度 ==========

    cv::Point2d getVelocity2D() const {
        if (!initialized_) return cv::Point2d(0, 0);
        return cv::Point2d(kf_.statePost.at<double>(2), kf_.statePost.at<double>(3));
    }
    cv::Vec3d getVelocity3D() const {
        if (!initialized_) return cv::Vec3d(0, 0, 0);
        return cv::Vec3d(kf_.statePost.at<double>(3),
            kf_.statePost.at<double>(4),
            kf_.statePost.at<double>(5));
    }
    double getVelocity1D() const {
        if (!initialized_) return 0.0;
        return kf_.statePost.at<double>(1);
    }

    // ========== 丢帧预测（推进状态，但不修正） ==========
    cv::Point2d predict2D() {
        if (!initialized_) return cv::Point2d(0, 0);
        cv::Mat pred = kf_.predict();
        // 关键：手动同步，让时间轴继续走
        kf_.statePost = kf_.statePre.clone();
        kf_.errorCovPost = kf_.errorCovPre.clone();
        return cv::Point2d(pred.at<double>(0), pred.at<double>(1));
    }

    cv::Vec3d predict3D() {
        if (!initialized_) return cv::Vec3d(0, 0, 0);
        cv::Mat pred = kf_.predict();
        kf_.statePost = kf_.statePre.clone();
        kf_.errorCovPost = kf_.errorCovPre.clone();
        cv::Vec3d res(pred.at<double>(0), pred.at<double>(1), pred.at<double>(2));
        if (type_ == Type::ANGLE_3D) {
            for (int i = 0; i < 3; ++i) {
                res[i] = normalizeAngle(res[i]);
                kf_.statePost.at<double>(i) = normalizeAngle(kf_.statePost.at<double>(i));
            }
        }
        return res;
    }

    double predict1D() {
        if (!initialized_) return 0.0;
        cv::Mat pred = kf_.predict();
        kf_.statePost = kf_.statePre.clone();
        kf_.errorCovPost = kf_.errorCovPre.clone();
        double val = normalizeAngle(pred.at<double>(0));
        kf_.statePost.at<double>(0) = val;
        return val;
    }

    // ========== 纯预览（不推进状态，只看 A*x_post 理论值） ==========
    cv::Point2d peek2D() const {
        if (!initialized_) return cv::Point2d(0, 0);
        cv::Mat p = kf_.transitionMatrix * kf_.statePost;
        return cv::Point2d(p.at<double>(0), p.at<double>(1));
    }

    cv::Vec3d peek3D() const {
        if (!initialized_) return cv::Vec3d(0, 0, 0);
        cv::Mat p = kf_.transitionMatrix * kf_.statePost;
        cv::Vec3d res(p.at<double>(0), p.at<double>(1), p.at<double>(2));
        if (type_ == Type::ANGLE_3D) {
            for (int i = 0; i < 3; ++i) res[i] = normalizeAngle(res[i]);
        }
        return res;
    }

    double peek1D() const {
        if (!initialized_) return 0.0;
        cv::Mat p = kf_.transitionMatrix * kf_.statePost;
        return normalizeAngle(p.at<double>(0));
    }

    // ========== 调参 ==========

    void setProcessNoise(double q) {
        cv::setIdentity(kf_.processNoiseCov, cv::Scalar::all(q));
    }
    void setMeasurementNoise(double r) {
        cv::setIdentity(kf_.measurementNoiseCov, cv::Scalar::all(r));
    }

    bool isInitialized() const { return initialized_; }

private:
    Type type_;
    cv::KalmanFilter kf_;
    bool initialized_;
    bool angle_in_degree_;
    double dt_;

    void initMatrices(int state_dim, int meas_dim) {
        kf_.init(state_dim, meas_dim, 0, CV_64F);

        // 构造 A：恒速模型

        cv::Mat A = cv::Mat::eye(state_dim, state_dim, CV_64F);
        if (type_ == Type::POS_2D) {
            A.at<double>(0, 2) = dt_;
            A.at<double>(1, 3) = dt_;
        }
        else if (type_ == Type::POS_3D || type_ == Type::ANGLE_3D) {
            A.at<double>(0, 3) = dt_;
            A.at<double>(1, 4) = dt_;
            A.at<double>(2, 5) = dt_;
        }
        else if (type_ == Type::ANGLE_1D) {
            A.at<double>(0, 1) = dt_;
        }
        kf_.transitionMatrix = A;

        // 构造 H：直接观测前 n 个状态

        cv::Mat H = cv::Mat::zeros(meas_dim, state_dim, CV_64F);
        for (int i = 0; i < meas_dim; ++i) H.at<double>(i, i) = 1.0;
        kf_.measurementMatrix = H;

        // 默认协方差

        cv::setIdentity(kf_.processNoiseCov, cv::Scalar::all(0.1)); //Q
        cv::setIdentity(kf_.measurementNoiseCov, cv::Scalar::all(0.25)); //R
        cv::setIdentity(kf_.errorCovPost, cv::Scalar::all(1.0));
    }

    // 归一化到 [-180,180] 或 [-pi,pi]

    double normalizeAngle(double a) const {
        if (angle_in_degree_) {
            while (a > 180.0)  a -= 360.0;
            while (a < -180.0) a += 360.0;
        }
        else {
            while (a > CV_PI)  a -= 2 * CV_PI;
            while (a < -CV_PI) a += 2 * CV_PI;
        }
        return a;
    }

    // 把观测值对齐到预测值附近（解决角度环绕）

    double alignAngle(double meas, double pred) const {
        double diff = meas - pred;
        diff = normalizeAngle(diff);   // 先归一化差值到 [-180,180]
        return pred + diff;            // 观测值变为与预测同周期的等效值
    }
};