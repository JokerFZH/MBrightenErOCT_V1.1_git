#include "GenerateEnfaceThread.h"
#include "Show3DModelThread.h"

GenerateEnfaceThread::GenerateEnfaceThread(QObject* parent)
	: QThread(parent)
{
}

void GenerateEnfaceThread::SetOriginalImagePath(const QString& originalPath)
{
	m_originalPath = originalPath;
}

void GenerateEnfaceThread::SetOutputEnfacePath(const QString& outputPath)
{
	m_outputPath = outputPath;
}

void GenerateEnfaceThread::run()
{
	// 调用 Show3DModelThread 的静态函数生成 enface
	bool success = Show3DModelThread::GenerateEnfaceFromOriginalImages(m_originalPath, m_outputPath);

	// 发送完成信号
	emit signalEnfaceGenerated(success, m_outputPath);
}