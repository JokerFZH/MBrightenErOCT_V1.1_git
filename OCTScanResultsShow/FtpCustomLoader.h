#pragma once

#include <QObject>
#include <QFile>

class FtpCustomLoader
{
public:
	FtpCustomLoader();

	~FtpCustomLoader();

public:
	bool uploadDirectory(const QString& localPath, const QString& remoteBasePath);

	void SetServerUrl(const QString& serverurl);
	void SetUserName(const QString& username);
	void SetPassword(const QString& password);


	bool testConnection();

private:
	bool createRemoteDirectory(const QString& remotePath);

	bool uploadFile(const QString& localFilePath, const QString& remotePath);

	// libcurl读取回调函数
	static size_t readCallback(void* ptr, size_t size, size_t nmemb, void* stream)
	{
		QFile* file = static_cast<QFile*>(stream);
		qint64 bytesRead = file->read(static_cast<char*>(ptr), size * nmemb);
		return static_cast<size_t>(bytesRead);
	}
private:
	QString m_serverUrl;
	QString m_username;
	QString m_password;
};
