#pragma once

#include "types.hpp"
#include "arena.hpp"

struct BoidsSettings {
    i32 boid_count;
    f32 world_width;
    f32 world_height;
    f32 neighbor_radius;
    f32 min_speed;
    f32 max_speed;
    f32 separation_radius;
    f32 alignment_weight;
    f32 cohesion_weight;
    f32 separation_weight;
};

struct Boids {
    BoidsSettings settings;
    f32 *pos_x;
    f32 *pos_y;
    f32 *vel_x;
    f32 *vel_y;
};

/**
 * Copies the settings, allocates the boids and the neighbor search grid, and scatters every boid at a random position
 * inside the world with a random heading and speed.
 *
 * @param boids    Boids to initialize. Every field is written.
 * @param settings Settings to simulate with. The world must be at least 3 neighbor radii wide and tall.
 * @param arena    Arena the boid arrays and the grid are pushed into. Must outlive the boids.
 */
void boids_init(Boids *boids, BoidsSettings *settings, Arena *arena);

/**
 * Advances the flock by one step: applies separation, alignment and cohesion from neighbors, clamps the speed,
 * moves every boid and wraps positions around the world edges.
 * Boids are reordered by spatial cell on every update, so an index does not identify the same boid across updates.
 *
 * @param boids Boids to advance in place. Requires min_speed <= max_speed and separation_radius <= neighbor_radius.
 * @param dt    Elapsed time in seconds.
 */
void boids_update(Boids *boids, f32 dt);
