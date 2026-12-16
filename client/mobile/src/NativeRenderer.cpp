#include "Core/Device.hpp"

#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>

#include <memory>
#include <mutex>

namespace
{
std::mutex rendererMutex;
std::unique_ptr<Aya::Graphics::Device> renderer;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_aya_mobile_AyaActivity_nativeCreateRenderer(JNIEnv* env, jclass, jobject surface)
{
    std::lock_guard<std::mutex> lock(rendererMutex);
    renderer.reset();
    if (!surface)
        return JNI_FALSE;

    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (!window)
        return JNI_FALSE;

    try
    {
        renderer.reset(Aya::Graphics::Device::create(
            Aya::Graphics::Device::API_OpenGL, window, nullptr,
            ANativeWindow_getWidth(window), ANativeWindow_getHeight(window)));
        ANativeWindow_release(window);
        return renderer && renderer->validate() ? JNI_TRUE : JNI_FALSE;
    }
    catch (...)
    {
        ANativeWindow_release(window);
        renderer.reset();
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_aya_mobile_AyaActivity_nativeResizeRenderer(JNIEnv*, jclass, jint width, jint height)
{
    std::lock_guard<std::mutex> lock(rendererMutex);
    if (renderer && width > 0 && height > 0)
        renderer->resize(width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_aya_mobile_AyaActivity_nativeRenderFrame(JNIEnv*, jclass)
{
    std::lock_guard<std::mutex> lock(rendererMutex);
    if (!renderer)
        return;
    Aya::Graphics::DeviceContext* context = renderer->beginFrame();
    if (context)
    {
        const float clearColor[4] = {0.10f, 0.12f, 0.16f, 1.0f};
        context->clearFramebuffer(Aya::Graphics::DeviceContext::Buffer_Color |
            Aya::Graphics::DeviceContext::Buffer_Depth, clearColor, 1.0f, 0);
    }
    renderer->endFrame();
}

extern "C" JNIEXPORT void JNICALL
Java_com_aya_mobile_AyaActivity_nativeDestroyRenderer(JNIEnv*, jclass)
{
    std::lock_guard<std::mutex> lock(rendererMutex);
    renderer.reset();
}
