#include "AwgTrigApi.h"

#if  SDOCT
#include "AwgTrig.h"
#include "AwgTrigArt9312N.h"
#elif EOCT
#include "AwgTrigEOCT.h"
#endif //  SDOCT


AwgTrigApi::AwgTrigApi(std::string boardType)
{
    m_awg = NULL;
#if  SDOCT
    if (boardType == "NI-PCI-6711")
    {
        m_awg = new AwgTrig();
    }
    else if (boardType == "Art-PCI-9312N")
    {
        m_awg = new AwgTrigArt9312N();
    }
#elif EOCT
    m_awg = new AwgTrigEOCT();
#endif
};
//AwgTrigApi::AwgTrigApi(DacCalibration pDacCali) 
//{
//    AwgTrigApi();
//    m_awg->setAwgCard(pDacCali, 0);
//
//};

AwgTrigApi::~AwgTrigApi()
{
    if (m_awg != NULL) delete m_awg;
}