#include "businessCtrl.h"


businessCtrl::businessCtrl()
{
    m_pOCTCtrl = new Controller();

    m_pOCTCtrl->getPreviewV3("", "3D");
}