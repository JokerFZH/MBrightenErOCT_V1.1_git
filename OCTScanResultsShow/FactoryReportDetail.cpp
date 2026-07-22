#include "FactoryReportDetail.h"
#include "ReportTiffView.h"
#include "SingleEnfaceDetail.h"

ReportDetailBase* FactoryReportDetail::CreateReportDetail(std::string type, QWidget* parent)
{
    if (type == "ReportTiffView")
    {
        return new ReportTiffView(parent);
    }
    else if (type == "SingleEnfaceDetail")
    {
        return new SingleEnfaceDetail(parent);
    }     
   return new ReportDetailBase();
}