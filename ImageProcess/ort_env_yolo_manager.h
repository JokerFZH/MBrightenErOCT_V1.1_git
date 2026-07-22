#pragma once
#include <onnxruntime_cxx_api.h>

inline Ort::Env& GetGlobalOrtEnv() {
    //static Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
    //return env;
}