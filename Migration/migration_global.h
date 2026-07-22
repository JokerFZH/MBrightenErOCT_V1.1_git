#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(MIGRATION_LIB)
#  define MIGRATION_EXPORT Q_DECL_EXPORT
# else
#  define MIGRATION_EXPORT Q_DECL_IMPORT
# endif
#else
# define MIGRATION_EXPORT
#endif
