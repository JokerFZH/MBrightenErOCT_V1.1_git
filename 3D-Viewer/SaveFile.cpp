#include "SaveFile.h"
#include <vtkImageData.h>
#include <string.h>
using namespace std;

#include "tiffio.h"
bool writeLibTiff(string m_filename, string fileType, uchar* data, int dims[3])
{
    // do NOT put "wb" as the mode, because the b means "big endian" mode, not "binary" mode.
    // http://www.remotesensing.org/libtiff/man/TIFFOpen.3tiff.html
    TIFF* pTiffHandle = TIFFOpen(m_filename.c_str(), fileType.c_str());
    if (!pTiffHandle)
    {
        return false;
    }
    // defaults for now, maybe base them on params in the future
    int   compression = COMPRESSION_LZW;// COMPRESSION_LZW;  COMPRESSION_NONE
    int   predictor = PREDICTOR_HORIZONTAL;// PREDICTOR_HORIZONTAL;

    // readParam(params, TIFFTAG_COMPRESSION, compression);
     //readParam(params, TIFFTAG_PREDICTOR, predictor);

    for (size_t i = 0; i < dims[2]; i++)
    {
        //Mat img = imgs[i];

        uchar* dataOne = data + dims[0] * dims[1] * i;
        int channels = 1;
        int width = dims[0], height = dims[1];
        int depth = 0;

        int bitsPerChannel = 8;


        const int bitsPerByte = 8;
        size_t fileStep = (width * channels * bitsPerChannel) / bitsPerByte;

        int rowsPerStrip = (int)((1 << 13) / fileStep);
        // readParam(params, TIFFTAG_ROWSPERSTRIP, rowsPerStrip);

        if (rowsPerStrip < 1)
            rowsPerStrip = 1;

        if (rowsPerStrip > height)
            rowsPerStrip = height;

        int   colorspace = channels > 1 ? PHOTOMETRIC_RGB : PHOTOMETRIC_MINISBLACK;

        if (!TIFFSetField(pTiffHandle, TIFFTAG_IMAGEWIDTH, width)
            || !TIFFSetField(pTiffHandle, TIFFTAG_IMAGELENGTH, height)
            || !TIFFSetField(pTiffHandle, TIFFTAG_BITSPERSAMPLE, bitsPerChannel)
            || !TIFFSetField(pTiffHandle, TIFFTAG_COMPRESSION, compression)
            || !TIFFSetField(pTiffHandle, TIFFTAG_PHOTOMETRIC, colorspace)
            || !TIFFSetField(pTiffHandle, TIFFTAG_SAMPLESPERPIXEL, channels)
            || !TIFFSetField(pTiffHandle, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG)
            // || !TIFFSetField(pTiffHandle, TIFFTAG_ROWSPERSTRIP, rowsPerStrip)   //保存此格式，现在读取存在问题
            || !TIFFSetField(pTiffHandle, TIFFTAG_PREDICTOR, predictor)
            )
        {
            TIFFClose(pTiffHandle);
            return false;
        }

        // row buffer, because TIFFWriteScanline modifies the original data!
        size_t scanlineSize = TIFFScanlineSize(pTiffHandle);
        // AutoBuffer<uchar> _buffer(scanlineSize + 32);
        uchar* buffer = new uchar[scanlineSize + 32];
        if (!buffer)
        {
            TIFFClose(pTiffHandle);
            return false;
        }

        for (int y = 0; y < height; ++y)
        {
            switch (channels)
            {
            case 1:
            {
                memcpy(buffer, dataOne + dims[0] * y, scanlineSize);
                break;
            }
            default:
            {
                TIFFClose(pTiffHandle);
                return false;
            }
            }

            int writeResult = TIFFWriteScanline(pTiffHandle, buffer, y, 0);
            if (writeResult != 1)
            {
                TIFFClose(pTiffHandle);
                return false;
            }
        }
        TIFFWriteDirectory(pTiffHandle);
    }
    TIFFClose(pTiffHandle);
    return true;
}


SaveFile::SaveFile(QObject* parent) : QThread(parent)
{

}
void SaveFile::run()
{
    int dims[3];
    m_imageData->GetDimensions(dims);
    writeLibTiff(m_FileName.toStdString(), "w", (uchar*)m_imageData->GetScalarPointer(), dims);
}