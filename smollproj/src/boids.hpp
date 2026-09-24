#pragma once

#include "types.hpp"

constexpr i32 BOID_COUNT = 1024;
constexpr f32 WORLD_WIDTH = 1280.0f;
constexpr f32 WORLD_HEIGHT = 720.0f;
constexpr f32 NEIGHBOR_RADIUS = 32.0f;

struct Boids {
    f32 min_speed;
    f32 max_speed;
    f32 separation_radius;
    f32 pos_x[BOID_COUNT];
    f32 pos_y[BOID_COUNT];
    f32 vel_x[BOID_COUNT];
    f32 vel_y[BOID_COUNT];
};

/**
 * Sets the default tuning values and scatters every boid at a random position inside the world with a random heading
 * and speed.
 *
 * @param boids Boids to initialize. Every field is written.
 */
void boids_init(Boids *boids);

/**
 * Advances the flock by one step: applies separation, alignment and cohesion from neighbors, clamps the speed,
 * moves every boid and wraps positions around the world edges.
 * Boids are reordered by spatial cell on every update, so an index does not identify the same boid across updates.
 *
 * @param boids Boids to advance in place. Requires min_speed <= max_speed and separation_radius <= NEIGHBOR_RADIUS.
 * @param dt    Elapsed time in seconds.
 */
void boids_update(Boids *boids, f32 dt);
