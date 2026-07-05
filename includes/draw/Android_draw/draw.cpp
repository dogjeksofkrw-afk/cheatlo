#include "Android_draw/draw.h"
#include "fonts/menu/nunito.h"
#include "fonts/esp/esp.h"

EGLDisplay display = EGL_NO_DISPLAY;
EGLConfig config;
EGLSurface surface = EGL_NO_SURFACE;
EGLContext context = EGL_NO_CONTEXT;

ANativeWindow *native_window;
ImFont* fontBold;
ImFont* fontMedium;
ImFont* fontDesc;
ImFont* espFont;

int native_window_screen_x = 0;
int native_window_screen_y = 0;
android::ANativeWindowCreator::DisplayInfo displayInfo{0};
uint32_t orientation = 0;
bool g_Initialized = false;
ImGuiWindow *g_window = nullptr;

bool initGUI_draw(uint32_t _screen_x, uint32_t _screen_y, bool log) {
    orientation = displayInfo.orientation;

    if (!init_egl(_screen_x, _screen_y, log)) {
        return false;
    }

    if (!ImGui_init()) {
        return false;
    }

    return true;
}

bool init_egl(uint32_t _screen_x, uint32_t _screen_y, bool log) {
    ::native_window = android::ANativeWindowCreator::Create("Overlay", _screen_x, _screen_y, false);

    ANativeWindow_acquire(native_window);
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) {
        return false;
    }

    if (eglInitialize(display, 0, 0) != EGL_TRUE) {
        return false;
    }

    EGLint num_config = 0;
    const EGLint attribList[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_BLUE_SIZE, 5,
        EGL_GREEN_SIZE, 6,
        EGL_RED_SIZE, 5,
        EGL_BUFFER_SIZE, 32,
        EGL_DEPTH_SIZE, 16,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };
    const EGLint attrib_list[] = {
        EGL_CONTEXT_CLIENT_VERSION,
        3,
        EGL_NONE
    };

    if (eglChooseConfig(display, attribList, &config, 1, &num_config) != EGL_TRUE) {
        return false;
    }

    EGLint egl_format;
    eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &egl_format);
    ANativeWindow_setBuffersGeometry(native_window, 0, 0, egl_format);
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, attrib_list);
    if (context == EGL_NO_CONTEXT) {
        return false;
    }

    surface = eglCreateWindowSurface(display, config, native_window, nullptr);
    if (surface == EGL_NO_SURFACE) {
        return false;
    }

    if (!eglMakeCurrent(display, surface, surface, context)) {
        return false;
    }

    return true;
}

void screen_config() {
    displayInfo = android::ANativeWindowCreator::GetDisplayInfo();
}

bool ImGui_init() {
    if (g_Initialized) {
        return true;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // ── стиль CubixDLC (тёмно-фиолетовый) ──────────────────────────────
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding  = 12.f;
    st.FrameRounding   =  6.f;
    st.GrabRounding    =  6.f;
    st.PopupRounding   =  8.f;
    st.WindowPadding   = ImVec2(16, 16);
    st.FramePadding    = ImVec2(10,  7);
    st.ItemSpacing     = ImVec2( 8,  8);
    st.ItemInnerSpacing= ImVec2( 6,  5);

    ImVec4* c = st.Colors;
    c[ImGuiCol_WindowBg]       = ImVec4(0.08f, 0.04f, 0.12f, 0.97f);
    c[ImGuiCol_FrameBg]        = ImVec4(0.12f, 0.06f, 0.20f, 0.80f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.09f, 0.28f, 0.90f);
    c[ImGuiCol_FrameBgActive]  = ImVec4(0.25f, 0.12f, 0.38f, 0.90f);
    c[ImGuiCol_CheckMark]      = ImVec4(0.78f, 0.55f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrab]     = ImVec4(0.65f, 0.39f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrabActive]= ImVec4(0.85f, 0.55f, 1.00f, 1.00f);
    c[ImGuiCol_Button]         = ImVec4(0.35f, 0.16f, 0.60f, 0.80f);
    c[ImGuiCol_ButtonHovered]  = ImVec4(0.48f, 0.22f, 0.78f, 0.90f);
    c[ImGuiCol_ButtonActive]   = ImVec4(0.60f, 0.28f, 0.90f, 0.95f);
    c[ImGuiCol_Header]         = ImVec4(0.35f, 0.15f, 0.60f, 0.80f);
    c[ImGuiCol_HeaderHovered]  = ImVec4(0.45f, 0.20f, 0.72f, 0.90f);
    c[ImGuiCol_HeaderActive]   = ImVec4(0.55f, 0.25f, 0.85f, 0.95f);
    c[ImGuiCol_Text]           = ImVec4(0.95f, 0.92f, 1.00f, 1.00f);
    c[ImGuiCol_TextDisabled]   = ImVec4(0.45f, 0.40f, 0.55f, 0.80f);
    c[ImGuiCol_PopupBg]        = ImVec4(0.10f, 0.05f, 0.16f, 0.97f);
    c[ImGuiCol_ScrollbarBg]    = ImVec4(0.06f, 0.03f, 0.10f, 0.60f);
    c[ImGuiCol_ScrollbarGrab]  = ImVec4(0.45f, 0.22f, 0.72f, 0.80f);
    c[ImGuiCol_SeparatorActive]= ImVec4(0.65f, 0.40f, 1.00f, 1.00f);
    // ────────────────────────────────────────────────────────────────────

    ImGui_ImplAndroid_Init(native_window);
    ImGui_ImplOpenGL3_Init("#version 300 es");

    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = NULL;

    // Nunito — закруглённый sans-serif шрифт
    ImFontConfig fc;
    fc.FontDataOwnedByAtlas = false;
    fontBold   = io.Fonts->AddFontFromMemoryTTF((void*)nunito_ttf, (int)nunito_ttf_size, 34.f, &fc, io.Fonts->GetGlyphRangesCyrillic());
    fontMedium = io.Fonts->AddFontFromMemoryTTF((void*)nunito_ttf, (int)nunito_ttf_size, 28.f, &fc, io.Fonts->GetGlyphRangesCyrillic());
    fontDesc   = io.Fonts->AddFontFromMemoryTTF((void*)nunito_ttf, (int)nunito_ttf_size, 22.f, &fc, io.Fonts->GetGlyphRangesCyrillic());
    io.FontDefault = fontMedium;

    espFont = io.Fonts->AddFontFromMemoryTTF(esp, sizeof(esp), 18, nullptr, io.Fonts->GetGlyphRangesCyrillic());

    ImGui::GetStyle().ScaleAllSizes(3.0f);
    ::g_Initialized = true;
    return true;
}

void drawBegin() {
    screen_config();
    if (::orientation != displayInfo.orientation) {
        ::orientation = displayInfo.orientation;
        touch::update(displayInfo.width, displayInfo.height, displayInfo.orientation);
        if (g_window) {
            g_window->Pos.x = 100;
            g_window->Pos.y = 125;
        }
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(native_window_screen_x, native_window_screen_y);
    ImGui::NewFrame();
}

void drawEnd() {
    ImGui::Render();
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    eglSwapBuffers(display, surface);
}

void shutdown() {
    if (!g_Initialized) {
        return;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplAndroid_Shutdown();
    ImGui::DestroyContext();

    if (display != EGL_NO_DISPLAY) {
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (context != EGL_NO_CONTEXT) {
            eglDestroyContext(display, context);
        }
        if (surface != EGL_NO_SURFACE) {
            eglDestroySurface(display, surface);
        }
        eglTerminate(display);
    }
    display = EGL_NO_DISPLAY;
    context = EGL_NO_CONTEXT;
    surface = EGL_NO_SURFACE;

    ANativeWindow_release(native_window);
    android::ANativeWindowCreator::Destroy(native_window);
    ::g_Initialized = false;
}
