#include "boids.hpp"

#include <assert.h>
#include <string.h>
#include <SDL3/SDL_stdinc.h>

constexpr f32 ALIGNMENT_WEIGHT = 1.0f;
constexpr f32 COHESION_WEIGHT = 1.0f;
constexpr f32 SEPARATION_WEIGHT = 15.0f;

constexpr i32 GRID_WIDTH = (i32)(WORLD_WIDTH / NEIGHBOR_RADIUS);
constexpr i32 GRID_HEIGHT = (i32)(WORLD_HEIGHT / NEIGHBOR_RADIUS);
constexpr i32 GRID_CELL_COUNT = GRID_WIDTH * GRID_HEIGHT;
static_assert(GRID_WIDTH >= 3 && GRID_HEIGHT >= 3, "the 3x3 neighbor search would visit the same cell twice");

// Copy of the boids sorted by cell, so the neighbor search reads each cell as one contiguous range.
struct BoidsGrid {
    i32 cell_start[GRID_CELL_COUNT + 1];
    i32 cell_cursor[GRID_CELL_COUNT];
    i32 boid_cell[BOID_COUNT];
    f32 pos_x[BOID_COUNT];
    f32 pos_y[BOID_COUNT];
    f32 vel_x[BOID_COUNT];
    f32 vel_y[BOID_COUNT];
};

static BoidsGrid g_grid;

void boids_init(Boids *boids) {
    assert(boids && "boids_init needs a Boids instance");

    boids->min_speed = 60.0f;
    boids->max_speed = 140.0f;
    boids->separation_radius = 12.0f;
    for (i32 i = 0; i < BOID_COUNT; i++) {
        f32 angle = SDL_randf() * 2.0f * SDL_PI_F;
        f32 speed = boids->min_speed + SDL_randf() * (boids->max_speed - boids->min_speed);
        boids->pos_x[i] = SDL_randf() * WORLD_WIDTH;
        boids->pos_y[i] = SDL_randf() * WORLD_HEIGHT;
        boids->vel_x[i] = SDL_cosf(angle) * speed;
        boids->vel_y[i] = SDL_sinf(angle) * speed;
    }
}

void boids_update(Boids *boids, f32 dt) {
    assert(boids && "boids_update needs a Boids instance");
    assert(boids->min_speed <= boids->max_speed && "speed range is inverted");
    assert(boids->separation_radius <= NEIGHBOR_RADIUS && "separation only sees boids inside the neighbor radius");

    f32 separation_radius_sq = boids->separation_radius * boids->separation_radius;
    memset(g_grid.cell_start, 0, sizeof(g_grid.cell_start));
    for (i32 i = 0; i < BOID_COUNT; i++) {
        // Wrapping a tiny negative position can round up to exactly the world size.
        i32 cell_x = SDL_min((i32)(boids->pos_x[i] * (GRID_WIDTH / WORLD_WIDTH)), GRID_WIDTH - 1);
        i32 cell_y = SDL_min((i32)(boids->pos_y[i] * (GRID_HEIGHT / WORLD_HEIGHT)), GRID_HEIGHT - 1);
        i32 cell = cell_y * GRID_WIDTH + cell_x;
        g_grid.boid_cell[i] = cell;
        g_grid.cell_start[cell + 1]++;
    }
    for (i32 cell = 0; cell < GRID_CELL_COUNT; cell++) {
        g_grid.cell_start[cell + 1] += g_grid.cell_start[cell];
    }
    memcpy(g_grid.cell_cursor, g_grid.cell_start, sizeof(g_grid.cell_cursor));
    for (i32 i = 0; i < BOID_COUNT; i++) {
        i32 sorted = g_grid.cell_cursor[g_grid.boid_cell[i]]++;
        g_grid.pos_x[sorted] = boids->pos_x[i];
        g_grid.pos_y[sorted] = boids->pos_y[i];
        g_grid.vel_x[sorted] = boids->vel_x[i];
        g_grid.vel_y[sorted] = boids->vel_y[i];
    }

    for (i32 cell = 0; cell < GRID_CELL_COUNT; cell++) {
        i32 cell_x = cell % GRID_WIDTH;
        i32 cell_y = cell / GRID_WIDTH;
        i32 neighbor_cells[9];
        for (i32 n = 0; n < 9; n++) {
            i32 neighbor_x = (cell_x + n % 3 - 1 + GRID_WIDTH) % GRID_WIDTH;
            i32 neighbor_y = (cell_y + n / 3 - 1 + GRID_HEIGHT) % GRID_HEIGHT;
            neighbor_cells[n] = neighbor_y * GRID_WIDTH + neighbor_x;
        }

        for (i32 i = g_grid.cell_start[cell]; i < g_grid.cell_start[cell + 1]; i++) {
            f32 pos_x = g_grid.pos_x[i];
            f32 pos_y = g_grid.pos_y[i];
            f32 vel_x = g_grid.vel_x[i];
            f32 vel_y = g_grid.vel_y[i];

            i32 neighbor_count = 0;
            f32 sum_vel_x = 0.0f;
            f32 sum_vel_y = 0.0f;
            f32 sum_offset_x = 0.0f;
            f32 sum_offset_y = 0.0f;
            f32 separation_x = 0.0f;
            f32 separation_y = 0.0f;
            for (i32 n = 0; n < 9; n++) {
                i32 neighbor_cell = neighbor_cells[n];
                for (i32 j = g_grid.cell_start[neighbor_cell]; j < g_grid.cell_start[neighbor_cell + 1]; j++) {
                    if (j == i) {
                        continue;
                    }

                    // The world wraps around, so the shortest offset to a neighbor can cross an edge.
                    f32 offset_x = g_grid.pos_x[j] - pos_x;
                    f32 offset_y = g_grid.pos_y[j] - pos_y;
                    if (offset_x > WORLD_WIDTH * 0.5f) {
                        offset_x -= WORLD_WIDTH;
                    } else if (offset_x < -WORLD_WIDTH * 0.5f) {
                        offset_x += WORLD_WIDTH;
                    }
                    if (offset_y > WORLD_HEIGHT * 0.5f) {
                        offset_y -= WORLD_HEIGHT;
                    } else if (offset_y < -WORLD_HEIGHT * 0.5f) {
                        offset_y += WORLD_HEIGHT;
                    }

                    f32 distance_sq = offset_x * offset_x + offset_y * offset_y;
                    if (distance_sq > NEIGHBOR_RADIUS * NEIGHBOR_RADIUS) {
                        continue;
                    }

                    neighbor_count++;
                    sum_vel_x += g_grid.vel_x[j];
                    sum_vel_y += g_grid.vel_y[j];
                    sum_offset_x += offset_x;
                    sum_offset_y += offset_y;
                    if (distance_sq < separation_radius_sq) {
                        separation_x -= offset_x;
                        separation_y -= offset_y;
                    }
                }
            }

            if (neighbor_count > 0) {
                f32 inv_count = 1.0f / (f32)neighbor_count;
                f32 alignment_x = sum_vel_x * inv_count - vel_x;
                f32 alignment_y = sum_vel_y * inv_count - vel_y;
                f32 cohesion_x = sum_offset_x * inv_count;
                f32 cohesion_y = sum_offset_y * inv_count;
                vel_x += (alignment_x * ALIGNMENT_WEIGHT + cohesion_x * COHESION_WEIGHT +
                          separation_x * SEPARATION_WEIGHT) * dt;
                vel_y += (alignment_y * ALIGNMENT_WEIGHT + cohesion_y * COHESION_WEIGHT +
                          separation_y * SEPARATION_WEIGHT) * dt;
            }

            f32 speed = SDL_sqrtf(vel_x * vel_x + vel_y * vel_y);
            if (speed > boids->max_speed) {
                vel_x *= boids->max_speed / speed;
                vel_y *= boids->max_speed / speed;
            } else if (speed < boids->min_speed && speed > 0.0f) {
                vel_x *= boids->min_speed / speed;
                vel_y *= boids->min_speed / speed;
            }

            pos_x += vel_x * dt;
            pos_y += vel_y * dt;
            if (pos_x < 0.0f) {
                pos_x += WORLD_WIDTH;
            } else if (pos_x >= WORLD_WIDTH) {
                pos_x -= WORLD_WIDTH;
            }
            if (pos_y < 0.0f) {
                pos_y += WORLD_HEIGHT;
            } else if (pos_y >= WORLD_HEIGHT) {
                pos_y -= WORLD_HEIGHT;
            }

            boids->pos_x[i] = pos_x;
            boids->pos_y[i] = pos_y;
            boids->vel_x[i] = vel_x;
            boids->vel_y[i] = vel_y;
        }
    }
}
