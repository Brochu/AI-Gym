#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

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
    SDL_SetRenderLogicalPresentation(renderer, (i32)WORLD_WIDTH, (i32)WORLD_HEIGHT,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    boids_init(&g_boids);

    u64 last_ticks = SDL_GetTicksNS();
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
                running = false;
            }
        }

        u64 ticks = SDL_GetTicksNS();
        f32 dt = SDL_min((f32)(ticks - last_ticks) / (f32)SDL_NS_PER_SECOND, MAX_FRAME_DT);
        last_ticks = ticks;

        boids_update(&g_boids, dt);
        render_frame(renderer, &g_boids);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
