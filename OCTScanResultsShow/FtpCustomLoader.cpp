#include "FtpCustomLoader.h"

#include <QDir>
#include <QString>
#include <QPair>
#include <QVector>
#include <QCoreApplication>

#include <curl/curl.h>

FtpCustomLoader::FtpCustomLoader()
{
	curl_global_init(CURL_GLOBAL_DEFAULT);
}

FtpCustomLoader::~FtpCustomLoader()
{
	curl_global_cleanup();
}

bool FtpCustomLoader::uploadDirectory(const QString& localPath, const QString& remoteBasePath)
{
    QDir dir(localPath);
    if (!dir.exists()) {
        qWarning() << "Local directory does not exist:" << localPath;
        return false;
    }

    // 获取所有文件和子目录
    QFileInfoList entries = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);

    for (const QFileInfo& entry : entries) {
        QString remotePath = remoteBasePath + "/" + entry.fileName();

        if (entry.isDir()) {
            // 创建远程目录
            if (!createRemoteDirectory(remotePath)) {
                qWarning() << "Failed to create remote directory:" << remotePath;
                return false;
            }

            // 递归上传子目录
            if (!uploadDirectory(entry.absoluteFilePath(), remotePath)) {
                return false;
            }
        }
        else {
            // 上传文件
            if (!uploadFile(entry.absoluteFilePath(), remotePath)) {
                qWarning() << "Failed to upload file:" << entry.absoluteFilePath();
                return false;
            }
            qDebug() << "Uploaded:" << entry.absoluteFilePath() << "to" << remotePath;
        }
    }

    return true;
}

void FtpCustomLoader::SetServerUrl(const QString& serverurl)
{
    m_serverUrl = serverurl;
}

void FtpCustomLoader::SetUserName(const QString& username)
{
    m_username = username;
}

void FtpCustomLoader::SetPassword(const QString& password)
{
    m_password = password;
}

static int debug_callback(CURL* handle, curl_infotype type, char* data, size_t size, void* userptr)
{
	QString prefix;
	switch (type) {
	case CURLINFO_TEXT:         prefix = "Info: "; break;
	case CURLINFO_HEADER_IN:    prefix = "Recv header: "; break;
	case CURLINFO_HEADER_OUT:   prefix = "Send header: "; break;
	case CURLINFO_DATA_IN:      prefix = "Recv data: "; break;
	case CURLINFO_DATA_OUT:     prefix = "Send data: "; break;
	case CURLINFO_SSL_DATA_IN:  prefix = "Recv SSL: "; break;
	case CURLINFO_SSL_DATA_OUT: prefix = "Send SSL: "; break;
	default:                    return 0;
	}

	QString msg = QString::fromLocal8Bit(data, size).trimmed();
	if (!msg.isEmpty()) {
		qDebug() << prefix << msg;
	}
	return 0;
}

bool FtpCustomLoader::createRemoteDirectory(const QString& remotePath)
{
    CURL* curl = curl_easy_init();
    if (!curl) {
        qWarning() << "Failed to initialize libcurl";
        return false;
    }

    // 构建完整的FTP URL
    std::string url = (m_serverUrl + remotePath + "/").toStdString();

	// 添加调试信息
	qDebug() << "Attempting to create directory:";
	qDebug() << "URL:" << QString::fromStdString(url);
	qDebug() << "Username:" << m_username;
	qDebug() << "Password:" << (m_password.isEmpty() ? "EMPTY" : "SET");
	qDebug() << "Server URL:" << m_serverUrl;
	// 基本认证设置（保持与testConnection一致的编码方式）
	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_USERNAME, m_username.toLocal8Bit().constData());
	curl_easy_setopt(curl, CURLOPT_PASSWORD, m_password.toLocal8Bit().constData());

	// FTPS配置（与testConnection保持一致）
	curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_TRY);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
	curl_easy_setopt(curl, CURLOPT_FTPSSLAUTH, CURLFTPAUTH_DEFAULT);

	// FTP特定设置
	curl_easy_setopt(curl, CURLOPT_FTP_CREATE_MISSING_DIRS, CURLFTP_CREATE_DIR);
	curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);

	// 被动模式设置（正确的选项）
	curl_easy_setopt(curl, CURLOPT_FTPPORT, NULL); // 使用被动模式

	// 超时设置
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

	// 调试输出
	curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(curl, CURLOPT_DEBUGFUNCTION, debug_callback);

	// 执行命令
	CURLcode res = curl_easy_perform(curl);

	long response_code = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);

	bool success = (res == CURLE_OK);

	if (!success) {
		qWarning() << "curl_easy_perform() failed:" << curl_easy_strerror(res);
		qWarning() << "Error code:" << res;
		qWarning() << "Response code:" << response_code;
	}
	else {
		qDebug() << "Directory created successfully, response code:" << response_code;
	}

	curl_easy_cleanup(curl);
	return success;
}

bool FtpCustomLoader::testConnection()
{
	CURL* curl = curl_easy_init();
	if (!curl) return false;

	std::string url = m_serverUrl.toStdString();

	qDebug() << "Testing FTPS connection to:" << QString::fromStdString(url);
	qDebug() << "Username:" << m_username;

	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_USERNAME, m_username.toLocal8Bit().constData());
	curl_easy_setopt(curl, CURLOPT_PASSWORD, m_password.toLocal8Bit().constData());

	// FTPS配置
	curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_TRY);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
	curl_easy_setopt(curl, CURLOPT_FTPSSLAUTH, CURLFTPAUTH_DEFAULT);

	// 基本设置
	curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

	// 调试输出
	curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(curl, CURLOPT_DEBUGFUNCTION, debug_callback);

	CURLcode res = curl_easy_perform(curl);

	long response_code = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);

	curl_easy_cleanup(curl);

	qDebug() << "Connection result:" << curl_easy_strerror(res);
	qDebug() << "Response code:" << response_code;

	return (res == CURLE_OK);
}

bool FtpCustomLoader::uploadFile(const QString& localFilePath, const QString& remotePath)
{
	QFile file(localFilePath);
	if (!file.open(QIODevice::ReadOnly)) {
		qWarning() << "Failed to open local file:" << localFilePath;
		return false;
	}

	CURL* curl = curl_easy_init();
	if (!curl) {
		qWarning() << "Failed to initialize libcurl";
		file.close();
		return false;
	}

	// 构建完整的FTP URL
	std::string url = (m_serverUrl + remotePath).toStdString();

	qDebug() << "Uploading file:";
	qDebug() << "Local:" << localFilePath;
	qDebug() << "Remote:" << QString::fromStdString(url);

	// 基本设置（保持与其他函数一致的编码方式）
	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_USERNAME, m_username.toLocal8Bit().constData());
	curl_easy_setopt(curl, CURLOPT_PASSWORD, m_password.toLocal8Bit().constData());

	// ⭐ 重要：添加FTPS配置（与testConnection和createRemoteDirectory保持一致）
	curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_TRY);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
	curl_easy_setopt(curl, CURLOPT_FTPSSLAUTH, CURLFTPAUTH_DEFAULT);

	// 上传设置
	curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
	curl_easy_setopt(curl, CURLOPT_READDATA, &file);
	curl_easy_setopt(curl, CURLOPT_READFUNCTION, readCallback);

	// 获取文件大小
	qint64 fileSize = file.size();
	curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)fileSize);

	// 超时设置
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);  // 增加超时时间用于大文件
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

	// 调试输出（可选，用于排查问题）
	curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(curl, CURLOPT_DEBUGFUNCTION, debug_callback);

	// 执行上传
	CURLcode res = curl_easy_perform(curl);

	long response_code = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);

	bool success = (res == CURLE_OK);

	if (!success) {
		qWarning() << "curl_easy_perform() failed:" << curl_easy_strerror(res);
		qWarning() << "Error code:" << res;
		qWarning() << "Response code:" << response_code;
		qWarning() << "Failed to upload:" << localFilePath;
	}
	else {
		qDebug() << "Successfully uploaded:" << localFilePath << "Response code:" << response_code;
	}

	curl_easy_cleanup(curl);
	file.close();
	return success;
}
