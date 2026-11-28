#include "boids.hpp"

#include <assert.h>
#include <string.h>
#include <SDL3/SDL_stdinc.h>

// Copy of the boids sorted by cell, so the neighbor search reads each cell as one contiguous range.
struct BoidsGrid {
    i32 width;
    i32 height;
    i32 cell_count;
    i32 *cell_start;
    i32 *cell_cursor;
    i32 *boid_cell;
    f32 *pos_x;
    f32 *pos_y;
    f32 *vel_x;
    f32 *vel_y;
};

static BoidsGrid g_grid;

void boids_init(Boids *boids, BoidsSettings *settings, Arena *arena) {
    assert(boids && "boids_init needs a Boids instance");
    assert(settings && arena && "boids_init needs settings and an arena");

    i32 count = settings->boid_count;
    boids->settings = *settings;
    boids->pos_x = arena_push<f32>(arena, count);
    boids->pos_y = arena_push<f32>(arena, count);
    boids->vel_x = arena_push<f32>(arena, count);
    boids->vel_y = arena_push<f32>(arena, count);

    g_grid.width = (i32)(settings->world_width / settings->neighbor_radius);
    g_grid.height = (i32)(settings->world_height / settings->neighbor_radius);
    assert(g_grid.width >= 3 && g_grid.height >= 3 && "the 3x3 neighbor search would visit the same cell twice");
    g_grid.cell_count = g_grid.width * g_grid.height;
    g_grid.cell_start = arena_push<i32>(arena, g_grid.cell_count + 1);
    g_grid.cell_cursor = arena_push<i32>(arena, g_grid.cell_count);
    g_grid.boid_cell = arena_push<i32>(arena, count);
    g_grid.pos_x = arena_push<f32>(arena, count);
    g_grid.pos_y = arena_push<f32>(arena, count);
    g_grid.vel_x = arena_push<f32>(arena, count);
    g_grid.vel_y = arena_push<f32>(arena, count);

    for (i32 i = 0; i < count; i++) {
        f32 angle = SDL_randf() * 2.0f * SDL_PI_F;
        f32 speed = settings->min_speed + SDL_randf() * (settings->max_speed - settings->min_speed);
        boids->pos_x[i] = SDL_randf() * settings->world_width;
        boids->pos_y[i] = SDL_randf() * settings->world_height;
        boids->vel_x[i] = SDL_cosf(angle) * speed;
        boids->vel_y[i] = SDL_sinf(angle) * speed;
    }
}

void boids_update(Boids *boids, f32 dt) {
    assert(boids && "boids_update needs a Boids instance");
    BoidsSettings *settings = &boids->settings;
    assert(settings->min_speed <= settings->max_speed && "speed range is inverted");
    assert(settings->separation_radius <= settings->neighbor_radius &&
           "separation only sees boids inside the neighbor radius");

    i32 count = settings->boid_count;
    f32 world_width = settings->world_width;
    f32 world_height = settings->world_height;
    f32 neighbor_radius_sq = settings->neighbor_radius * settings->neighbor_radius;
    f32 separation_radius_sq = settings->separation_radius * settings->separation_radius;
    f32 cells_per_unit_x = (f32)g_grid.width / world_width;
    f32 cells_per_unit_y = (f32)g_grid.height / world_height;
    memset(g_grid.cell_start, 0, sizeof(i32) * (g_grid.cell_count + 1));
    for (i32 i = 0; i < count; i++) {
        // Wrapping a tiny negative position can round up to exactly the world size.
        i32 cell_x = SDL_min((i32)(boids->pos_x[i] * cells_per_unit_x), g_grid.width - 1);
        i32 cell_y = SDL_min((i32)(boids->pos_y[i] * cells_per_unit_y), g_grid.height - 1);
        i32 cell = cell_y * g_grid.width + cell_x;
        g_grid.boid_cell[i] = cell;
        g_grid.cell_start[cell + 1]++;
    }
    for (i32 cell = 0; cell < g_grid.cell_count; cell++) {
        g_grid.cell_start[cell + 1] += g_grid.cell_start[cell];
    }
    memcpy(g_grid.cell_cursor, g_grid.cell_start, sizeof(i32) * g_grid.cell_count);
    for (i32 i = 0; i < count; i++) {
        i32 sorted = g_grid.cell_cursor[g_grid.boid_cell[i]]++;
        g_grid.pos_x[sorted] = boids->pos_x[i];
        g_grid.pos_y[sorted] = boids->pos_y[i];
        g_grid.vel_x[sorted] = boids->vel_x[i];
        g_grid.vel_y[sorted] = boids->vel_y[i];
    }

    for (i32 cell = 0; cell < g_grid.cell_count; cell++) {
        i32 cell_x = cell % g_grid.width;
        i32 cell_y = cell / g_grid.width;
        i32 neighbor_cells[9];
        for (i32 n = 0; n < 9; n++) {
            i32 neighbor_x = (cell_x + n % 3 - 1 + g_grid.width) % g_grid.width;
            i32 neighbor_y = (cell_y + n / 3 - 1 + g_grid.height) % g_grid.height;
            neighbor_cells[n] = neighbor_y * g_grid.width + neighbor_x;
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
                    if (offset_x > world_width * 0.5f) {
                        offset_x -= world_width;
                    } else if (offset_x < -world_width * 0.5f) {
                        offset_x += world_width;
                    }
                    if (offset_y > world_height * 0.5f) {
                        offset_y -= world_height;
                    } else if (offset_y < -world_height * 0.5f) {
                        offset_y += world_height;
                    }

                    f32 distance_sq = offset_x * offset_x + offset_y * offset_y;
                    if (distance_sq > neighbor_radius_sq) {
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
                vel_x += (alignment_x * settings->alignment_weight + cohesion_x * settings->cohesion_weight +
                          separation_x * settings->separation_weight) * dt;
                vel_y += (alignment_y * settings->alignment_weight + cohesion_y * settings->cohesion_weight +
                          separation_y * settings->separation_weight) * dt;
            }

            f32 speed = SDL_sqrtf(vel_x * vel_x + vel_y * vel_y);
            if (speed > settings->max_speed) {
                vel_x *= settings->max_speed / speed;
                vel_y *= settings->max_speed / speed;
            } else if (speed < settings->min_speed && speed > 0.0f) {
                vel_x *= settings->min_speed / speed;
                vel_y *= settings->min_speed / speed;
            }

            pos_x += vel_x * dt;
            pos_y += vel_y * dt;
            if (pos_x < 0.0f) {
                pos_x += world_width;
            } else if (pos_x >= world_width) {
                pos_x -= world_width;
            }
            if (pos_y < 0.0f) {
                pos_y += world_height;
            } else if (pos_y >= world_height) {
                pos_y -= world_height;
            }

            boids->pos_x[i] = pos_x;
            boids->pos_y[i] = pos_y;
            boids->vel_x[i] = vel_x;
            boids->vel_y[i] = vel_y;
        }
    }
}
