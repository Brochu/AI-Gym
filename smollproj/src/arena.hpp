#pragma once

#include <assert.h>
#include <SDL3/SDL_log.h>

#include "types.hpp"

struct Arena {
    char *name;
    u8 *base;
    u64 size;
    u64 used;
};

/**
 * Allocates the arena's whole block up front.
 *
 * @param arena Arena to initialize. Every field is written.
 * @param name  Name logged when the arena runs out of space, so its size can be adjusted.
 * @param size  Size of the block in bytes.
 * @return false if the block could not be allocated; the error is logged.
 */
bool arena_init(Arena *arena, char *name, u64 size);

/**
 * Frees the arena's block. Every pointer pushed from it becomes invalid.
 *
 * @param arena Arena to release.
 */
void arena_shutdown(Arena *arena);

/**
 * Reserves an uninitialized array from the arena. Running out of space is an assert.
 *
 * @param arena Arena to push from.
 * @param count Number of elements.
 * @return Pointer to the first element, aligned for T.
 */
template <typename T> T *arena_push(Arena *arena, i64 count) {
    assert(arena && arena->base && "arena_push needs an initialized arena");
    assert(count >= 0 && "arena_push needs a non-negative count");

    u64 start = (arena->used + alignof(T) - 1) & ~(u64)(alignof(T) - 1);
    u64 end = start + sizeof(T) * (u64)count;
    if (end > arena->size) {
        SDL_Log("Arena '%s' is out of space: needs %llu of %llu bytes", arena->name, end, arena->size);
        assert(false && "arena is out of space, the log names which one");
    }
    arena->used = end;
    return (T *)(arena->base + start);
}
