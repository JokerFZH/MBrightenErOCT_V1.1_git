#pragma once
#include "ReportDetailBase.h"
class FactoryReportDetail
{
public:
    static ReportDetailBase* CreateReportDetail(std::string type, QWidget* parent = nullptr);
};

