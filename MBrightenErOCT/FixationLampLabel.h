#pragma once

#include <QLabel>
#include <QPainter>
#include <QFont>
#include <QColor>
#include <QRect>
#include <cmath>
#include<QMouseEvent>

/**
 * @brief 固视灯标签控件，用于显示和控制固视点位置
 *
 * 该控件显示一个带有网格的圆形区域，用于：
 * - 显示当前固视点位置（蓝色矩形）- 基于瞳孔跟踪的实际位置
 * - 显示引导固视点位置（黄色矩形）- 用于引导患者注视的目标位置
 * - 显示期望固视点位置（白色矩形）- 用于标识OCT拍摄时期望的角度
 * - 通过双击设置新的引导固视点位置
 * - 根据瞳孔角度实时更新当前固视点位置
 */

class FixationLampLabel  : public QLabel
{
    Q_OBJECT

public:
    FixationLampLabel(QWidget *parent);
    ~FixationLampLabel();

	// 设置引导固视点位置（网格坐标）
	void setGuideGazePosition(int gridX, int gridY);
	// 从SettingInfo更新引导固视点位置
	void updateGuideGazeFromSettings();
	// 根据瞳孔角度更新固视点位置
	void updateCurrentFixationFromPupilAngle(double angleX, double angleY);
	// 从SettingInfo更新期望固视点位置
	void updateExpectedGazeFromSettings();
protected:
	void paintEvent(QPaintEvent* event) override;
	void mouseDoubleClickEvent(QMouseEvent* event) override;
private:
	// === 网格相关参数 ===
	static constexpr int DEFAULT_FONT_SIZE = 12;      // 默认字体大小
	static constexpr int GRID_COUNT = 33;             // 网格数量 (33x33)
	static constexpr double DEGREES_PER_GRID = 1.75;  // 每个网格代表的度数
	static constexpr int GRID_CENTER = 16;            // 网格中心索引（0-32的中点）
	static constexpr double HARDWARE_SCALE = 14.546;  // 硬件坐标缩放因子

	int m_fontSize;                    // 字体大小，用于绘制网格刻度
	float m_gridWidth;                 // 网格宽度，绘制时计算得出
    float m_gridHeight;                // 网格高度，绘制时计算得出

	// === 固视点位置参数 ===
    int m_currentFixationGridX;        // 当前固视点的网格X坐标（蓝色矩形）- 基于瞳孔跟踪
    int m_currentFixationGridY;        // 当前固视点的网格Y坐标（蓝色矩形）- 基于瞳孔跟踪
    int m_guideFixationGridX;		   // 引导固视点的网格X坐标（黄色矩形）- 引导目标位置
    int m_guideFixationGridY;          // 引导固视点的网格Y坐标（黄色矩形）- 引导目标位置
	int m_expectedFixationGridX;       // 期望固视点的网格X坐标（白色矩形）- OCT拍摄参数
	int m_expectedFixationGridY;       // 期望固视点的网格Y坐标（白色矩形）- OCT拍摄参数

	double m_currentAngleX;            // 当前实际的X轴角度值（基于瞳孔跟踪）
	double m_currentAngleY;            // 当前实际的Y轴角度值（基于瞳孔跟踪）
	double m_guideAngleX;              // 引导X轴角度值（用于显示和硬件控制）
	double m_guideAngleY;              // 引导Y轴角度值（用于显示和硬件控制）
	double m_expectedAngleX;           // 期望X轴角度值（OCT拍摄流程使用参数）
	double m_expectedAngleY;           // 期望Y轴角度值（OCT拍摄流程使用参数）
private:
	// 网格坐标转换为角度
	double gridToAngleX(int gridX) const;
	double gridToAngleY(int gridY) const;

	// 角度转换为网格坐标
	int angleToGridX(double angleX) const;
	int angleToGridY(double angleY) const;

	// 验证网格坐标是否在有效范围内
	bool isValidGridPosition(int gridX, int gridY) const;

	// 绘制辅助
	void drawGrid(QPainter& painter, int width, int height);
	void drawFixationPoints(QPainter& painter);
	void drawAngleText(QPainter& painter, int width, int height);

signals:
	/**
	 * @brief 固视点位置改变信号
	 * @param currentAngleX 当前X轴角度值（基于瞳孔跟踪）
	 * @param currentAngleY 当前Y轴角度值（基于瞳孔跟踪）
	 * @param guideAngleX 引导X轴角度值
	 * @param guideAngleY 引导Y轴角度值
	 */
	void fixationPointChanged(double currentAngleX, double currentAngleY,
		double guideAngleX, double guideAngleY);

	/**
	 * @brief 引导位置改变信号
	 * @param guideAngleX 新的引导X轴角度值
	 * @param guideAngleY 新的引导Y轴角度值
	 */
	void guidePositionChanged(double guideAngleX, double guideAngleY);
};
