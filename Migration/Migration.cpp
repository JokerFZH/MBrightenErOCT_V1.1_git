#include "Migration.h"
#include "Service/MigrationService.h"

Migration::Migration()
{
}

MigrationService* Migration::getService()
{
    return MigrationService::GetInstance();
}
