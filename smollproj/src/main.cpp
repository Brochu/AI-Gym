#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlrenderer3.h"
#include "boids.hpp"
#include "render.hpp"
#include "settings.hpp"

constexpr f32 MAX_FRAME_DT = 0.05f;
// Holds the settings path, the boids, the grid and the vertices for the largest settings settings_load accepts.
constexpr u64 PROGRAM_ARENA_SIZE = 32 * 1024 * 1024;
static constexpr char SETTINGS_FILE_NAME[] = "boids_settings.txt";

static Boids g_boids;

int main(int, char **) {
    Arena program_arena = {};
    if (!arena_init(&program_arena, "program", PROGRAM_ARENA_SIZE)) {
        return 1;
    }

    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("SDL_GetBasePath failed: %s", SDL_GetError());
        arena_shutdown(&program_arena);
        return 1;
    }
    i64 base_path_length = (i64)SDL_strlen(base_path);
    char *settings_path = arena_push<char>(&program_arena, base_path_length + (i64)sizeof(SETTINGS_FILE_NAME));
    SDL_memcpy(settings_path, base_path, base_path_length);
    SDL_memcpy(settings_path + base_path_length, SETTINGS_FILE_NAME, sizeof(SETTINGS_FILE_NAME));

    BoidsSettings settings = {};
    if (!settings_load(&settings, settings_path)) {
        arena_shutdown(&program_arena);
        return 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        arena_shutdown(&program_arena);
        return 1;
    }

    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Boids", (i32)settings.world_width, (i32)settings.world_height,
                                     SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer failed: %s", SDL_GetError());
        SDL_Quit();
        arena_shutdown(&program_arena);
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    boids_init(&g_boids, &settings, &program_arena);
    render_init(&program_arena, settings.boid_count);

    u64 last_ticks = SDL_GetTicksNS();
    bool save_failed = false;
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && !io.WantCaptureKeyboard) {
                running = false;
            }
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Boids", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::DragFloatRange2("Speed", &g_boids.settings.min_speed, &g_boids.settings.max_speed, 1.0f, SPEED_RANGE_MIN,
                               SPEED_RANGE_MAX, "Min: %.0f", "Max: %.0f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderFloat("Separation radius", &g_boids.settings.separation_radius, 0.0f,
                           g_boids.settings.neighbor_radius, "%.1f", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::Button("Save")) {
            save_failed = !settings_save(&g_boids.settings, settings_path);
        }
        if (save_failed) {
            ImGui::SameLine();
            ImGui::TextUnformatted("Save failed");
        }
        ImGui::End();
        ImGui::Render();

        u64 ticks = SDL_GetTicksNS();
        f32 dt = SDL_min((f32)(ticks - last_ticks) / (f32)SDL_NS_PER_SECOND, MAX_FRAME_DT);
        last_ticks = ticks;

        boids_update(&g_boids, dt);
        render_frame(renderer, &g_boids, ImGui::GetDrawData());
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    arena_shutdown(&program_arena);
    return 0;
}
