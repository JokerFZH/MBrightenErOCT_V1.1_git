#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(OCTSCANRESULTSHOW_LIB)
#  define OCTSCANRESULTSHOW_EXPORT Q_DECL_EXPORT
# else
#  define OCTSCANRESULTSHOW_EXPORT Q_DECL_IMPORT
# endif
#else
# define OCTSCANRESULTSHOW_EXPORT
#endif
