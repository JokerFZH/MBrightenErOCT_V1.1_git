#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(QTCOMMON_LIB)
#  define QTCOMMON_EXPORT Q_DECL_EXPORT
# else
#  define QTCOMMON_EXPORT Q_DECL_IMPORT
# endif
#else
# define QTCOMMON_EXPORT
#endif
