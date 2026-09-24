#pragma once

#include <SDL3/SDL_render.h>

#include "boids.hpp"

/**
 * Clears the frame, draws every boid as a triangle pointing along its velocity and presents the result.
 *
 * @param renderer Renderer whose logical presentation matches WORLD_WIDTH x WORLD_HEIGHT.
 * @param boids    Boids to draw.
 */
void render_frame(SDL_Renderer *renderer, Boids *boids);
