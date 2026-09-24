#pragma once

#include <SDL3/SDL_render.h>

#include "imgui.h"
#include "boids.hpp"

/**
 * Clears the frame, draws every boid as a triangle pointing along its velocity, draws the UI on top and presents the
 * result. The world is letterboxed to fit the window while the UI is drawn in window coordinates.
 *
 * @param renderer     Renderer of the window to draw into.
 * @param boids        Boids to draw.
 * @param ui_draw_data Result of ImGui::Render() for this frame.
 */
void render_frame(SDL_Renderer *renderer, Boids *boids, ImDrawData *ui_draw_data);
