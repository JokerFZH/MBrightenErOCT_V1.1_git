#include "QtCommon.h"

#include "../DBControl/Common.h"
#include "../DBControl/ExamItemManager.h"

QtCommon::QtCommon()
{
}


float QtCommon::GetScatterAngle(int examItemId, int fileId)
{
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(examItemId);
    if (item == nullptr || item->mode != "scatter") {
        return 0.0;
    }
    return (fileId / item->bscan_repeat) * (180.0 / item->num_bscan);
}