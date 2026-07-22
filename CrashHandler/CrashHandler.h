#ifndef CRASHHANDLER_H
#define CRASHHANDLER_H

#ifndef CRASHHANDLER_EXPORTS
#define CRASHHANDLER_EXPORTS
#endif

#ifndef _USRDLL
#define _USRDLL
#endif

#ifndef _WINDOWS
#define _WINDOWS
#endif

#ifndef NDEBUG
#define NDEBUG
#endif

#ifdef CRASHHANDLER_EXPORTS
#define CRASHHANDLER_API __declspec(dllexport)
#else
#define CRASHHANDLER_API __declspec(dllimport)
#endif

#ifdef __cplusplus
#define CRASHHANDLER_EXTERN extern "C"
#else
#define CRASHHANDLER_EXTERN extern
#endif 

#include <windows.h>
#include <dbghelp.h>
#include <psapi.h>
#include <mutex>
#include <atomic>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <iostream>

//// === 禁用 C4251 警告 ===
//#pragma warning(disable: 4251)

// 核心库依赖
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "psapi.lib")

// === 仅在使用DLL时自动链接 ===
#if !defined(CRASHHANDLER_EXPORTS) && !defined(CRASHHANDLER_STATIC)
#pragma comment(lib, "CrashHandler.lib")
#endif

// === TLS变量声明 ===
#ifdef CRASHHANDLER_EXPORTS
__declspec(thread) extern bool g_inExceptionHandler;
#else
__declspec(thread) extern bool g_inExceptionHandler;
#endif

// C++接口
#ifdef __cplusplus

class CRASHHANDLER_API CrashHandler {
private:
    // === 所有 STL 成员改为私有 ===
    static std::mutex m_fileMutex;
    static std::atomic<bool> m_initialized;
    static std::atomic<bool> m_dumpGenerated;
    static std::string m_dumpPath;
    static std::string m_appName;
    static std::string m_lastDumpFile;

    CrashHandler() = default;

public:
    // === 公共接口：初始化 ===
    static bool Initialize(const std::string& appName = "zcrash",
        const std::string& dumpDir = "C:\\CrashDumps");

    // === 公共接口：清理 ===
    static void Shutdown();

    // === 公共接口：获取/设置转储目录 ===
    static std::string GetDumpPath();
    static void SetDumpPath(const std::string& path);

    // === 公共接口：生成时间戳 ===
    static std::string GetTimestamp();

    // === 公共接口：记录崩溃信息 ===
    static void LogCrashInfo(PEXCEPTION_POINTERS pExceptionInfo,
        const std::string& dumpFile);

    // === 公共接口：获取异常描述 ===
    static std::string GetExceptionDescription(DWORD exceptionCode);

    // === 公共接口：捕获线程信息 ===
    static void CaptureAllThreads(HANDLE hFile);

    // === 公共接口：检查是否已生成转储 ===
    static bool IsDumpAlreadyGenerated();

    // === 公共接口：标记转储已生成 ===
    static void MarkDumpGenerated(const std::string& dumpFile);

    // === 公共接口：获取最后的转储文件名 ===
    static std::string GetLastDumpFile();

    // === 公共接口：检查是否已初始化 ===
    static bool IsInitialized();

    // === 向量化异常处理回调（必须导出）===
    static LONG WINAPI VectoredExceptionHandler(PEXCEPTION_POINTERS pExceptionInfo);
};

#endif // __cplusplus

// === C接口（便于其他语言调用）===
CRASHHANDLER_EXTERN CRASHHANDLER_API bool CRASHHANDLER_Initialize(const char* appName, const char* dumpDir);
CRASHHANDLER_EXTERN CRASHHANDLER_API void CRASHHANDLER_Shutdown();
CRASHHANDLER_EXTERN CRASHHANDLER_API const char* CRASHHANDLER_GetDumpPath();
CRASHHANDLER_EXTERN CRASHHANDLER_API void CRASHHANDLER_SetDumpPath(const char* path);
CRASHHANDLER_EXTERN CRASHHANDLER_API const char* CRASHHANDLER_GetLastDumpFile();
CRASHHANDLER_EXTERN CRASHHANDLER_API bool CRASHHANDLER_IsInitialized();

#endif // CRASHHANDLER_H