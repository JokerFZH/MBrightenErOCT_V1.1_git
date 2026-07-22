#include "CrashHandler.h"
#include <tlhelp32.h>
#include <cstdlib>
#include <cstring>
#include <crtdbg.h> 


__declspec(thread) bool g_inExceptionHandler = false;

// === 静态成员初始化 ===
std::mutex CrashHandler::m_fileMutex;
std::atomic<bool> CrashHandler::m_initialized(false);
std::atomic<bool> CrashHandler::m_dumpGenerated(false);
std::string CrashHandler::m_dumpPath = "C:\\tmp\\CrashDumps";
std::string CrashHandler::m_appName = "zcrash";
std::string CrashHandler::m_lastDumpFile;

// === 调试器检测标志 ===
static bool g_isDebuggerAttached = false;

// === 检测是否附加了调试器 ===
bool IsDebuggerPresentCached() {
    static std::atomic<bool> checked(false);
    static std::atomic<bool> result(false);

    if (!checked.load()) {
        result.store(::IsDebuggerPresent() != FALSE);
        checked.store(true);
    }

    return result.load();
}

// === MiniDump回调函数（确保完整调用栈）===
BOOL CALLBACK MiniDumpCallback(
    PVOID pParam,
    const PMINIDUMP_CALLBACK_INPUT pInput,
    PMINIDUMP_CALLBACK_OUTPUT pOutput
) {
    UNREFERENCED_PARAMETER(pParam);

    if (!pInput || !pOutput) {
        return FALSE;
    }

    switch (pInput->CallbackType) {
    case IncludeThreadCallback:
        // === 关键：包含所有线程信息，确保完整调用栈 ===
        pOutput->ThreadWriteFlags = ThreadWriteThread |
            ThreadWriteStack |
            ThreadWriteContext |
            ThreadWriteInstructionWindow;
        return TRUE;

    case IncludeModuleCallback:
        // 包含所有模块
        pOutput->ModuleWriteFlags = ModuleWriteModule |
            ModuleWriteDataSeg |
            ModuleWriteMiscRecord |
            ModuleWriteCvRecord;
        return TRUE;

    case ThreadCallback:
        // === 关键：确保线程栈完整捕获 ===
        if (pOutput->ThreadWriteFlags & ThreadWriteStack) {
            pOutput->ThreadWriteFlags |= ThreadWriteStack;
        }
        return TRUE;

    case ModuleCallback:
        // 包含模块的完整信息
        pOutput->ModuleWriteFlags |= ModuleWriteCvRecord | ModuleWriteMiscRecord;
        return TRUE;

    case MemoryCallback:
        // 允许内存回调继续
        return TRUE;

    default:
        return TRUE;
    }
}

bool IsFatalException(DWORD exceptionCode) {
    switch (exceptionCode) {
        // === 致命异常（需要捕获）===
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    case EXCEPTION_DATATYPE_MISALIGNMENT:
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
    case EXCEPTION_FLT_INVALID_OPERATION:
    case EXCEPTION_FLT_OVERFLOW:
    case EXCEPTION_FLT_STACK_CHECK:
    case EXCEPTION_FLT_UNDERFLOW:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_NONCONTINUABLE_EXCEPTION:
    case EXCEPTION_STACK_OVERFLOW:
    case EXCEPTION_INVALID_DISPOSITION:
    case EXCEPTION_INVALID_HANDLE:
    case EXCEPTION_PRIV_INSTRUCTION:
        return true;

        // === 非致命异常（忽略）===
    case EXCEPTION_BREAKPOINT:          // 调试断点
    case EXCEPTION_SINGLE_STEP:         // 单步调试
    case EXCEPTION_GUARD_PAGE:          // Guard page
    case EXCEPTION_FLT_DENORMAL_OPERAND:
    case EXCEPTION_FLT_INEXACT_RESULT:
    case DBG_PRINTEXCEPTION_C:
    case DBG_PRINTEXCEPTION_WIDE_C:
        return false;

    default:
        // 未知异常默认捕获
        return false;
    }
}

// === 检查是否为调试器注入的异常 ===
bool IsDebuggerInjectedException(PEXCEPTION_POINTERS pExceptionInfo) {
    if (!pExceptionInfo || !pExceptionInfo->ExceptionRecord) {
        return false;
    }

    DWORD exceptionCode = pExceptionInfo->ExceptionRecord->ExceptionCode;

    // 调试器通常注入这些异常
    if (exceptionCode == EXCEPTION_BREAKPOINT ||
        exceptionCode == EXCEPTION_SINGLE_STEP) {
        return true;
    }

    // 检查是否在调试器中运行
    if (IsDebuggerPresentCached()) {
        // 在调试器中，某些异常可能是调试器注入的
        return true;
    }

    return false;
}

// === 获取异常描述（优化性能）===
std::string CrashHandler::GetExceptionDescription(DWORD exceptionCode) {
    switch (exceptionCode) {
    case EXCEPTION_ACCESS_VIOLATION: return "ACCESS_VIOLATION";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "DATATYPE_MISALIGNMENT";
    case EXCEPTION_BREAKPOINT: return "BREAKPOINT";
    case EXCEPTION_SINGLE_STEP: return "SINGLE_STEP";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "ARRAY_BOUNDS_EXCEEDED";
    case EXCEPTION_FLT_DENORMAL_OPERAND: return "FLT_DENORMAL_OPERAND";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO: return "FLT_DIVIDE_BY_ZERO";
    case EXCEPTION_FLT_INEXACT_RESULT: return "FLT_INEXACT_RESULT";
    case EXCEPTION_FLT_INVALID_OPERATION: return "FLT_INVALID_OPERATION";
    case EXCEPTION_FLT_OVERFLOW: return "FLT_OVERFLOW";
    case EXCEPTION_FLT_STACK_CHECK: return "FLT_STACK_CHECK";
    case EXCEPTION_FLT_UNDERFLOW: return "FLT_UNDERFLOW";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "INT_DIVIDE_BY_ZERO";
    case EXCEPTION_INT_OVERFLOW: return "INT_OVERFLOW";
    case EXCEPTION_PRIV_INSTRUCTION: return "PRIV_INSTRUCTION";
    case EXCEPTION_IN_PAGE_ERROR: return "IN_PAGE_ERROR";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "ILLEGAL_INSTRUCTION";
    case EXCEPTION_NONCONTINUABLE_EXCEPTION: return "NONCONTINUABLE_EXCEPTION";
    case EXCEPTION_STACK_OVERFLOW: return "STACK_OVERFLOW";
    case EXCEPTION_INVALID_DISPOSITION: return "INVALID_DISPOSITION";
    case EXCEPTION_GUARD_PAGE: return "GUARD_PAGE";
    case EXCEPTION_INVALID_HANDLE: return "INVALID_HANDLE";
    default: return "UNKNOWN_EXCEPTION(0x" + std::to_string(exceptionCode) + ")";
    }
}

// === 生成时间戳（高效实现）===
std::string CrashHandler::GetTimestamp() {
    SYSTEMTIME st;
    GetLocalTime(&st);

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%04d%02d%02d_%02d%02d%02d_%03d",
        st.wYear, st.wMonth, st.wDay,
        st.wHour, st.wMinute, st.wSecond,
        st.wMilliseconds);

    return std::string(buffer);
}


void PureCallHandler() {
    std::cerr << "[CRASH] Pure virtual function call detected" << std::endl;
    abort();
}

// === 初始化崩溃处理）===
bool CrashHandler::Initialize(const std::string& appName, const std::string& dumpDir) {
    // 原子操作检查是否已初始化
    if (m_initialized.exchange(true)) {
        return false;
    }

    try {
        m_appName = appName;
        m_dumpPath = dumpDir;

        // === 检测调试器 ===
        g_isDebuggerAttached = (::IsDebuggerPresent() != FALSE);

        if (g_isDebuggerAttached) {
            std::cout << "[WARNING] Debugger attached - crash handler may be less effective" << std::endl;
        }

        // === 确保目录存在 ===
        DWORD attrs = GetFileAttributesA(m_dumpPath.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            // 尝试创建目录
            if (!CreateDirectoryA(m_dumpPath.c_str(), NULL)) {
                // 尝试创建父目录
                size_t lastSlash = m_dumpPath.find_last_of('\\');
                if (lastSlash != std::string::npos) {
                    std::string parent = m_dumpPath.substr(0, lastSlash);
                    CreateDirectoryA(parent.c_str(), NULL);
                    CreateDirectoryA(m_dumpPath.c_str(), NULL);
                }
            }
        }

        // === 注册向量化异常处理（仅在非调试模式下注册）===
        // 如果附加了调试器，不注册向量化异常处理，避免干扰调试
        if (!g_isDebuggerAttached) {
            if (AddVectoredExceptionHandler(0, VectoredExceptionHandler) == nullptr) {
                m_initialized = false;
                return false;
            }
        }

        // === C++异常处理 ===
        std::set_terminate([]() {
            std::cerr << "[CRASH] Unhandled C++ exception" << std::endl;
            abort();
            });

        // === 修复：使用全局函数而不是 std::set_pure_call_handler ===
        _set_purecall_handler(PureCallHandler);

        std::cout << "[CrashHandler] Initialized: " << appName << std::endl;
        if (g_isDebuggerAttached) {
            std::cout << "[CrashHandler] Running under debugger - some exceptions may be handled by debugger" << std::endl;
        }
        return true;
    }
    catch (...) {
        m_initialized = false;
        return false;
    }
}

// === 清理资源 ===
void CrashHandler::Shutdown() {
    if (m_initialized.exchange(false)) {
        if (!g_isDebuggerAttached) {
            RemoveVectoredExceptionHandler(VectoredExceptionHandler);
        }
        std::cout << "[CrashHandler] Shutdown completed" << std::endl;
    }
}

// === 获取/设置转储目录 ===
std::string CrashHandler::GetDumpPath() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    return m_dumpPath;
}

void CrashHandler::SetDumpPath(const std::string& path) {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    m_dumpPath = path;
    CreateDirectoryA(m_dumpPath.c_str(), NULL);
}

// === 捕获所有线程信息（优化性能）===
void CrashHandler::CaptureAllThreads(HANDLE hFile) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return;
    }

    THREADENTRY32 te32 = { 0 };
    te32.dwSize = sizeof(THREADENTRY32);

    DWORD processId = GetCurrentProcessId();
    DWORD threadCount = 0;

    if (Thread32First(hSnapshot, &te32)) {
        do {
            if (te32.th32OwnerProcessID == processId) {
                threadCount++;
            }
        } while (Thread32Next(hSnapshot, &te32));
    }

    CloseHandle(hSnapshot);

    // 写入线程信息
    if (hFile != INVALID_HANDLE_VALUE) {
        char buffer[64];
        snprintf(buffer, sizeof(buffer), "Total Threads: %lu\n", threadCount);
        DWORD bytesWritten = 0;
        WriteFile(hFile, buffer, static_cast<DWORD>(strlen(buffer)), &bytesWritten, nullptr);
    }
}

// === 记录崩溃信息到日志===
void CrashHandler::LogCrashInfo(PEXCEPTION_POINTERS pExceptionInfo, const std::string& dumpFile) {
    std::lock_guard<std::mutex> lock(m_fileMutex);

    try {
        std::string logPath = m_dumpPath + "\\crash_log.txt";
        std::ofstream log(logPath, std::ios::app | std::ios::binary);

        if (!log.is_open()) {
            // 尝试使用带时间戳的文件名
            logPath = m_dumpPath + "\\crash_log_" + GetTimestamp() + ".txt";
            log.open(logPath, std::ios::binary);
            if (!log.is_open()) return;
        }

        SYSTEMTIME st;
        GetLocalTime(&st);

        log << "\n" << std::string(80, '=') << "\n";
        log << "CRASH REPORT - " << m_appName << "\n";
        log << std::string(80, '=') << "\n";

        char timeStr[64];
        snprintf(timeStr, sizeof(timeStr), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
            st.wYear, st.wMonth, st.wDay,
            st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
        log << "Timestamp: " << timeStr << "\n";
        log << "Dump File: " << dumpFile << "\n";
        log << "Process ID: " << GetCurrentProcessId() << "\n";
        log << "Thread ID: " << GetCurrentThreadId() << "\n";

        // === 异常信息 ===
        if (pExceptionInfo && pExceptionInfo->ExceptionRecord) {
            DWORD exceptionCode = pExceptionInfo->ExceptionRecord->ExceptionCode;
            log << "\nException Code: 0x" << std::hex << exceptionCode << std::dec << "\n";
            log << "Exception Description: " << GetExceptionDescription(exceptionCode) << "\n";
            log << "Exception Address: 0x" << std::hex
                << reinterpret_cast<uintptr_t>(pExceptionInfo->ExceptionRecord->ExceptionAddress) << std::dec << "\n";

            if (exceptionCode == EXCEPTION_ACCESS_VIOLATION &&
                pExceptionInfo->ExceptionRecord->NumberParameters >= 2) {
                log << "Access Type: "
                    << (pExceptionInfo->ExceptionRecord->ExceptionInformation[0] ? "Write" : "Read") << "\n";
                log << "Fault Address: 0x" << std::hex
                    << pExceptionInfo->ExceptionRecord->ExceptionInformation[1] << std::dec << "\n";
            }
        }

        // === 系统信息 ===
        log << "\n--- System Information ---\n";

        MEMORYSTATUSEX memInfo = { 0 };
        memInfo.dwLength = sizeof(MEMORYSTATUSEX);
        if (GlobalMemoryStatusEx(&memInfo)) {
            log << "Total Physical Memory: " << memInfo.ullTotalPhys / (1024 * 1024) << " MB\n";
            log << "Available Physical Memory: " << memInfo.ullAvailPhys / (1024 * 1024) << " MB\n";
            log << "Total Virtual Memory: " << memInfo.ullTotalVirtual / (1024 * 1024) << " MB\n";
        }

        // === 模块信息 ===
        log << "\n--- Loaded Modules (Top 20) ---\n";

        HANDLE hProcess = GetCurrentProcess();
        HMODULE hMods[1024] = { 0 };
        DWORD cbNeeded = 0;

        if (EnumProcessModules(hProcess, hMods, sizeof(hMods), &cbNeeded)) {
            DWORD moduleCount = cbNeeded / sizeof(HMODULE);
            DWORD displayCount = (moduleCount > 20) ? 20 : moduleCount;

            for (DWORD i = 0; i < displayCount; i++) {
                char szModName[MAX_PATH] = { 0 };
                if (GetModuleFileNameExA(hProcess, hMods[i], szModName, MAX_PATH)) {
                    log << "Module " << i << ": " << szModName << "\n";
                }
            }

            if (moduleCount > displayCount) {
                log << "... and " << (moduleCount - displayCount) << " more modules\n";
            }
        }

        log << std::string(80, '=') << "\n\n";
        log.flush();
    }
    catch (...) {
        // 日志失败不应影响转储生成
    }
}

// === 检查是否已生成转储 ===
bool CrashHandler::IsDumpAlreadyGenerated() {
    return m_dumpGenerated.load();
}

// === 标记转储已生成 ===
void CrashHandler::MarkDumpGenerated(const std::string& dumpFile) {
    m_dumpGenerated.store(true);
    m_lastDumpFile = dumpFile;
}

// === 获取最后的转储文件名 ===
std::string CrashHandler::GetLastDumpFile() {
    std::lock_guard<std::mutex> lock(m_fileMutex);
    return m_lastDumpFile;
}

// === 检查是否已初始化 ===
bool CrashHandler::IsInitialized() {
    return m_initialized.load();
}

LONG WINAPI CrashHandler::VectoredExceptionHandler(PEXCEPTION_POINTERS pExceptionInfo) {

    if (!pExceptionInfo || !pExceptionInfo->ExceptionRecord) {
        //std::cout << "[CRASH] Invalid exception pointer111" << std::endl;
        return EXCEPTION_CONTINUE_SEARCH;
    }

    DWORD exceptionCode = pExceptionInfo->ExceptionRecord->ExceptionCode;

    if (!IsFatalException(exceptionCode)) {
       // std::cout << "[CRASH] not IsFatalException" << exceptionCode <<std::endl;
        return EXCEPTION_CONTINUE_SEARCH;
    }

    if (IsDebuggerInjectedException(pExceptionInfo)) {
       // std::cout << "[CRASH] IsDebuggerInjectedException" << exceptionCode << std::endl;
        return EXCEPTION_CONTINUE_SEARCH;
    }

    // === TLS重入保护 ===
    if (g_inExceptionHandler) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    g_inExceptionHandler = true;
    std::cout << "[CRASH] with code:" << exceptionCode << std::endl;
    // === 快速路径 - 已生成转储 ===
    if (m_dumpGenerated.load()) {
        std::cout << "[CRASH] Dump already exists: " << m_lastDumpFile << std::endl;
        g_inExceptionHandler = false;
        return EXCEPTION_EXECUTE_HANDLER;
    }

    // === 自旋锁保护 ===
    std::lock_guard<std::mutex> lock(m_fileMutex);

    // 再次检查（双重检查锁定）
    if (m_dumpGenerated.load()) {
        g_inExceptionHandler = false;
        return EXCEPTION_EXECUTE_HANDLER;
    }

    try {
        // === 生成转储文件名 ===
        std::string timestamp = GetTimestamp();
        std::string dumpFile = m_dumpPath + "\\" + m_appName + "_crash_" +
            timestamp + "_" + std::to_string(GetCurrentThreadId()) + ".dmp";

        // === 创建转储文件 ===
        HANDLE hFile = CreateFileA(
            dumpFile.c_str(),
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH,  // 确保写入磁盘
            NULL
        );

        if (hFile != INVALID_HANDLE_VALUE) {
            // === 配置转储类型（确保完整调用栈）===
            MINIDUMP_TYPE dumpType = static_cast<MINIDUMP_TYPE>(
                MiniDumpWithFullMemory |           // 完整内存
                MiniDumpWithFullMemoryInfo |       // 内存映射信息
                MiniDumpWithHandleData |           // 句柄信息
                MiniDumpWithUnloadedModules |      // 卸载的模块
                MiniDumpWithProcessThreadData |    // 进程线程数据
                MiniDumpWithThreadInfo |           // 线程信息
                MiniDumpWithCodeSegs |             // 代码段
                MiniDumpWithDataSegs |             // 数据段
                MiniDumpWithPrivateReadWriteMemory // 私有读写内存
                );

            // === 配置异常信息 ===
            MINIDUMP_EXCEPTION_INFORMATION mdei = { 0 };
            mdei.ThreadId = GetCurrentThreadId();
            mdei.ExceptionPointers = pExceptionInfo;
            mdei.ClientPointers = FALSE;

            // === 配置回调（确保完整调用栈）===
            MINIDUMP_CALLBACK_INFORMATION callbackInfo = { 0 };
            callbackInfo.CallbackRoutine = MiniDumpCallback;
            callbackInfo.CallbackParam = nullptr;

            // === 写入转储（关键）===
            BOOL success = MiniDumpWriteDump(
                GetCurrentProcess(),
                GetCurrentProcessId(),
                hFile,
                dumpType,
                (pExceptionInfo != nullptr) ? &mdei : nullptr,
                nullptr,  // 用户流
                &callbackInfo  // 回调，确保完整调用栈
            );

            CloseHandle(hFile);

            if (success) {
                // 标记转储已生成
                m_dumpGenerated.store(true);
                m_lastDumpFile = dumpFile;

                // 写入日志
                LogCrashInfo(pExceptionInfo, dumpFile);

                std::cout << "[CRASH] Dump saved: " << dumpFile << std::endl;

                // 短暂延迟确保文件写入完成
                Sleep(50);
            }
        }
    }
    catch (...) {
        // 任何异常都不应阻止程序终止
    }

    g_inExceptionHandler = false;
    return EXCEPTION_EXECUTE_HANDLER;
}

// === C接口实现 ===
CRASHHANDLER_EXTERN CRASHHANDLER_API bool CRASHHANDLER_Initialize(const char* appName, const char* dumpDir) {
    return CrashHandler::Initialize(
        appName ? std::string(appName) : "zcrash",
        dumpDir ? std::string(dumpDir) : "C:\\CrashDumps"
    );
}

CRASHHANDLER_EXTERN CRASHHANDLER_API void CRASHHANDLER_Shutdown() {
    CrashHandler::Shutdown();
}

CRASHHANDLER_EXTERN CRASHHANDLER_API const char* CRASHHANDLER_GetDumpPath() {
    static thread_local std::string path = CrashHandler::GetDumpPath();
    return path.c_str();
}

CRASHHANDLER_EXTERN CRASHHANDLER_API void CRASHHANDLER_SetDumpPath(const char* path) {
    if (path) {
        CrashHandler::SetDumpPath(std::string(path));
    }
}

CRASHHANDLER_EXTERN CRASHHANDLER_API const char* CRASHHANDLER_GetLastDumpFile() {
    static thread_local std::string file = CrashHandler::GetLastDumpFile();
    return file.c_str();
}

CRASHHANDLER_EXTERN CRASHHANDLER_API bool CRASHHANDLER_IsInitialized() {
    return CrashHandler::IsInitialized();
}

// === DLL入口点 ===
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    UNREFERENCED_PARAMETER(lpReserved);

    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        break;

    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;

    case DLL_PROCESS_DETACH:
        // 进程退出时自动清理
        if (CrashHandler::IsInitialized()) {
            CrashHandler::Shutdown();
        }
        break;
    }

    return TRUE;
}