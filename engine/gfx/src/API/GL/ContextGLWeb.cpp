#include "ContextGL.hpp"
#include <emscripten/html5.h>
#include <GLES3/gl3.h>
#include <stdexcept>
namespace Aya { namespace Graphics {
class ContextGLWeb : public ContextGL {
public:
    ContextGLWeb(const char* selector, int width, int height)
        : canvas(selector && selector[0] ? selector : "#aya-canvas"), context(0) {
        EmscriptenWebGLContextAttributes attributes;
        emscripten_webgl_init_context_attributes(&attributes);
        attributes.alpha = EM_FALSE;
        attributes.depth = EM_TRUE;
        attributes.stencil = EM_TRUE;
        attributes.antialias = EM_TRUE;
        attributes.majorVersion = 2;
        attributes.minorVersion = 0;
        attributes.enableExtensionsByDefault = EM_TRUE;
        context = emscripten_webgl_create_context(canvas, &attributes);
        if (context <= 0) throw std::runtime_error("Aya: unable to create WebGL2 context");
        setCurrent();
        resizeWindow(width, height);
    }
    ~ContextGLWeb() override {
        if (context > 0) {
            emscripten_webgl_make_context_current(0);
            emscripten_webgl_destroy_context(context);
        }
    }
    void setCurrent() override {
        if (emscripten_webgl_make_context_current(context) != EMSCRIPTEN_RESULT_SUCCESS)
            throw std::runtime_error("Aya: unable to activate WebGL2 context");
    }
    // The browser presents the default drawing buffer on its animation frame.
    void swapBuffers() override {}
    unsigned int getMainFramebufferId() override { return 0; }
    bool isMainFramebufferRetina() override { return false; }
    std::pair<unsigned int, unsigned int> updateMainFramebuffer(unsigned int width, unsigned int height) override {
        int w = 0, h = 0;
        if (emscripten_get_canvas_element_size(canvas, &w, &h) != EMSCRIPTEN_RESULT_SUCCESS ||
            w != static_cast<int>(width) || h != static_cast<int>(height))
            resizeWindow(static_cast<int>(width), static_cast<int>(height));
        return std::make_pair(width, height);
    }
    void resizeWindow(int width, int height) override {
        if (width < 1) width = 1;
        if (height < 1) height = 1;
        emscripten_set_canvas_element_size(canvas, width, height);
    }
private:
    const char* canvas;
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context;
};
ContextGL* ContextGL::create(void* windowHandle, void*, int width, int height) {
    return new ContextGLWeb(static_cast<const char*>(windowHandle), width, height);
}
} }
