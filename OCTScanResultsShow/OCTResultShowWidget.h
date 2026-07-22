#pragma once

#include <QWidget>
#include <QString>
#include "../DBControl/Common.h"
#include "ui_OCTResultShowWidget.h"
QT_BEGIN_NAMESPACE
namespace Ui { class OCTResultShowWidget; };
QT_END_NAMESPACE

class Show3DModelThread;
class Registrator;
class GOYI_3DViewer;

class OCTResultShowWidget : public QWidget
{
	Q_OBJECT

public:
	OCTResultShowWidget(QWidget *parent = nullptr);
	~OCTResultShowWidget();

signals:
	void signalSingSetSliderTiff(const int& index);
	void signalOCTAModeActivated();
	void signalSingNoDataAvailable();
	void signalSingUpdateSliderAndLabel(int maxValue, int curIndex);
	void signalPausePlay111();
public:
	std::vector<int> GetCheckBoxIndex();

	void SetSingleEyeShow(int id);

	//重置3D模型加载状态
	void Reset3DModeState();

	void Stop3DThread();

	void AddOriginDisplayTiffWidget();
	void AddSnapDisplayTiffWidget();

	void ClearDisplayTiffWidget();

	void ClearEnfaceWidget();

	void SetSingPatientInfo(const ExamReport& report, const ExamRecord& record);

	void SetLargerTiffScaleType(int type);

	void AddSingleTiffPic(const QString& filepath);
	void PlaySingleImageAt(int index);

	void SetLayerLine(std::vector<std::vector<std::vector<int>>> layerLine);

	Qt::CheckState Get3DViewCheckedState();
	QWidget* GetViewVolume();

	QString GetLargeTiffPath();

	void SetLargeLayerLineFlag(bool isShow);

	void ClearLayerTrendGraph();

	// 获取GOYI_3DViewer实例的方法
	GOYI_3DViewer* Get3DViewer();

	void ResetAllCheckBoxes();
	
	void SendExamId(int id);

	OCTAPrintWidget* GetOCTAPrintWidget();
	ThicknessThermodynamic* GetThicknessWidget();

	QString GetImagePath(int value);

	void ResetShowWidget();
	void SetVerticalLineVisible(bool visible);
	void SetEtdrs(bool set);
	void SetGrid(bool set);
	void SetData(bool set);
	void SetAutoCalCenter(bool set);
	void SetThickMap(bool set);
	void SetCrossDualAxisMode(bool isCross);
	void UpdateCrossDualAxisImages(int index);
	QMap<int, QStringList> getCheckedFileDatas() const;
	int GetCrossDualAxisImageCount() const;
	void SaveCurrentIndexToIni();
	void ShowImageAt(int index);
	double GetUnifiedVerticalLineOffX();

private:
	void InitWidget();

	bool hasNonFolderFiles(const QString& path);

private slots:
	void slotShow3DModel(const QString& oriPath, int fixedStauts);

	void slotShowDialog();

private:
	Ui::OCTResultShowWidget *ui;

	ExamReport m_SingReport;

	ExamRecord m_SingRecord;

	Show3DModelThread* p_3DThread;

	Registrator* p_Registrator;

	QString m_last3DModelPath;  // 缓存上次加载的3D模型路径

	bool m_is3DModelLoaded;     // 标记3D模型是否已加载

};
