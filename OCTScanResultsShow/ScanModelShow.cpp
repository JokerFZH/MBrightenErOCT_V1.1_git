#include "ScanModelShow.h"
#include "ui_ScanModelShow.h"

#include "FtpCustomLoader.h"
#include "ExportFormatDialog.h"

#include <QPainter>
#include <QColor>
#include <QLabel>
#include <QMenu>
#include <QAction>
#include <QContextMenuEvent>
#include <QToolButton>

#include <regex>

#include "../QtCommon/XmlCfgRecord.h"
#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/ExamReportManager.h"

#include <dcmtk/config/osconfig.h>
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <dcmtk/dcmnet/dimse.h>
#include <dcmtk/dcmnet/diutil.h>
#include <dcmtk/dcmnet/scu.h>

#include <curl/curl.h> 

ScanModelShow::ScanModelShow(QWidget *parent)
	: QPushButton(parent)
	, ui(new Ui::ScanModelShow())
{
	ui->setupUi(this);

	p_loader = new FtpCustomLoader;
	connect(this, &QPushButton::clicked, this, &ScanModelShow::slotBtnClicked);
}

ScanModelShow::~ScanModelShow()
{		
	if (p_loader)
	{
		delete p_loader;
		p_loader = nullptr;
	}

	delete ui;
}

void ScanModelShow::SetScanModelInfo(const QString& ScanMode, const QString& Date, const QString& EyeInfo, const int& examid, const int& recordid)
{
	ui->label_ScanMode->setText(ScanMode);
	ui->label_Date->setText(Date);
	ui->label_EyeInfo->setText(EyeInfo);

	m_ExamID = examid;
	m_RecordID = recordid;
}

QString ScanModelShow::GetScanMode()
{
	return ui->label_ScanMode->text();
}

QString ScanModelShow::GetDate()
{
	return ui->label_Date->text();
}

int ScanModelShow::GetEyeInfo()
{
	QString s = QString::fromUtf8("左眼");

	if (PriCompareString(ui->label_EyeInfo->text(), s))
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

int ScanModelShow::GetScanModelId()
{
	return m_ExamID;
}

int ScanModelShow::GetScanModelRecordId()
{
	return m_RecordID;
}

void ScanModelShow::contextMenuEvent(QContextMenuEvent* event)
{
	QMenu menu(this);
	menu.setStyleSheet(R"(
        QMenu {
            background-color: #3f3f3f;
            color: #f0f0f0;
            border: 1px solid #2d99a1;
            border-radius: 8px;
            padding: 4px;
            font-size: 14px;
            min-width: 100px;
        }
        QMenu::item {
            background-color: transparent;
            color: #f0f0f0;
            padding: 6px 24px 6px 20px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #2d99a1;
            color: #fff;
        }
        QMenu::item:pressed {
            background-color: #134447;
        }
        QMenu::separator {
            height: 1px;
            background: #4c4d54;
            margin: 4px 8px 4px 8px;
        }
	)");
	QAction* action1 = menu.addAction("上传ftp");
	QAction* action2 = menu.addAction("上传Orthanc");
	QAction* action3 = menu.addAction("导出");
	QAction* selectedAction = menu.exec(event->globalPos());
	if (selectedAction == action1)
	{
		QDomDocument docSys;
		XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
		auto user = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "ftpUser");
		auto password = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "ftpPassword");
		auto ip = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "ftpIP");
		//上传ftp
		p_loader->SetPassword(QString::fromStdString(password));
		p_loader->SetUserName(QString::fromStdString(user));
		auto ftpip = "ftp://" + ip;
		p_loader->SetServerUrl(QString::fromStdString(ftpip));
		auto record = ExamRecordManager::GetInstance()->getRecordById(m_RecordID);
		if (record)
		{
			std::regex pattern(R"(^[a-zA-Z]:[/\\])");
			auto s = std::regex_replace(record->original_file_path.toStdString(), pattern, "");
			s = "/" + s;
			p_loader->uploadDirectory(record->original_file_path, QString::fromStdString(s));
		}

		//p_loader->uploadDirectory("D:/base/202505/420/002", "/base/202505/420/002");
	}
	else if (selectedAction == action2)
	{
		QString tiffpath = "D:/base/202505/420/001/original/0025.tiff";
		QString dicompath = "D:/base/202505/420/001/original/0025.dcm";

		ConvertTiffToDicom(tiffpath, dicompath);
		QString orthancUrl = "http://192.168.2.116:8042";
		//QString dicompath = "D:/base/202505/420/001/original/0017.dcm";
		UploadToOrthanc(orthancUrl, dicompath);



	}
	else if (selectedAction == action3)
	{
		//导出弹窗选择导出格式
		//auto record = ExamRecordManager::GetInstance()->getRecordById(m_RecordID);
		ExportFormatDialogInstance->SetExamRecordId(m_RecordID);
		ExportFormatDialogInstance->ShowExportDialog();
	}
}

bool ScanModelShow::PriCompareString(const QString& s1, const QString& s2)
{
	if (s1.normalized(QString::NormalizationForm_D, QChar::Unicode_Unassigned) == s2.normalized(QString::NormalizationForm_D, QChar::Unicode_Unassigned))
		return true;
	else
		return false;
}

void ScanModelShow::ConvertTiffToDicom(const QString& tiffpath, const QString& dicomPath)
{
	QImage image(tiffpath);
	if (image.isNull())
	{
		return;
	}

	// 2. 转换为灰度图像（DICOM通常使用灰度）
	QImage grayImage = image.convertToFormat(QImage::Format_Grayscale8);

	DcmFileFormat fileformat;
	DcmDataset* dataset = fileformat.getDataset();

	char uid[100];
	/*
	* DICOM标准中定义了四个关键标识符，用于层级化组织医学影像数据：
	‌DCM_PatientID‌
	患者级别的唯一标识符，通常由医院信息系统分配
	可能包含病历号、社保号等机构自定义格式16
	注意：不同机构间可能存在重复，非全局唯一6
	‌DCM_StudyInstanceUID‌

	检查(Study)级别的唯一标识符，采用DICOM UID格式
	一次完整的影像检查对应一个Study，如一次CT扫描12
	示例：1.2.840.113619.2.176.2025.4119198.2198.1161901774.6686
	‌DCM_SeriesInstanceUID‌

	序列(Series)级别的唯一标识符
	同一扫描协议下获取的影像集合，如CT的轴位序列12
	一个Study可包含多个Series（如不同扫描方位）5
	‌DCM_SOPInstanceUID‌

	单幅图像(SOP实例)的唯一标识符
	每个DICOM文件对应一个SOP实例1
	三维影像中每张切片都有独立SOPInstanceUID5
	层级关系：
	Patient → Study → Series → SOP Instance
	*/
	// 4. 设置必要的DICOM标签
	dataset->putAndInsertString(DCM_SOPClassUID, UID_OphthalmicTomographyImageStorage);
	dataset->putAndInsertString(DCM_SOPInstanceUID, dcmGenerateUniqueIdentifier(uid, SITE_INSTANCE_UID_ROOT));
	dataset->putAndInsertString(DCM_PatientName, "pbo");
	dataset->putAndInsertUint16(DCM_Rows, grayImage.height());
	dataset->putAndInsertUint16(DCM_Columns, grayImage.width());
	dataset->putAndInsertUint16(DCM_BitsAllocated, 8);
	dataset->putAndInsertUint16(DCM_BitsStored, 8);
	dataset->putAndInsertUint16(DCM_HighBit, 7);
	dataset->putAndInsertUint16(DCM_PixelRepresentation, 0);
	dataset->putAndInsertString(DCM_PhotometricInterpretation, "MONOCHROME2");
	dataset->putAndInsertUint16(DCM_SamplesPerPixel, 1);
	dataset->putAndInsertString(DCM_StudyDate, "20250526");
	dataset->putAndInsertString(DCM_PatientID, "20250526");
	dataset->putAndInsertString(DCM_StudyInstanceUID, "20250526");
	dataset->putAndInsertString(DCM_SeriesInstanceUID, "20250526");


	// 5. 添加像素数据
	Uint8* pixelData = new Uint8[grayImage.width() * grayImage.height()];
	for (int y = 0; y < grayImage.height(); ++y) {
		memcpy(pixelData + y * grayImage.width(),
			grayImage.scanLine(y),
			grayImage.width());
	}

	dataset->putAndInsertUint8Array(DCM_PixelData, pixelData, grayImage.width() * grayImage.height());
	delete[] pixelData;

	// 6. 保存DICOM文件
	OFCondition status = fileformat.saveFile(dicomPath.toLocal8Bit().data(), EXS_LittleEndianExplicit);
	if (status.bad())
		return;
}

void ScanModelShow::UploadToOrthanc()
{
	QString dicompath = "D:/base/202505/420/001/original/0017.dcm";
	T_ASC_Network* net = nullptr;

	// 初始化网络组件
	OFCondition cond = ASC_initializeNetwork(NET_REQUESTOR, 0, 30, &net);
	if (cond.bad()) {
		std::cerr << "Error initializing network: " << cond.text() << std::endl;
		return;
	}

	// 创建SCU对象
	T_ASC_Association* assoc = NULL;
	DcmSCU scu;

	// 配置SCU参数
	scu.setAETitle("MY_SCU"); // 设置你的AE Title
	scu.setPeerAETitle("ORTHANC"); // Orthanc的AE Title
	scu.setPeerHostName("192.168.2.116"); // Orthanc服务器地址
	scu.setPeerPort(4242); // Orthanc的DICOM端口
	scu.setACSETimeout(30);
	scu.setDIMSETimeout(30);

	// 初始化SCU
	cond = scu.initNetwork();
	if (cond.bad()) {
		std::cerr << "Error initializing SCU: " << cond.text() << std::endl;
		ASC_dropNetwork(&net);
		return;
	}

	// 建立关联
	cond = scu.negotiateAssociation();
	if (cond.bad()) {
		std::cerr << "Error negotiating association: " << cond.text() << std::endl;
		ASC_dropNetwork(&net);
		return;
	}

	// 加载DICOM文件
	DcmFileFormat fileformat;
	cond = fileformat.loadFile("D:/base/202505/420/001/original/0017.dcm");
	if (cond.bad()) {
		std::cerr << "Error loading file: " << cond.text() << std::endl;
		scu.releaseAssociation();
		ASC_dropNetwork(&net);
		return;
	}

	// 获取SOP Class UID和Instance UID
	OFString sopClassUID, transferSyntaxUID;
	if (!fileformat.getDataset()->findAndGetOFString(DCM_SOPClassUID, sopClassUID).good()) {
		std::cerr << "Cannot get SOP Class UID from file" << std::endl;
		scu.releaseAssociation();
		ASC_dropNetwork(&net);
		return;
	}

	transferSyntaxUID = fileformat.getDataset()->getOriginalXfer();

	// 发送C-STORE请求
	T_ASC_PresentationContextID presID = scu.findPresentationContextID(
		sopClassUID,    // Abstract Syntax (SOP Class UID)
		transferSyntaxUID,  // Transfer Syntax
		ASC_SC_ROLE_SCU);   // SCU role


	if (presID == 0) {
		std::cerr << "No appropriate presentation context found" << std::endl;
		scu.releaseAssociation();
		ASC_dropNetwork(&net);
		return;
	}

	Uint16 rspStatusCode;

	cond = scu.sendSTORERequest(
		presID,
		"D:/base/202505/420/001/original/0017.dcm",
		fileformat.getDataset(),
		rspStatusCode);


	if (cond.bad()) {
		std::cerr << "Error sending C-STORE request: " << cond.text() << std::endl;
	}
	else {
		std::cout << "C-STORE request sent successfully" << std::endl;
	}

	// 释放关联和网络资源
	scu.releaseAssociation();
	ASC_dropNetwork(&net);

}

void ScanModelShow::UploadToOrthanc(const QString& orthancUrl, const QString& dicomFilePath)
{
	std::string username = "admin";  
	std::string password = "123123";  
	std::string auth = username + ":" + password;

	CURL* curl;
	CURLcode res;
	std::string readBuffer;

	curl_global_init(CURL_GLOBAL_DEFAULT);
	curl = curl_easy_init();

	if (curl) {
		// 设置 Orthanc 的 /instances 接口用于上传 DICOM
		std::string url = orthancUrl.toStdString() + "/instances";

		// 设置 POST 请求
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_HTTPAUTH, CURLAUTH_BASIC);  // 启用 Basic Auth
		curl_easy_setopt(curl, CURLOPT_USERPWD, auth.c_str());     // 设置用户名密码
		curl_easy_setopt(curl, CURLOPT_POST, 1L);

		// 设置 DICOM 文件作为表单数据上传
		curl_mime* mime;
		curl_mimepart* part;
		mime = curl_mime_init(curl);
		part = curl_mime_addpart(mime);
		curl_mime_name(part, "file");
		curl_mime_filedata(part, dicomFilePath.toStdString().c_str());
		curl_easy_setopt(curl, CURLOPT_MIMEPOST, mime);

		// 设置接收响应数据的回调
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

		// 执行请求
		res = curl_easy_perform(curl);

		// 检查结果
		if (res != CURLE_OK) {
			std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
		}
		else {
			long http_code = 0;
			curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

			if (http_code == 200) {
				std::cout << "DICOM file uploaded successfully!" << std::endl;
				std::cout << "Orthanc response: " << readBuffer << std::endl;
			}
			else {
				std::cerr << "Upload failed! HTTP Status: " << http_code << std::endl;
				std::cerr << "Response: " << readBuffer << std::endl;
			}
		}

		// 清理资源
		curl_mime_free(mime);
		curl_easy_cleanup(curl);
	}

	curl_global_cleanup();
}

void ScanModelShow::slotBtnClicked()
{
	if (ui->label_EyeInfo->text() == QString::fromUtf8("左眼"))
	{
		emit signalScanModelShow(ui->label_ScanMode->text(), ui->label_Date->text(), 0, m_ExamID, m_RecordID);
	}
	else
	{
		emit signalScanModelShow(ui->label_ScanMode->text(), ui->label_Date->text(), 1, m_ExamID, m_RecordID);
	}
}
	
