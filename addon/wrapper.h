#pragma once
#include "profiler.h"
#include "napi.h"
#include <memory>

class Wrapper : public Napi::ObjectWrap<Wrapper> {
public:
    static Napi::Object Init(Napi::Env env, Napi::Object exports);
    static Napi::Object NewInstance(Napi::Env env, Napi::Value arg);

    Wrapper(const Napi::CallbackInfo& info);

    [[nodiscard]] Napi::Value start(const Napi::CallbackInfo& info);
    [[nodiscard]] Napi::Value push(const Napi::CallbackInfo& info);
    [[nodiscard]] Napi::Value pop(const Napi::CallbackInfo& info);
    [[nodiscard]] Napi::Value stop(const Napi::CallbackInfo& info);

    [[nodiscard]] Napi::Value print(const Napi::CallbackInfo& info);
    [[nodiscard]] Napi::Value to_string(const Napi::CallbackInfo& info);

private:
    std::unique_ptr<Profiler> m_profiler;
};
