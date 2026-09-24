#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlrenderer3.h"
#include "boids.hpp"
#include "render.hpp"

constexpr f32 MAX_FRAME_DT = 0.05f;

static Boids g_boids;

int main(int, char **) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Boids", (i32)WORLD_WIDTH, (i32)WORLD_HEIGHT, SDL_WINDOW_RESIZABLE, &window,
                                     &renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer failed: %s", SDL_GetError());
        SDL_Quit();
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

    boids_init(&g_boids);

    u64 last_ticks = SDL_GetTicksNS();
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
        ImGui::DragFloatRange2("Speed", &g_boids.min_speed, &g_boids.max_speed, 1.0f, 10.0f, 400.0f, "Min: %.0f",
                               "Max: %.0f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderFloat("Separation radius", &g_boids.separation_radius, 0.0f, NEIGHBOR_RADIUS, "%.1f",
                           ImGuiSliderFlags_AlwaysClamp);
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
    return 0;
}
