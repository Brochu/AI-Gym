#include "render.hpp"

#include <assert.h>

#include "backends/imgui_impl_sdlrenderer3.h"

constexpr f32 BOID_LENGTH = 10.0f;
constexpr f32 BOID_HALF_WIDTH = 3.5f;

static SDL_Vertex *g_boid_vertices;
static i32 g_boid_capacity;

void render_init(Arena *arena, i32 boid_count) {
    assert(arena && "render_init needs an arena");

    g_boid_vertices = arena_push<SDL_Vertex>(arena, (i64)boid_count * 3);
    g_boid_capacity = boid_count;
}

void render_frame(SDL_Renderer *renderer, Boids *boids, ImDrawData *ui_draw_data) {
    assert(renderer && "render_frame needs a renderer");
    assert(boids && "render_frame needs a Boids instance");
    assert(ui_draw_data && "render_frame needs the UI draw data");
    assert(boids->settings.boid_count <= g_boid_capacity && "render_init was given fewer boids than render_frame");

    i32 count = boids->settings.boid_count;
    for (i32 i = 0; i < count; i++) {
        f32 speed = SDL_sqrtf(boids->vel_x[i] * boids->vel_x[i] + boids->vel_y[i] * boids->vel_y[i]);
        f32 dir_x = boids->vel_x[i] / speed;
        f32 dir_y = boids->vel_y[i] / speed;
        f32 front_x = boids->pos_x[i] + dir_x * BOID_LENGTH * 0.5f;
        f32 front_y = boids->pos_y[i] + dir_y * BOID_LENGTH * 0.5f;
        f32 back_x = boids->pos_x[i] - dir_x * BOID_LENGTH * 0.5f;
        f32 back_y = boids->pos_y[i] - dir_y * BOID_LENGTH * 0.5f;
        SDL_FColor color = {0.55f + 0.45f * dir_x, 0.55f + 0.45f * dir_y, 1.0f, 1.0f};

        SDL_Vertex *vertex = &g_boid_vertices[i * 3];
        vertex[0].position = {front_x, front_y};
        vertex[0].color = color;
        vertex[0].tex_coord = {0.0f, 0.0f};
        vertex[1].position = {back_x - dir_y * BOID_HALF_WIDTH, back_y + dir_x * BOID_HALF_WIDTH};
        vertex[1].color = color;
        vertex[1].tex_coord = {0.0f, 0.0f};
        vertex[2].position = {back_x + dir_y * BOID_HALF_WIDTH, back_y - dir_x * BOID_HALF_WIDTH};
        vertex[2].color = color;
        vertex[2].tex_coord = {0.0f, 0.0f};
    }

    SDL_SetRenderLogicalPresentation(renderer, (i32)boids->settings.world_width, (i32)boids->settings.world_height,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColorFloat(renderer, 0.05f, 0.06f, 0.09f, 1.0f);
    SDL_RenderClear(renderer);
    SDL_RenderGeometry(renderer, nullptr, g_boid_vertices, count * 3, nullptr, 0);

    // ImGui lays out and receives mouse input in window coordinates, so it has to skip the world letterboxing.
    SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    ImGui_ImplSDLRenderer3_RenderDrawData(ui_draw_data, renderer);
    SDL_RenderPresent(renderer);
}
