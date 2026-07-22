#pragma once

#include <QThread>
#include <QString>
#include "../ImageProcess/AlignHandle.h"

class WaitTimeDialog;
class Registrator;

class Show3DModelThread  : public QThread
{
	Q_OBJECT

public:
	Show3DModelThread();
	~Show3DModelThread();

signals:
	void signalShow3DModel(const QString& oripath, int fixedStatus);

	void signalShowDialog();

	void signalEnfaceGenerated(const QString& enfacePath);

public:
	void SetOriginPath(const QString& path);

	/**
	 * @brief 从原始图像路径生成两张 enface 图像（enface0: 不对齐, enface1: 对齐后）
	 * @param originalPath 原始图像文件夹路径（例如：/path/to/original）
	 * @param outputDirPath 输出目录路径（enface文件将保存在此目录下，例如：/path/to/output）
	 * @param registrator 用于图像对齐的Registrator指针（如果为nullptr，则只生成enface0）
	 * @return 是否生成成功
	 */
	static bool GenerateEnfaceFromOriginalImages(const QString& originalPath, const QString& outputPath);

	void GetCurrentFixedStatus(int fixStatus);

protected:
	void run() override;

private:
	QString m_oriPath;

	Registrator* p_Registrator;

	AlignHandle* p_AlignHandle;

	int currentFixedStatus = -1;
};
