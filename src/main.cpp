#include "atcore/AtEngine.hpp"
#include "atcore/ScriptRunner.hpp"
#include "atplatform/Platform.hpp"
#include "ui/AppIcon.hpp"
#include "ui/MainApp.hpp"

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include <SDL_opengl.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl2.h>

#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

class StdoutLogSink : public atcore::ILogSink {
public:
    void log(atcore::LogLevel level, std::string_view message) override {
        if (level == atcore::LogLevel::Error) {
            std::cerr << message;
        } else {
            std::cout << message;
        }
    }
};

void print_usage() {
    std::cout << "AT Command Test v2.0\n"
              << "Usage:\n"
              << "  AT_Command_Test                                     Launch GUI\n"
              << "  AT_Command_Test --port <PORT> [--baud <N>] --script <FILE>\n"
              << "                                                      Run AT test script headlessly\n"
              << "  AT_Command_Test --help                              Show this help\n";
}

int run_cli_script(const std::string& port, int baud, const std::string& script_path) {
    atplatform::SteadyClock clock;
    atplatform::StdFileSystem fs;
    StdoutLogSink log;

    auto script_text = fs.read_text(script_path);
    if (!script_text.has_value()) {
        std::cerr << "Error: Cannot read script file: " << script_path << "\n";
        return 1;
    }

    const std::string base_dir = std::filesystem::path(script_path).parent_path().string();
    auto parsed = atcore::parse_test_script(*script_text, base_dir);
    if (!parsed.ok) {
        std::cerr << "Script parse error on line " << parsed.error_line << ": " << parsed.error << "\n";
        return 1;
    }

    auto serial = atplatform::create_serial_transport();
    atcore::AtEngine engine(*serial, clock, fs, log);
    serial->set_rx_callback([&engine](const uint8_t* data, size_t len) {
        engine.on_serial_rx(data, len);
    });

    if (!serial->open(port, baud)) {
        std::cerr << "Error: Failed to open port " << port << " at " << baud << " baud\n";
        return 1;
    }
    serial->flush_rx();

    auto report = std::make_shared<atcore::ScriptReport>();
    if (!engine.start(atcore::make_test_script_workflow(std::move(parsed.script), report))) {
        engine.reset(true);
        serial->close();
        return 1;
    }

    while (engine.status() == atcore::EngineStatus::Running ||
           engine.status() == atcore::EngineStatus::WaitingInteractive) {
        engine.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    engine.reset(true);
    serial->close();
    return report->all_passed() ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    std::string port;
    std::string script_path;
    int baud = 115200;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else if (arg == "--port" && i + 1 < argc) {
            port = argv[++i];
        } else if (arg == "--baud" && i + 1 < argc) {
            baud = std::atoi(argv[++i]);
        } else if (arg == "--script" && i + 1 < argc) {
            script_path = argv[++i];
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage();
            return 1;
        }
    }

    if (!script_path.empty()) {
        if (port.empty()) {
            std::cerr << "Error: --port is required when running --script\n";
            return 1;
        }
        return run_cli_script(port, baud, script_path);
    }

    // Enable native Per-Monitor DPI awareness so Windows never stretches the window bitmap.
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
#ifdef _WIN32
    {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        if (HMODULE user32 = GetModuleHandleA("user32.dll")) {
            auto fn = reinterpret_cast<SetDpiCtxFn>(
                reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
            if (fn) {
                fn(reinterpret_cast<HANDLE>(-4));  // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
            } else {
                SetProcessDPIAware();
            }
        }
    }
#endif

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << "\n";
        return 1;
    }

    float ddpi = 96.0f;
    if (SDL_GetDisplayDPI(0, &ddpi, nullptr, nullptr) != 0 || ddpi <= 0.0f) {
        ddpi = 96.0f;
    }
    const float ui_scale = std::clamp(ddpi / 96.0f, 1.0f, 2.5f);

#ifdef __APPLE__
    const char* glsl_version = "#version 150";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#else
    const char* glsl_version = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_Window* window = SDL_CreateWindow(
        "AT Command Test - TDLOGY / Linh Kien Thu Duc",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        static_cast<int>(std::round(1140.0f * ui_scale)),
        static_cast<int>(std::round(720.0f * ui_scale)),
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_SetWindowMinimumSize(
        window,
        static_cast<int>(std::round(840.0f * ui_scale)),
        static_cast<int>(std::round(540.0f * ui_scale)));

    // Attach embedded app icon (works on both Windows and Linux from any cwd).
    SDL_Surface* icon_surface = SDL_CreateRGBSurfaceWithFormatFrom(
        const_cast<uint8_t*>(atui::kAppIconRgba),
        static_cast<int>(atui::kAppIconWidth),
        static_cast<int>(atui::kAppIconHeight),
        32,
        static_cast<int>(atui::kAppIconWidth * 4),
        SDL_PIXELFORMAT_RGBA32);
    if (icon_surface) {
        SDL_SetWindowIcon(window, icon_surface);
        SDL_FreeSurface(icon_surface);
    }

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    {
        atui::MainApp app;
        if (argc > 0 && argv[0]) {
            std::error_code ec;
            auto exe_path = std::filesystem::absolute(argv[0], ec);
            if (!ec) {
                app.set_executable_dir(exe_path.parent_path().string());
            }
        }
        int win_w = 0, win_h = 0, draw_w = 0, draw_h = 0;
        SDL_GetWindowSize(window, &win_w, &win_h);
        SDL_GL_GetDrawableSize(window, &draw_w, &draw_h);
        const float fb_scale = (win_w > 0) ? (static_cast<float>(draw_w) / static_cast<float>(win_w)) : 1.0f;

        app.load_fonts(ui_scale, fb_scale);
        app.apply_theme(ui_scale);

        ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
        ImGui_ImplOpenGL3_Init(glsl_version);

        bool running = true;
        while (running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL2_ProcessEvent(&event);
                if (event.type == SDL_QUIT) {
                    running = false;
                }
                if (event.type == SDL_WINDOWEVENT &&
                    event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window)) {
                    running = false;
                }
            }

            app.tick();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();

            app.render();

            ImGui::Render();
            glViewport(0, 0, static_cast<int>(io.DisplaySize.x), static_cast<int>(io.DisplaySize.y));
            glClearColor(0.898f, 0.914f, 0.941f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            SDL_GL_SwapWindow(window);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
