#include "Core/Device.hpp"
#include "DataModel/DataModel.hpp"
#include "DataModel/Game.hpp"
#include "DataModel/Workspace.hpp"
#include "DataModel/Camera.hpp"
#include "DataModel/UserInputService.hpp"
#include "Xml/SerializerV2.hpp"

#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>

#include <fstream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>

namespace
{
std::mutex rendererMutex;
std::unique_ptr<Aya::Graphics::Device> renderer;
std::unique_ptr<Aya::SecurePlayerGame> game;
bool gameRuntimeInitialized = false;

void ensureGameRuntime()
{
    if (!gameRuntimeInitialized)
    {
        Aya::Game::globalInit(false);
        gameRuntimeInitialized = true;
    }
}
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

extern "C" JNIEXPORT jstring JNICALL
Java_com_aya_mobile_AyaActivity_nativeOpenPlace(JNIEnv* env, jclass, jstring javaPath)
{
    const char* chars = javaPath ? env->GetStringUTFChars(javaPath, nullptr) : nullptr;
    if (!chars)
        return env->NewStringUTF("No place file path was provided");

    const std::string path(chars);
    env->ReleaseStringUTFChars(javaPath, chars);

    try
    {
        std::lock_guard<std::mutex> lock(rendererMutex);
        std::ifstream stream(path.c_str(), std::ios::in | std::ios::binary);
        if (!stream)
            throw std::runtime_error("Could not read the selected place file");

        ensureGameRuntime();
        if (!game)
            game.reset(new Aya::SecurePlayerGame(nullptr, "https://www.roblox.com", false, false,
                Aya::GameBasicSettings::VERSION_2016));

        boost::shared_ptr<Aya::DataModel> dataModel = game->getDataModel();
        if (!dataModel)
            throw std::runtime_error("Aya could not create its game data model");

        Aya::DataModel::LegacyLock dataLock(dataModel, Aya::DataModelJob::Write);
        if (Aya::UserInputService* input = dataModel->find<Aya::UserInputService>())
            input->setTouchEnabled(true);
        SerializerV2 serializer;
        serializer.load(stream, dataModel.get());
        return env->NewStringUTF("");
    }
    catch (const std::exception& error)
    {
        return env->NewStringUTF(error.what());
    }
    catch (...)
    {
        return env->NewStringUTF("Unknown error while loading the place file");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_aya_mobile_AyaActivity_nativeTouch(JNIEnv*, jclass, jfloat deltaX, jfloat deltaY, jfloat zoomFactor)
{
    std::lock_guard<std::mutex> lock(rendererMutex);
    if (!game || !game->getDataModel())
        return;

    boost::shared_ptr<Aya::DataModel> dataModel = game->getDataModel();
    Aya::DataModel::LegacyLock dataLock(dataModel, Aya::DataModelJob::Write);
    Aya::Workspace* workspace = dataModel->getWorkspace();
    Aya::Camera* camera = workspace ? workspace->getCamera() : nullptr;
    if (!camera)
        return;

    if (deltaX != 0.0f || deltaY != 0.0f)
        camera->onMousePan(Aya::Vector2(deltaX, deltaY));
    if (zoomFactor > 0.0f && zoomFactor != 1.0f)
        camera->zoom((zoomFactor - 1.0f) * -12.0f);
}

extern "C" JNIEXPORT void JNICALL
Java_com_aya_mobile_AyaActivity_nativeShutdownGame(JNIEnv*, jclass)
{
    std::lock_guard<std::mutex> lock(rendererMutex);
    if (game)
    {
        game->shutdown();
        game.reset();
    }
    if (gameRuntimeInitialized)
    {
        Aya::Game::globalExit();
        gameRuntimeInitialized = false;
    }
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
