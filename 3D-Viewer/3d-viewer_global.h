#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(DVIEWER_LIB)
#  define DVIEWER Q_DECL_EXPORT
# else
#  define DVIEWER Q_DECL_IMPORT
# endif
#else
# define DVIEWER
#endif
