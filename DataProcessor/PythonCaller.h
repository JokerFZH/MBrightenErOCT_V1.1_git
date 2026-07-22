#pragma once
#include <Python.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <iostream>
#include <filesystem>


class PythonCaller {
public:
    PythonCaller() {
        // 初始化前设置python
        SafePythonInitializer("C:/ProgramData/stitcherEnv", "stitchingOCTA");

        // 初始化 Python 解释器
        Py_Initialize();
        if (!Py_IsInitialized()) {
            throw std::runtime_error("Failed to initialize Python interpreter");
        }

        // 添加当前目录到 Python 路径
        PyRun_SimpleString("import sys");
        PyRun_SimpleString("sys.path.append('.')");
        //PyRun_SimpleString("print('curr sys.path', sys.path)");
        //PyRun_SimpleString("import site; print(site.getsitepackages())");
        //PyRun_SimpleString("import cv2");

        /*PyRun_SimpleString("import ants");
        PyRun_SimpleString("print('IMPORT ANTS')");
        PyRun_SimpleString("img = ants.image_read('C:/oct_testData/202508/PAT202508130001/0006/original/octa/oct_stitched_result.tif')");
        PyRun_SimpleString("print(img.shape)");*/

    }

    ~PythonCaller() {
        // 清理 Python 解释器
        if (Py_IsInitialized()) {
            Py_Finalize();
        }
    }

    // 版本兼容的python初始化
    void SafePythonInitializer(const char* pythonHome = nullptr,
        const char* programName = "CppApplication") 
    {
#if PY_VERSION_HEX >= 0x030B0000
        initPython311(pythonHome, programName);
#else
        initLegacyPython(pythonHome, programName);
#endif

        if (!Py_IsInitialized()) {
            throw std::runtime_error("Python initialization failed");
        }
    }

	// 初始化 Python 3.11 及以上版本
    void initPython311(const char* pythonHome, const char* programName) {
        PyConfig config;
        PyConfig_InitPythonConfig(&config);

        // 设置Python主目录
        if (pythonHome) {
            config.home = Py_DecodeLocale(pythonHome, nullptr);
            if (!config.home) {
                PyConfig_Clear(&config);
                throw std::runtime_error("Failed to decode Python home path");
            }
        }

        // 设置程序名称
        config.program_name = Py_DecodeLocale(programName, nullptr);
        if (!config.program_name) {
            PyConfig_Clear(&config);
            throw std::runtime_error("Failed to decode program name");
        }

        // 配置初始化参数
        config.parse_argv = 0;
        config.isolated = 0;
        config.use_environment = 1;

        // 初始化Python
        PyStatus status = Py_InitializeFromConfig(&config);
        PyConfig_Clear(&config);

        if (PyStatus_Exception(status)) {
            throw std::runtime_error(
                std::string("Python config initialization failed: ") +
                status.func + ": " + status.err_msg);
        }
    }

	// 初始化 Python 3.10 及以下版本
	//void initLegacyPython(const char* pythonHome, const char* programName) {
	//	// 设置 Python 主目录
	//	if (pythonHome) {
	//		_putenv_s("PYTHONHOME", pythonHome);
	//	}
	//	// 设置程序名称
	//	wchar_t programNameW[256];
	//	mbstowcs(programNameW, programName, sizeof(programNameW) / sizeof(wchar_t));
	//	Py_SetProgramName(programNameW);
	//	// 初始化 Python 解释器
	//	Py_Initialize();
	//}

    /**
     * 执行 Python 脚本文件
     * @param scriptPath Python 脚本路径
     * @param functionName 要调用的函数名（可选）
     * @param args 传递给 Python 函数的参数（可选）
     * @return 执行结果
     */
    std::string executeScript(const std::string& scriptPath,
        const std::string& functionName = "",
        const std::vector<std::string>& args = {}) 
    {
        // 检查 Python 解释器是否初始化
        if (!Py_IsInitialized()) {
            throw std::runtime_error("Python interpreter not initialized");
        }

        //// 获取模块名（去掉.py后缀）
        //std::string moduleName = scriptPath.substr(0, scriptPath.find_last_of("."));
        //// 导入模块
        //PyObject* pModule = PyImport_ImportModule(moduleName.c_str());

        // 导入脚本模块
        PyObject* pName = PyUnicode_DecodeFSDefault(scriptPath.c_str());
        PyObject* pModule = PyImport_Import(pName);
        Py_DECREF(pName);

        if (!pModule) {
            PyErr_Print();
            throw std::runtime_error("Failed to import Python script: " + scriptPath);
        }

        std::string result;

        if (!functionName.empty()) {
            // 调用指定函数
            PyObject* pFunc = PyObject_GetAttrString(pModule, functionName.c_str());

            if (pFunc && PyCallable_Check(pFunc)) {
                // 准备参数
                PyObject* pArgs = PyTuple_New(args.size());
                for (size_t i = 0; i < args.size(); ++i) {
                    PyObject* pValue = PyUnicode_FromString(args[i].c_str());
                    if (!pValue) {
                        Py_DECREF(pArgs);
                        Py_DECREF(pModule);
                        throw std::runtime_error("Cannot convert argument to Python string");
                    }
                    PyTuple_SetItem(pArgs, i, pValue);
                }

                // 调用函数
                PyObject* pValue = PyObject_CallObject(pFunc, pArgs);
                Py_DECREF(pArgs);

                if (pValue) {
                    // 处理返回值
                    if (PyUnicode_Check(pValue)) {
                        Py_ssize_t size;
                        const char* str = PyUnicode_AsUTF8AndSize(pValue, &size);
                        result = std::string(str, size);
                    }
                    else {
                        // 如果不是字符串，尝试转换为字符串
                        PyObject* strObj = PyObject_Str(pValue);
                        if (strObj) {
                            const char* str = PyUnicode_AsUTF8(strObj);
                            result = str;
                            Py_DECREF(strObj);
                        }
                    }
                    Py_DECREF(pValue);
                }
                else {
                    Py_DECREF(pFunc);
                    Py_DECREF(pModule);
                    PyErr_Print();
                    throw std::runtime_error("Python function call failed");
                }
                Py_DECREF(pFunc);
            }
            else {
                if (PyErr_Occurred()) {
                    PyErr_Print();
                }
                Py_DECREF(pModule);
                throw std::runtime_error("Cannot find function '" + functionName + "' in script");
            }
        }
        else {
            // 直接执行脚本
            FILE* fp = nullptr;
            errno_t err = fopen_s(&fp, scriptPath.c_str(), "r");
            if (err == 0 && fp != nullptr) {
                PyRun_SimpleFile(fp, scriptPath.c_str());
                fclose(fp);
            }
            else {
                Py_DECREF(pModule);
                throw std::runtime_error("Cannot open Python script file. Error: " + std::to_string(err));
            }
        }

        Py_DECREF(pModule);
        return result;
    }

    /**
     * 执行 Python 代码字符串
     * @param code Python 代码
     * @return 执行结果（通过打印输出捕获）
     */
    std::string executeCode(const std::string& code) {
        if (!Py_IsInitialized()) {
            throw std::runtime_error("Python interpreter not initialized");
        }

        // 重定向 Python 输出
        PyObject* sys = PyImport_ImportModule("sys");
        PyObject* io = PyImport_ImportModule("io");
        PyObject* pStringIO = PyObject_CallMethod(io, "StringIO", NULL);

        PyObject* tmp = PyObject_GetAttrString(sys, "stdout");
        PyObject_SetAttrString(sys, "stdout", pStringIO);

        // 执行代码
        PyRun_SimpleString(code.c_str());

        // 恢复 stdout
        PyObject_SetAttrString(sys, "stdout", tmp);

        // 获取输出
        PyObject* pResult = PyObject_CallMethod(pStringIO, "getvalue", NULL);
        std::string result;
        if (pResult && PyUnicode_Check(pResult)) {
            result = PyUnicode_AsUTF8(pResult);
            Py_DECREF(pResult);
        }

        Py_DECREF(pStringIO);
        Py_DECREF(io);
        Py_DECREF(sys);

        return result;
    }
};