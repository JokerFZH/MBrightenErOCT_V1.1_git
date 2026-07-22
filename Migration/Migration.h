#pragma once

#include "migration_global.h"

// 核心类
#include "Core/MigrationTask.h"
#include "Core/MigrationCommand.h"

// 工作线程
#include "Worker/MigrationTaskQueue.h"
#include "Worker/MigrationWorker.h"

// 服务层
#include "Service/MigrationService.h"

// UI组件
#include "UI/MigrationMonitorWidget.h"

// Migration模块统一入口类
class MIGRATION_EXPORT Migration
{
public:
    Migration();
    
    // 快速访问服务实例
    static MigrationService* getService();
};
