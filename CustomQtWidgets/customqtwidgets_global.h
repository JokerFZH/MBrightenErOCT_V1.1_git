#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(CUSTOMQTWIDGETS_LIB)
#  define CUSTOMQTWIDGETS_EXPORT Q_DECL_EXPORT
# else
#  define CUSTOMQTWIDGETS_EXPORT Q_DECL_IMPORT
# endif
#else
# define CUSTOMQTWIDGETS_EXPORT
#endif
