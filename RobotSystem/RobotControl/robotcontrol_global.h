#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(ROBOTCONTROL_LIB)
#  define ROBOTCONTROL_EXPORT Q_DECL_EXPORT
# else
#  define ROBOTCONTROL_EXPORT Q_DECL_IMPORT
# endif
#else
# define ROBOTCONTROL_EXPORT
#endif
