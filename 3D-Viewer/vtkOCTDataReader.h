#pragma once
#include <vtkImageReader.h>
#include "vtkSmartPointer.h"

#include <unordered_map>              
#include <string>           
#include <vector>           
#include <atomic>   

class vtkPolyData;
class vtkSphereSource;
class vtkOBJReader;

class vtkOCTDataReader : public vtkImageReader
{
public:
    static vtkOCTDataReader* New();
    //vtkTypeMacro(vtkOCTDataReader, vtkImageAlgorithm);
    vtkTypeMacro(vtkOCTDataReader, vtkImageReader);
    //void PrintSelf(ostream& os, vtkIndent indent) override;


    /**
     * Reads the DEM Type A record to compute the extent, origin and
     * spacing of the image data. The number of scalar components is set
     * to 1 and the output scalar type is VTK_FLOAT.
     */

    void SetReadertype(int type);

    // 加载控制方法 
    void CancelLoading();
    bool IsLoading() const;
    double GetLoadingProgress() const;

    void SetYOffsetYInter(const std::vector<double>& offsets);

protected:
    vtkOCTDataReader();
    ~vtkOCTDataReader() override;

    int RequestInformation(vtkInformation* request, vtkInformationVector** inputVector,
        vtkInformationVector* outputVector) override;

    void ExecuteDataWithInformation(vtkDataObject* out, vtkInformation* outInfo) override;

private:
    vtkOCTDataReader(const vtkOCTDataReader&) = delete;
    void operator=(const vtkOCTDataReader&) = delete;

    vtkSmartPointer <vtkOBJReader>  objSource;
    vtkSmartPointer<vtkImageData> polyDataToImageData(vtkSmartPointer<vtkPolyData> polydata, vtkSmartPointer<vtkImageData> imageData);
    void initDataInfo();

    // 加载控制相关成员变量
    std::atomic<bool> m_loadingCanceled;
    std::atomic<bool> m_isLoading;
    std::atomic<int> m_loadedFileCount;
    int m_totalFileCount;
    

    //标识多张 单张
    int m_Type;

    std::vector<std::string> m_cachedFileVec;
    vtkSmartPointer<vtkImageData> m_cachedImageData;
    bool m_dataLoaded;

    // 缓存相关变量
    static std::unordered_map<std::string, vtkSmartPointer<vtkImageData>> s_fileCache;
    
    std::vector<double> m_offset_y_inter;
};

