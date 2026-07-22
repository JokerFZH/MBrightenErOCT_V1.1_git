#pragma once

#include <QThread>
#include <QString>

class GenerateEnfaceThread : public QThread
{
	Q_OBJECT

public:
	GenerateEnfaceThread(QObject* parent = nullptr);

	// 设置输入和输出路径
	void SetOriginalImagePath(const QString& originalPath);
	void SetOutputEnfacePath(const QString& outputPath);

signals:
	// 生成完成的信号
	void signalEnfaceGenerated(bool success, const QString& enfacePath);

protected:
	void run() override;

private:
	QString m_originalPath;
	QString m_outputPath;
};