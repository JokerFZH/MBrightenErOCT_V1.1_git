#include "AcquirePara.h"
#include <vector>
#include <string>
//#include "../DBControl/CurContext.h"

AcquirePara::AcquirePara()
{
}

AcquirePara* AcquirePara::GetInstance()
{
    static AcquirePara instance;
    return &instance;
}

void AcquirePara::saveAcquirePara(int examId, int sampleIdx)
{
    currentExamId = examId;
    sampleIndex = sampleIdx;
}

