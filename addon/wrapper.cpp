#include "wrapper.h"
#include "profiler.h"
#include <memory>
#include <sstream>

Napi::Object Wrapper::Init(Napi::Env env, Napi::Object exports) {
    Napi::Function func = DefineClass(
        env,
        "Profiler",
        {
            InstanceMethod("start",    &Wrapper::start),
            InstanceMethod("push",     &Wrapper::push),
            InstanceMethod("pop",      &Wrapper::pop),
            InstanceMethod("stop",     &Wrapper::stop),
            InstanceMethod("print",    &Wrapper::print),
            InstanceMethod("toString", &Wrapper::to_string)
        }
    );

  auto* const constructor = new Napi::FunctionReference();
  *constructor = Napi::Persistent(func);
  env.SetInstanceData(constructor);

  exports.Set("Profiler", func);
  return exports;
}

Napi::Object Wrapper::NewInstance(Napi::Env env, Napi::Value arg) {
    Napi::EscapableHandleScope scope(env);
    Napi::Object obj = env.GetInstanceData<Napi::FunctionReference>()->New({arg});
    return scope.Escape(napi_value(obj)).ToObject();
}

Napi::Value Wrapper::start(const Napi::CallbackInfo& info) {
    m_profiler->start();
    return info.Env().Undefined();
}

Napi::Value Wrapper::push(const Napi::CallbackInfo& info) {
    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(info.Env(), "Missing name for subtask").ThrowAsJavaScriptException();
        return info.Env().Undefined();
    }

    m_profiler->push(info[0].As<Napi::String>().Utf8Value());
    return info.Env().Undefined();
}

Napi::Value Wrapper::pop(const Napi::CallbackInfo& info) {
    m_profiler->pop();
    return info.Env().Undefined();
}

Napi::Value Wrapper::stop(const Napi::CallbackInfo& info) {
    m_profiler->stop();
    return info.Env().Undefined();
}

Napi::Value Wrapper::print(const Napi::CallbackInfo& info) {
    m_profiler->print();
    return info.Env().Undefined();
}

Napi::Value Wrapper::to_string(const Napi::CallbackInfo& info) {
    std::ostringstream oss;
    m_profiler->print(oss);
    return Napi::String::New(info.Env(), oss.str());
}

Wrapper::Wrapper(const Napi::CallbackInfo& info)
    : Napi::ObjectWrap<Wrapper>(info) {
        if (info.Length() < 1 || !info[0].IsString()) {
            Napi::TypeError::New(info.Env(), "Missing name for profiler").ThrowAsJavaScriptException();
            return;
        }

        m_profiler = std::make_unique<Profiler>(info[0].As<Napi::String>().Utf8Value());
    }

Napi::Object InitAll(Napi::Env env, Napi::Object exports) {
  return Wrapper::Init(env, exports);
}

NODE_API_MODULE(addon, InitAll)
