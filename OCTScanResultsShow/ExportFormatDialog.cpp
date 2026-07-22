#include "ExportFormatDialog.h"
#include "ui_ExportFormatDialog.h"

#include <QFileDialog>
#include <QProcess>
#include <QPdfWriter>
#include <QPainter>
#include <QDirIterator>

#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/ExamItemManager.h"

#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmjpeg/djdecode.h>
#include <dcmtk/dcmimage/diregist.h>
#include <dcmtk/dcmimage/dicopx.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <dcmtk/dcmjpeg/djencode.h>
#include <dcmtk/dcmimage/dipipng.h>  
#include <dcmtk/dcmimage/dipitiff.h> 
#include <dcmtk/dcmjpeg/dipijpeg.h> 

#include <tiffio.h>

Q_GLOBAL_STATIC(ExportFormatDialog, p_StaticObj)

ExportFormatDialog::ExportFormatDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::ExportFormatDialog())
{
	ui->setupUi(this);

	Init();
}

ExportFormatDialog::~ExportFormatDialog()
{
	delete ui;
}

ExportFormatDialog* ExportFormatDialog::GetInstance()
{
	return p_StaticObj;
}

void ExportFormatDialog::ShowExportDialog()
{
	exec();
}

void ExportFormatDialog::SetExamRecordId(int recordid)
{
	m_RecordId = recordid;
}

void ExportFormatDialog::Init()
{
	// 移除标题栏
	setWindowFlags(Qt::FramelessWindowHint);

	// 设置背景透明
	setAttribute(Qt::WA_TranslucentBackground);

	ui->buttonGroup->setId(ui->radioButton_PNG,		1);
	ui->buttonGroup->setId(ui->radioButton_JPG,		2);
	ui->buttonGroup->setId(ui->radioButton_TIFF,	3);
	ui->buttonGroup->setId(ui->radioButton_PDF,		4);
	ui->buttonGroup->setId(ui->radioButton_DCM,		5);

	connect(ui->Btn_Close, &QPushButton::clicked, this, &ExportFormatDialog::slotBtnCloseClicked);
	connect(ui->Btn_Choose, &QPushButton::clicked, this, &ExportFormatDialog::slotBtnChooseClicked);
	connect(ui->Btn_Export, &QPushButton::clicked, this, &ExportFormatDialog::slotBtnExportClicked);
}

bool ExportFormatDialog::ConvertToDcm(const QString& inputPath, const QString& outputPath)
{
#if 0
	DcmFileFormat fileformat;
	OFCondition status = fileformat.loadFile(inputPath.toLocal8Bit().data());
	if (status.bad()) {
		qWarning() << "Error loading file:" << status.text();
		return false;
	}

	status = fileformat.saveFile(outputPath.toLocal8Bit().data(), EXS_LittleEndianExplicit);
	if (status.bad()) {
		qWarning() << "Error saving DCM file:" << status.text();
		return false;
	}

	return true;
#endif
	// 1. 使用Qt加载TIFF图像
	QImage image(inputPath);
	if (image.isNull()) 
	{
		return false;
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
	dataset->putAndInsertString(DCM_PatientName, "Anonymous");
	dataset->putAndInsertUint16(DCM_Rows, grayImage.height());
	dataset->putAndInsertUint16(DCM_Columns, grayImage.width());
	dataset->putAndInsertUint16(DCM_BitsAllocated, 8);
	dataset->putAndInsertUint16(DCM_BitsStored, 8);
	dataset->putAndInsertUint16(DCM_HighBit, 7);
	dataset->putAndInsertUint16(DCM_PixelRepresentation, 0);
	dataset->putAndInsertString(DCM_PhotometricInterpretation, "MONOCHROME2");
	dataset->putAndInsertUint16(DCM_SamplesPerPixel, 1);
	dataset->putAndInsertString(DCM_StudyDate, "20250525");
	dataset->putAndInsertString(DCM_PatientID, "20250525");
	dataset->putAndInsertString(DCM_StudyInstanceUID, "20250525");
	dataset->putAndInsertString(DCM_SeriesInstanceUID, "20250525");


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
	OFCondition status = fileformat.saveFile(outputPath.toLocal8Bit().data(), EXS_LittleEndianExplicit);
	if (status.bad())
		return false;
	

	return true;
}

void ExportFormatDialog::ConvertDicomToImage(const QString& inDirPath, const QString& outDirPath, int id)
{
	QDir dir(inDirPath);
	if (!dir.exists()) 
		return;
	
	// 获取所有TIFF文件
	QStringList filters;
	filters << "*.tiff";
	QStringList tiffFiles = dir.entryList(filters, QDir::Files);

	foreach(const QString & tiffFile, tiffFiles)
	{
		QFileInfo fileInfo(tiffFile);
		QString baseName = fileInfo.baseName();
		QString inputPath = dir.filePath(tiffFile);

		if (id == 1)
		{
			//转换为PNG
			TIFF* tif = TIFFOpen(inputPath.toLocal8Bit().constData(), "r");
			if (!tif)
				return;

			uint32 width, height;
			uint16 bitsPerSample, samplesPerPixel, photometric;
			// 获取图像参数
			TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width);
			TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height);
			TIFFGetField(tif, TIFFTAG_BITSPERSAMPLE, &bitsPerSample);
			TIFFGetField(tif, TIFFTAG_SAMPLESPERPIXEL, &samplesPerPixel);
			TIFFGetField(tif, TIFFTAG_PHOTOMETRIC, &photometric);
			// 读取图像数据
			tmsize_t scanlineSize = TIFFScanlineSize(tif);
			uint32* raster = (uint32*)_TIFFmalloc(width * height * sizeof(uint32));
			if (!raster)
			{
				TIFFClose(tif);
				return;
			}

			if (!TIFFReadRGBAImage(tif, width, height, raster, 0))
			{
				_TIFFfree(raster);
				TIFFClose(tif);
				return;
			}

			// 转换为QImage
			QImage image(width, height, QImage::Format_ARGB32);
			for (uint32 y = 0; y < height; y++)
			{
				uint32* row = &raster[(height - y - 1) * width];
				for (uint32 x = 0; x < width; x++) 
				{
					uint32 pixel = row[x];
					image.setPixel(x, y, qRgba(
						TIFFGetR(pixel),
						TIFFGetG(pixel),
						TIFFGetB(pixel),
						TIFFGetA(pixel)
					));
				}
			}

			// 清理资源
			_TIFFfree(raster);
			TIFFClose(tif);

			// 保存为PNG
			if (!image.save(outDirPath + "/" + baseName + ".png", "PNG"))
				return;
		
		}
		else if (id == 2)
		{
			//转换为JPG
			TIFF* tif = TIFFOpen(inputPath.toLocal8Bit().constData(), "r");
			if (!tif)
				return;

			uint32 width, height;
			uint16 bitsPerSample, samplesPerPixel, photometric;
			// 获取图像参数
			TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width);
			TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height);
			TIFFGetField(tif, TIFFTAG_BITSPERSAMPLE, &bitsPerSample);
			TIFFGetField(tif, TIFFTAG_SAMPLESPERPIXEL, &samplesPerPixel);
			TIFFGetField(tif, TIFFTAG_PHOTOMETRIC, &photometric);
			// 读取图像数据
			tmsize_t scanlineSize = TIFFScanlineSize(tif);
			uint32* raster = (uint32*)_TIFFmalloc(width * height * sizeof(uint32));
			if (!raster)
			{
				TIFFClose(tif);
				return;
			}

			if (!TIFFReadRGBAImage(tif, width, height, raster, 0))
			{
				_TIFFfree(raster);
				TIFFClose(tif);
				return;
			}

			// 转换为QImage
			QImage image(width, height, QImage::Format_ARGB32);
			for (uint32 y = 0; y < height; y++) {
				uint32* row = &raster[(height - y - 1) * width];
				for (uint32 x = 0; x < width; x++) {
					uint32 pixel = row[x];
					image.setPixel(x, y, qRgba(
						TIFFGetR(pixel),
						TIFFGetG(pixel),
						TIFFGetB(pixel),
						TIFFGetA(pixel)
					));
				}
			}

			// 清理资源
			_TIFFfree(raster);
			TIFFClose(tif);

			// 保存为PNG
			if (!image.save(outDirPath + "/" + baseName + ".jpg", "JPG"))
				return;

		}
		else if (id == 3)
		{
			// 3. 保持为TIFF (复制文件)
			QFile::copy(inputPath, outDirPath + "/" + tiffFile);
		}
		else if (id == 4)
		{
			// 4. 转换为PDF 
			TIFF* tiff = TIFFOpen(inputPath.toLocal8Bit().constData(), "r");
			if (!tiff)
				return;

			QString pdfPath = outDirPath + "/" + baseName + ".pdf";
			QPdfWriter pdfWriter(pdfPath);
			pdfWriter.setResolution(100);
			QPainter painter(&pdfWriter);

			uint32 width, height;
			do {
				TIFFGetField(tiff, TIFFTAG_IMAGEWIDTH, &width);
				TIFFGetField(tiff, TIFFTAG_IMAGELENGTH, &height);

				// 读取TIFF图像数据
				uint32* raster = (uint32*)_TIFFmalloc(width * height * sizeof(uint32));
				if (!raster) {
					TIFFClose(tiff);
					return;
				}

				if (!TIFFReadRGBAImage(tiff, width, height, raster, 0)) {
					_TIFFfree(raster);
					TIFFClose(tiff);
					return;
				}

				// 转换为QImage
				//QImage image(width, height, QImage::Format_ARGB32);
				//for (uint32 y = 0; y < height; y++)
				//{
				//	QRgb* scanLine = (QRgb*)image.scanLine(y);
				//	for (uint32 x = 0; x < width; x++)
				//	{
				//		uint32 color = raster[y * width + x];
				//		scanLine[x] = qRgba(TIFFGetR(color), TIFFGetG(color), TIFFGetB(color), TIFFGetA(color));
				//	}
				//}
				QImage image(width, height, QImage::Format_ARGB32);
				for (uint32 y = 0; y < height; y++)
				{
					QRgb* scanLine = (QRgb*)image.scanLine(y);
					uint32* tiffLine = &raster[(height - y - 1) * width];
					for (uint32 x = 0; x < width; x++)
					{
						uint32 color = tiffLine[x];
						scanLine[x] = qRgba(TIFFGetR(color), TIFFGetG(color), TIFFGetB(color), TIFFGetA(color));
					}
				}

				// 写入PDF
				pdfWriter.setPageSize(QPageSize(image.size(), QPageSize::Point));
				painter.drawImage(QRect(0, 0, width, height), image);
				if (!TIFFReadDirectory(tiff))
				{
					break;
				}
				pdfWriter.newPage();

				_TIFFfree(raster);
			} while (true);

			painter.end();
			TIFFClose(tiff);

		}
		else if (id == 5)
		{
			// 5. 转换为DCM格式
			ConvertToDcm(inputPath, outDirPath + "/" + baseName + ".dcm");
		}

	}
}

int ExportFormatDialog::CurrentIsDenois(ExamRecord record)
{
	// 获取基础路径
	QString basePath = record.original_file_path;

	QDir originalDir(basePath + "/original");
	QDir calibrat3DDir(basePath + "/calibrat3D");
	QDir denoisedDir(basePath + "/denoising");
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << record.mode_id;
		return false;
	}
	ExamItem itemImage = *itemPtr;
	if (itemImage.mode == "3D" && itemImage.bscan_repeat == 3) // OCTA
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取两个目录下的TIFF文件数量
			int calibrat3DCount = calibrat3DDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3; // /denoising
			}
			if (originalDir.exists() && calibrat3DDir.exists())
			{
				if (originalCount == calibrat3DCount && calibrat3DCount != 0)
				{
					return 2; // /calibrat
				}
			}
			return 0; // /original
		}
	}
	else if ((itemImage.mode == "3D" && itemImage.bscan_repeat == 1) || itemImage.mode != "3D" || itemImage.name.contains(tr("栅格"))) // 非OCTA
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取两个目录下的TIFF文件数量
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3; // /denoising
			}
		}

		return 0; // /original
	}
	else
	{
		return 0; // /original
	}
}

QString ExportFormatDialog::SelectImagePath(ExamRecord record)
{
	QString basePath = "";
	if (CurrentIsDenois(record) == 0)
	{
		basePath = "/original";
	}
	else if (CurrentIsDenois(record) == 1)
	{
		basePath = "/calibratDenoised3D";
	}
	else if (CurrentIsDenois(record) == 2)
	{
		basePath = "/calibrat3D";
	}
	else if (CurrentIsDenois(record) == 3)
	{
		basePath = "/denoising";
	}
	return basePath;
}

void ExportFormatDialog::slotBtnCloseClicked()
{
	close();
}

void ExportFormatDialog::slotBtnChooseClicked()
{
	QString dirPath = QFileDialog::getExistingDirectory(
		nullptr, 
		"Select the folder",
		QDir::homePath(),
		QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
	);
	ui->label_path->setText(dirPath);
}

void ExportFormatDialog::slotBtnExportClicked()
{
	auto DirPath = ui->label_path->text();
	if (DirPath.isEmpty())
		return;

	auto record = ExamRecordManager::GetInstance()->getRecordById(m_RecordId);

	auto id = ui->buttonGroup->checkedId();
	
	//auto basePath = CurrentIsDenois(*record) ? "/calibratDenoised3D" : "/original";

	ConvertDicomToImage(record->original_file_path + SelectImagePath(*record), DirPath, id);
}
