#include "vtkOCTDataReader.h"
#include "vtkObjectFactory.h"

#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkSmartPointer.h"
#include "vtkInformationVector.h"
#include "vtkInformation.h"
#include "vtkStreamingDemandDrivenPipeline.h"
#include "vtkPolyData.h"
#include "vtkOBJReader.h"
#include "vtkPolyDataToImageStencil.h"
#include "vtkDataArray.h"
#include "vtkImageStencil.h"
#include "vtkSphereSource.h"
#include "vtkPNGReader.h"
#include "OCTDataRead.h"
#include "windows.h"

#include <vtkStringArray.h>

#include "WaitTimeDialog.h"

#include <QApplication>
#include <QtConcurrent>

#include <QFutureWatcher>
#include <QTimer>
#include <QEventLoop>
#include <QThread>

#include <atomic>

#include <unordered_map>             
#include <string>           
#include <vector>           
#include <memory>   

#include <tuple>
#include <omp.h> 


using namespace std;
#define   HeadLen  256
#define PROCESS_NAME  L"OCTTOOL_MemoryShare"  //访问地址的标志，类似于字典中的key

vtkStandardNewMacro(vtkOCTDataReader);

// OpenMP支持
std::unordered_map<std::string, vtkSmartPointer<vtkImageData>> vtkOCTDataReader::s_fileCache;

#ifdef _OPENMP
#include <omp.h>
#else
// OpenMP模拟函数
inline int omp_get_max_threads() { return 1; }
inline void omp_set_num_threads(int) {}
#endif

void vtkOCTDataReader::SetReadertype(int type)
{
    m_Type = type;
}

vtkOCTDataReader::vtkOCTDataReader()
{
    objSource = nullptr;
    m_Type = 0;
    m_dataLoaded = false;

    // 初始化加载控制变量
    m_loadingCanceled = false;
    m_isLoading = false;
    m_loadedFileCount = 0;
    m_totalFileCount = 0;
    
}

vtkOCTDataReader::~vtkOCTDataReader()
{
    // 确保加载取消
    CancelLoading();
    
}

// 实现加载控制方法
void vtkOCTDataReader::CancelLoading()
{
    m_loadingCanceled = true;
    m_isLoading = false;
}

bool vtkOCTDataReader::IsLoading() const
{
    return m_isLoading;
}

double vtkOCTDataReader::GetLoadingProgress() const
{
    if (m_totalFileCount == 0) return 0.0;
    return static_cast<double>(m_loadedFileCount) / m_totalFileCount;
}

void vtkOCTDataReader::SetYOffsetYInter(const std::vector<double>& offsets)
{
    m_offset_y_inter = offsets;
    this->Modified();
}

int vtkOCTDataReader::RequestInformation(vtkInformation* vtkNotUsed(request),vtkInformationVector** vtkNotUsed(inputVector),vtkInformationVector* outputVector)
{
    auto num = outputVector->GetNumberOfInformationObjects();

    vtkInformation* outInfo = outputVector->GetInformationObject(0);
    
    if (m_Type == 0)
    {
        auto fileNames = this->GetFileNames();
        if (!fileNames)
            return 0;

        std::string strFileName = fileNames->GetValue(0);
        auto fileNumber = fileNames->GetNumberOfValues();

        if (strFileName.find(".obj") != strFileName.npos)
        {
            initDataInfo();
        }
        else if (strFileName.find("OCTTOOL_MemoryShare") != strFileName.npos)
        {
            do {
                //打开共享的文件对象
                HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
                //判断句柄是否存在
                if (hFileMap_Handle == NULL)
                {
                    //initDataInfo();
                    return 1;
                }
                LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
                if (lpBase == NULL)
                {
                    // initDataInfo();
                    return 1;
                }
                int* head = (int*)lpBase;
                this->DataExtent[0] = 0;
                this->DataExtent[1] = head[0] - 1;
                this->DataExtent[2] = 0;
                this->DataExtent[3] = head[1] - 1;
                this->DataExtent[4] = 0;
                this->DataExtent[5] = head[2] - 1;


                DataSpacing[0] = 1;
                DataSpacing[1] = 1;
                DataSpacing[2] = 1;

                DataOrigin[0] = 0;
                DataOrigin[1] = 0;
                DataOrigin[2] = 0;

                UnmapViewOfFile(lpBase);
                CloseHandle(hFileMap_Handle);

            } while (false);
        }
        else if (strFileName.find(".tif") != strFileName.npos)
        {
            unsigned int cols, rows, k;
            OCTDataRead::GetTiffInfo(strFileName, cols, rows, k);

            this->DataExtent[0] = 0;
            this->DataExtent[1] = cols - 1;
            this->DataExtent[2] = 0;
            this->DataExtent[3] = rows - 1;
            this->DataExtent[4] = 0;
            this->DataExtent[5] = fileNumber - 1;


            DataSpacing[0] = 1;
            DataSpacing[1] = 1;
            DataSpacing[2] = 1;

            DataOrigin[0] = 0;
            DataOrigin[1] = 0;
            DataOrigin[2] = 0;
        }
        else
        {
            initDataInfo();
        }
        //DataScalarType = VTK_UNSIGNED_CHAR;
        //NumberOfScalarComponents = 1;//
        //outInfo->Set(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT(), this->DataExtent, 6);
        //outInfo->Set(vtkDataObject::SPACING(), this->DataSpacing, 3);
        //outInfo->Set(vtkDataObject::ORIGIN(), this->DataOrigin, 3);
        //outInfo->Set(vtkDataObject::DIRECTION(), this->DataDirection, 9);
        //vtkDataObject::SetPointDataActiveScalarInfo(
        //    outInfo, this->DataScalarType, this->NumberOfScalarComponents);
    }
    else if(m_Type == 1)
    {
        std::string strFileName = this->GetFileName();

        if (strFileName.find(".obj") != strFileName.npos)
        {
            initDataInfo();
        }
        else if (strFileName.find("OCTTOOL_MemoryShare") != strFileName.npos)
        {
            do {
                //打开共享的文件对象
                HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
                //判断句柄是否存在
                if (hFileMap_Handle == NULL)
                {
                    //initDataInfo();
                    return 1;
                }
                LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
                if (lpBase == NULL)
                {
                    // initDataInfo();
                    return 1;
                }
                int* head = (int*)lpBase;
                this->DataExtent[0] = 0;
                this->DataExtent[1] = head[0] - 1;
                this->DataExtent[2] = 0;
                this->DataExtent[3] = head[1] - 1;
                this->DataExtent[4] = 0;
                this->DataExtent[5] = head[2] - 1;


                DataSpacing[0] = 1;
                DataSpacing[1] = 1;
                DataSpacing[2] = 1;

                DataOrigin[0] = 0;
                DataOrigin[1] = 0;
                DataOrigin[2] = 0;

                UnmapViewOfFile(lpBase);
                CloseHandle(hFileMap_Handle);

            } while (false);
        }
        else if (strFileName.find(".tif") != strFileName.npos)
        {
            unsigned int cols, rows, k;
            OCTDataRead::GetTiffInfo(strFileName, cols, rows, k);

            this->DataExtent[0] = 0;
            this->DataExtent[1] = cols - 1;
            this->DataExtent[2] = 0;
            this->DataExtent[3] = rows - 1;
            this->DataExtent[4] = 0;
            this->DataExtent[5] = k - 1;


            DataSpacing[0] = 1;
            DataSpacing[1] = 1;
            DataSpacing[2] = 1;

            DataOrigin[0] = 0;
            DataOrigin[1] = 0;
            DataOrigin[2] = 0;
        }
        else if (strFileName.find(".png") != strFileName.npos)
        {
            vtkSmartPointer<vtkPNGReader> pngReader = vtkSmartPointer<vtkPNGReader>::New();
            pngReader->SetFileName(strFileName.c_str());
            pngReader->UpdateInformation();

            int* dims = pngReader->GetOutputInformation(0)->Get(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT());

            this->DataExtent[0] = 0;
            this->DataExtent[1] = dims[1];
            this->DataExtent[2] = 0;
            this->DataExtent[3] = dims[3];
            this->DataExtent[4] = 0;
            this->DataExtent[5] = 0;


            DataSpacing[0] = 1;
            DataSpacing[1] = 1;
            DataSpacing[2] = 1;

            DataOrigin[0] = 0;
            DataOrigin[1] = 0;
            DataOrigin[2] = 0;
        }
        else
        {
            initDataInfo();
        }
    }
   
    DataScalarType = VTK_UNSIGNED_CHAR;
    NumberOfScalarComponents = 1;//
    outInfo->Set(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT(), this->DataExtent, 6);
    outInfo->Set(vtkDataObject::SPACING(), this->DataSpacing, 3);
    outInfo->Set(vtkDataObject::ORIGIN(), this->DataOrigin, 3);
    outInfo->Set(vtkDataObject::DIRECTION(), this->DataDirection, 9);
    vtkDataObject::SetPointDataActiveScalarInfo(outInfo, this->DataScalarType, this->NumberOfScalarComponents);

    //outInfo->Set(CAN_PRODUCE_SUB_EXTENT(), 1);
    return 1;
}

void vtkOCTDataReader::initDataInfo()
{
    double bounds[6];

    if (objSource == nullptr)
    {
        objSource = vtkSmartPointer<vtkOBJReader>::New();
        objSource->SetFileName(GetFileName());
        objSource->Update();
    }

    objSource->GetOutput()->GetBounds(bounds);

    DataSpacing[0] = 0.3;
    DataSpacing[1] = 0.3;
    DataSpacing[2] = 0.3;

    DataOrigin[0] = bounds[0] + DataSpacing[0] / 2;
    DataOrigin[1] = bounds[2] + DataSpacing[1] / 2;
    DataOrigin[2] = bounds[4] + DataSpacing[2] / 2;

    //compute dimensions
    int dim[3];
    for (int i = 0; i < 3; ++i) {
        dim[i] = static_cast<int>(ceil((bounds[i * 2 + 1] - bounds[i * 2]) / DataSpacing[i]));
    }
    this->DataExtent[0] = 0;
    this->DataExtent[1] = dim[0] - 1;
    this->DataExtent[2] = 0;
    this->DataExtent[3] = dim[1] - 1;
    this->DataExtent[4] = 0;
    this->DataExtent[5] = dim[2] - 1;
}

vtkSmartPointer<vtkImageData> vtkOCTDataReader::polyDataToImageData(vtkSmartPointer<vtkPolyData> polydata, vtkSmartPointer<vtkImageData> imageData)
{

    double spacing[3];
    imageData->GetSpacing(spacing);
    double origin[3];
    imageData->GetOrigin(origin);


    //polygonal data --> image stencil:
    vtkSmartPointer<vtkPolyDataToImageStencil> pdtoImageStencil = vtkSmartPointer<vtkPolyDataToImageStencil>::New();
    pdtoImageStencil->SetInputData(polydata);
    pdtoImageStencil->SetOutputOrigin(origin);
    pdtoImageStencil->SetOutputSpacing(spacing);
    pdtoImageStencil->SetOutputWholeExtent(imageData->GetExtent());
    pdtoImageStencil->Update();

    //cut the corresponding white image and set the background:
    vtkSmartPointer<vtkImageStencil> imageStencil = vtkSmartPointer<vtkImageStencil>::New();
    imageStencil->SetInputData(imageData);
    imageStencil->SetStencilConnection(pdtoImageStencil->GetOutputPort());
    //imageStencil->ReverseStencilOff();
    //realse yu debug 版本不一致
    imageStencil->ReverseStencilOn();
    imageStencil->SetBackgroundValue(0xff);
    imageStencil->Update();

    imageData->DeepCopy(imageStencil->GetOutput());
    imageData->SetSpacing(1, 1, 1);
    imageData->SetOrigin(0, 0, 0);
    return imageData;
}

void vtkOCTDataReader::ExecuteDataWithInformation(vtkDataObject* output, vtkInformation* outInfo)
{
    vtkImageData* ReaderImageData = this->AllocateOutputData(output, outInfo);

    if (m_Type == 0)
    { 
        auto fileNames = this->GetFileNames();
        if (!fileNames)
            return;

        std::vector<std::string> fileVec;
        for (int i = 0; i < fileNames->GetNumberOfValues(); i++)
        {
            fileVec.push_back(fileNames->GetValue(i));
        }

        // 检查是否已经加载过相同的数据
        if (m_dataLoaded && m_cachedFileVec == fileVec && m_cachedImageData)
        {
            // 直接复制缓存的数据
            ReaderImageData->DeepCopy(m_cachedImageData);
            return;
        }

        std::string strFileName = fileNames->GetValue(0);
        if (strFileName.find(".tif") != strFileName.npos)
        {

            // 重入保护：避免 VTK 管线重复调度或 processEvents 导致的二次进入
            static std::atomic_bool s_isTiffLoading(false);
            if (s_isTiffLoading.exchange(true))
            {
                // 已在加载中：直接使用缓存或返回
                return;
            }

            struct FlagReset { std::atomic_bool* p; ~FlagReset() { p->store(false); } } _flagReset{ &s_isTiffLoading };

            // 准备加载
            OCTDataRead::ReadyLoadTiff(fileVec, ReaderImageData);
            size_t offset = 0;
            const int batchSize = 20;
            // 设置加载状态 
            m_loadingCanceled = false;
            m_isLoading = true;
            m_loadedFileCount = 0;
            m_totalFileCount = fileVec.size();

            // 只执行一次加载

            //for (int i = 0; i < fileVec.size(); i++)
            //{
            //    OCTDataRead::LoadTiffToVolume(fileVec[i], ReaderImageData, offset);
            //    //offset = offset;
            //    if ((i + 1) % batchSize == 0 || i == fileVec.size() - 1)
            //    {
            //        QApplication::processEvents();
            //    }
            //}

            // 预先计算所有文件的偏移量
            std::vector<size_t> fileOffsets(fileVec.size());
            size_t currentOffset = 0;
            for (int i = 0; i < fileVec.size(); i++) {
                unsigned int w, h, frames;
                OCTDataRead::GetTiffInfo(fileVec[i], w, h, frames);
                fileOffsets[i] = currentOffset;
                currentOffset += w * h * frames;
            }

            // 使用 OpenMP 并行处理文件
//#pragma omp parallel for schedule(dynamic)
//            for (int i = 0; i < fileVec.size(); i++)
//            {
//                size_t offset = fileOffsets[i];
//                OCTDataRead::LoadTiffToVolume(fileVec[i], ReaderImageData, offset);
//
//                // 只在主线程处理GUI事件
//                if (omp_get_thread_num() == 0 && ((i + 1) % batchSize == 0 || i == fileVec.size() - 1))
//                {
//                    QApplication::processEvents();
//                }
//            }
//
//            // 缓存数据
//            m_cachedFileVec = fileVec;
//            m_cachedImageData = vtkSmartPointer<vtkImageData>::New();
//            m_cachedImageData->DeepCopy(ReaderImageData);
//            m_dataLoaded = true;
//
//            int ddd = 0;
            QFuture<void> loadingFuture = QtConcurrent::run([this, fileVec, fileOffsets, ReaderImageData]() {
                try {
                    // 在工作线程中使用OpenMP并行处理
#ifdef _OPENMP
                    int availableThreads = omp_get_max_threads();
                    int workerThreads = std::max(1, availableThreads - 1);
                    omp_set_num_threads(workerThreads);

#pragma omp parallel for schedule(dynamic)
#endif
                    for (int i = 0; i < fileVec.size(); i++) {
                        // 检查取消状态
                        if (m_loadingCanceled.load(std::memory_order_relaxed)) {
#ifdef _OPENMP
                            continue; // OpenMP中不能直接break整个并行循环
#else
                            break;
#endif
                        }

                        /*size_t offset = fileOffsets[i];
                        OCTDataRead::LoadTiffToVolume(fileVec[i], ReaderImageData, offset);*/
                        size_t offset = fileOffsets[i];

                        double yoff = 0.0;
                        if (i < (int)m_offset_y_inter.size())
                        {
                            yoff = m_offset_y_inter[i];
                        }
                        int yoff_px = static_cast<int>(std::llround(yoff));
                        OCTDataRead::LoadTiffToVolumeWithYOffset(fileVec[i], ReaderImageData, offset, -yoff_px);

                        // 使用标准的原子增加操作
                        m_loadedFileCount.fetch_add(1, std::memory_order_relaxed);
                    }

                    if (!m_loadingCanceled) {
                        m_cachedFileVec = fileVec;
                        m_cachedImageData = vtkSmartPointer<vtkImageData>::New();
                        m_cachedImageData->DeepCopy(ReaderImageData);
                        m_dataLoaded = true;
                    }
                }
                catch (...) {
                    m_loadingCanceled = true;
                }

                m_isLoading = false;
                });

            // 创建GUI更新定时器和事件循环
            QFutureWatcher<void> watcher;
            watcher.setFuture(loadingFuture);

            QEventLoop loop;
            QObject::connect(&watcher, &QFutureWatcher<void>::finished, &loop, &QEventLoop::quit);

            // 在栈上创建GUI更新定时器
            QTimer guiTimer;
            guiTimer.setInterval(16); // 60 FPS
            QObject::connect(&guiTimer, &QTimer::timeout, []() {
                QApplication::processEvents();
                });
            guiTimer.start();

            // 非阻塞等待加载完成
            while (!watcher.isFinished()) {
                loop.processEvents(QEventLoop::AllEvents);
                QThread::msleep(10); // 短暂睡眠避免CPU占用过高

                // 检查取消状态
                if (m_loadingCanceled) {
                    break;
                }
            }

            // 停止GUI定时器
            guiTimer.stop();

            // 处理最终GUI事件
            QApplication::processEvents();

            if (m_loadingCanceled) {
                // 清理被取消的加载
                ReaderImageData->Initialize();
            }

        }
        else if (strFileName.find("OCTTOOL_MemoryShare") != strFileName.npos)
        {
            //打开共享的文件对象
            HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
            //判断句柄是否存在
            if (hFileMap_Handle == NULL)
            {
                // polyDataToImageData(objSource->GetOutput(), ReaderImageData);
                return;
            }
            LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
            if (lpBase == NULL)
            {
                //polyDataToImageData(objSource->GetOutput(), ReaderImageData);
                return;
            }
            int* head = (int*)lpBase;
            int dim[3];
            ReaderImageData->GetDimensions(dim);
            memcpy(ReaderImageData->GetScalarPointer(), (char*)lpBase + HeadLen, ((unsigned long long)  dim[0]) * dim[1] * dim[2]);
            UnmapViewOfFile(lpBase);
            CloseHandle(hFileMap_Handle);
            ReaderImageData->Modified();
        }
    }
    else if (m_Type == 1)
    {
        std::string strFileName = this->GetFileName();
        if (strFileName.find(".obj") != strFileName.npos)
        {
            polyDataToImageData(objSource->GetOutput(), ReaderImageData);
        }
        else if (strFileName.find(".tif") != strFileName.npos)
        {
            OCTDataRead::GetTiffData(strFileName, ReaderImageData);
            //OCTDataRead::LoadMultipleTiffsToVolume(fileVec, ReaderImageData);
        }
        else if (strFileName.find(".png") != strFileName.npos)
        {
            vtkSmartPointer<vtkPNGReader> pngReader = vtkSmartPointer<vtkPNGReader>::New();
            pngReader->SetFileName(strFileName.c_str());
            pngReader->Update();
            ReaderImageData->DeepCopy(pngReader->GetOutput());
        }
        else if (strFileName.find("OCTTOOL_MemoryShare") != strFileName.npos)
        {
            //打开共享的文件对象
            HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
            //判断句柄是否存在
            if (hFileMap_Handle == NULL)
            {
                // polyDataToImageData(objSource->GetOutput(), ReaderImageData);
                return;
            }
            LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
            if (lpBase == NULL)
            {
                //polyDataToImageData(objSource->GetOutput(), ReaderImageData);
                return;
            }
            int* head = (int*)lpBase;
            int dim[3];
            ReaderImageData->GetDimensions(dim);
            memcpy(ReaderImageData->GetScalarPointer(), (char*)lpBase + HeadLen, ((unsigned long long)  dim[0]) * dim[1] * dim[2]);
            UnmapViewOfFile(lpBase);
            CloseHandle(hFileMap_Handle);
            ReaderImageData->Modified();
        }
    }
}