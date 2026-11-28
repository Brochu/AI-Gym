#pragma once

#include <SDL3/SDL_render.h>

#include "imgui.h"
#include "boids.hpp"

/**
 * Allocates the vertex buffer the boids are drawn from.
 *
 * @param arena      Arena the vertices are pushed into. Must outlive rendering.
 * @param boid_count Largest number of boids render_frame will draw.
 */
void render_init(Arena *arena, i32 boid_count);

/**
 * Clears the frame, draws every boid as a triangle pointing along its velocity, draws the UI on top and presents the
 * result. The world is letterboxed to fit the window while the UI is drawn in window coordinates.
 *
 * @param renderer     Renderer of the window to draw into.
 * @param boids        Boids to draw. At most the boid_count given to render_init.
 * @param ui_draw_data Result of ImGui::Render() for this frame.
 */
void render_frame(SDL_Renderer *renderer, Boids *boids, ImDrawData *ui_draw_data);
