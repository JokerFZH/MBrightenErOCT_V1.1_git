#pragma once

#ifdef EXTSYSINTEGRATION_EXPORTS
#define DicomIntegrationAPIDLL __declspec(dllexport) 
#else
#define DicomIntegrationAPIDLL __declspec(dllimport) 
#endif

class DicomIntegrationAPIDLL DicomIntegration
{
public:
    int SaveFile(unsigned char* data, int cols, int rows);
};

