#include "Base/ViewBase.hpp"
#include "Render/VisualEngine.hpp"
#include "DataModel/DataModel.hpp"
#include "DataModel/Game.hpp"
#include "DataModel/RenderSettingsItem.hpp"
#include "DataModel/Workspace.hpp"
#include "DataModel/Camera.hpp"
#include "DataModel/UserInputService.hpp"
#include "Utility/AyaService.hpp"
#include "Xml/SerializerV2.hpp"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include <algorithm>
#include <memory>
#include <sstream>
#include <string>

namespace {
std::unique_ptr<Aya::ViewBase> view;
std::unique_ptr<Aya::SecurePlayerGame> game;
Aya::OSContext context;
bool runtimeInitialized = false;
bool pluginsInitialized = false;
bool pointerDown = false;
float lastPointerX = 0.0f;
float lastPointerY = 0.0f;
double lastFrameSeconds = 0.0;

void ensureRuntime() {
    if (!runtimeInitialized) {
        Aya::Game::globalInit(false);
        runtimeInitialized = true;
    }
}

void bindGame() {
    if (!view || !game || !game->getDataModel()) return;
    boost::shared_ptr<Aya::DataModel> model = game->getDataModel();
    Aya::DataModel::LegacyLock lock(model, Aya::DataModelJob::Write);
    view->bindWorkspace(model);
    view->buildGui();
}

void destroyView() {
    if (view && game && game->getDataModel()) {
        boost::shared_ptr<Aya::DataModel> model = game->getDataModel();
        Aya::DataModel::LegacyLock lock(model, Aya::DataModelJob::Write);
        view->bindWorkspace(boost::shared_ptr<Aya::DataModel>());
    }
    view.reset();
    if (pluginsInitialized) {
        Aya::ViewBase::ShutdownPluginModules();
        pluginsInitialized = false;
    }
}

void destroyGame() {
    destroyView();
    if (game) {
        game->shutdown();
        game.reset();
    }
    if (runtimeInitialized) {
        Aya::Game::globalExit();
        runtimeInitialized = false;
    }
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int aya_create(const char* selector) {
    try {
        ensureRuntime();
        destroyView();
        context.hWnd = const_cast<char*>(selector && selector[0] ? selector : "#aya-canvas");
        context.display = nullptr;
        context.width = 800;
        context.height = 600;
        emscripten_get_canvas_element_size("#aya-canvas", &context.width, &context.height);
        pluginsInitialized = true;
        Aya::ViewBase::InitPluginModules();
        view.reset(Aya::ViewBase::CreateView(Aya::CRenderSettings::OpenGL, &context,
            &CRenderSettingsItem::singleton()));
        if (!view) return -1;
        view->initResources();
        bindGame();
        return 0;
    } catch (...) {
        destroyView();
        return -1;
    }
}

EMSCRIPTEN_KEEPALIVE void aya_resize(int width, int height, float) {
    if (width < 1) width = 1;
    if (height < 1) height = 1;
    context.width = width;
    context.height = height;
    emscripten_set_canvas_element_size("#aya-canvas", width, height);
    if (view) {
        view->getVisualEngine()->resize(width, height);
        view->onResize(width, height);
    }
}

EMSCRIPTEN_KEEPALIVE int aya_load_place(const unsigned char* bytes, unsigned int length, const char*) {
    if (!bytes || length == 0) return -1;
    try {
        ensureRuntime();
        if (game) {
            if (view && game->getDataModel()) {
                boost::shared_ptr<Aya::DataModel> oldModel = game->getDataModel();
                Aya::DataModel::LegacyLock lock(oldModel, Aya::DataModelJob::Write);
                view->bindWorkspace(boost::shared_ptr<Aya::DataModel>());
            }
            game->shutdown();
            game.reset();
        }
        game.reset(new Aya::SecurePlayerGame(nullptr, "https://www.roblox.com", false, false,
            Aya::GameBasicSettings::VERSION_2016));
        boost::shared_ptr<Aya::DataModel> model = game->getDataModel();
        if (!model) return -2;
        {
            Aya::DataModel::LegacyLock lock(model, Aya::DataModelJob::Write);
            if (Aya::AyaService* service = Aya::ServiceProvider::create<Aya::AyaService>(model.get()))
                service->shouldShowCorescripts = true;
            if (Aya::UserInputService* input = model->find<Aya::UserInputService>())
                input->setTouchEnabled(true);
            std::string contents(reinterpret_cast<const char*>(bytes), length);
            std::istringstream stream(contents, std::ios::in | std::ios::binary);
            SerializerV2 serializer;
            serializer.load(stream, model.get());
        }
        bindGame();
        return 0;
    } catch (...) {
        return -3;
    }
}

EMSCRIPTEN_KEEPALIVE void aya_key(int type, int browserKeyCode) {
    if (!game || !game->getDataModel()) return;
    int key = browserKeyCode;
    if (key >= 65 && key <= 90) key += 32; // browser uppercase key codes to Aya's SDL lowercase codes
    switch (browserKeyCode) {
        case 37: key = AYA_SDLK_LEFT; break;
        case 38: key = AYA_SDLK_UP; break;
        case 39: key = AYA_SDLK_RIGHT; break;
        case 40: key = AYA_SDLK_DOWN; break;
        case 8: key = AYA_SDLK_BACKSPACE; break;
        case 9: key = AYA_SDLK_TAB; break;
        case 13: key = AYA_SDLK_RETURN; break;
        case 27: key = AYA_SDLK_ESCAPE; break;
        case 32: key = AYA_SDLK_SPACE; break;
        case 46: key = AYA_SDLK_DELETE; break;
        case 33: key = AYA_SDLK_PAGEUP; break;
        case 34: key = AYA_SDLK_PAGEDOWN; break;
        case 35: key = AYA_SDLK_END; break;
        case 36: key = AYA_SDLK_HOME; break;
        default: break;
    }
    Aya::DataModel::LegacyLock lock(game->getDataModel(), Aya::DataModelJob::Write);
    Aya::UserInputService* input = game->getDataModel()->find<Aya::UserInputService>();
    if (input && key > AYA_SDLK_UNKNOWN) {
        input->setKeyState(static_cast<Aya::KeyCode>(key), static_cast<Aya::ModCode>(0),
            key >= AYA_SDLK_a && key <= AYA_SDLK_z ? static_cast<char>(key) : 0, type == 0);
    }
}

EMSCRIPTEN_KEEPALIVE void aya_pointer(int type, float x, float y, int) {
    if (type == 0) {
        pointerDown = true;
        lastPointerX = x;
        lastPointerY = y;
        return;
    }
    if (type == 1 || type == 3) {
        pointerDown = false;
        return;
    }
    if (type != 2 || !pointerDown || !game || !game->getDataModel()) return;
    boost::shared_ptr<Aya::DataModel> model = game->getDataModel();
    Aya::DataModel::LegacyLock lock(model, Aya::DataModelJob::Write);
    Aya::Workspace* workspace = model->getWorkspace();
    Aya::Camera* camera = workspace ? workspace->getCamera() : nullptr;
    if (camera) camera->onMousePan(Aya::Vector2(x - lastPointerX, y - lastPointerY));
    lastPointerX = x;
    lastPointerY = y;
}

EMSCRIPTEN_KEEPALIVE void aya_frame(double timeSeconds) {
    if (!view || !game || !game->getDataModel()) return;
    boost::shared_ptr<Aya::DataModel> model = game->getDataModel();
    double delta = lastFrameSeconds > 0.0 ? std::min(0.1, timeSeconds - lastFrameSeconds) : 1.0 / 60.0;
    if (delta < 0.0) delta = 1.0 / 60.0;
    lastFrameSeconds = timeSeconds;
    Aya::DataModel::scoped_write_request writeRequest(model.get());
    model->renderStep(static_cast<float>(delta));
    view->render(nullptr, 0.0);
}

EMSCRIPTEN_KEEPALIVE void aya_destroy() {
    destroyGame();
    pointerDown = false;
    lastFrameSeconds = 0.0;
}

int main() {
    return 0;
}
}
