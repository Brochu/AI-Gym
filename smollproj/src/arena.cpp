#include "arena.hpp"

#include <SDL3/SDL_stdinc.h>

bool arena_init(Arena *arena, char *name, u64 size) {
    assert(arena && "arena_init needs an Arena instance");
    assert(name && size > 0 && "arena_init needs a name and a size");

    arena->name = name;
    arena->base = (u8 *)SDL_malloc(size);
    arena->size = size;
    arena->used = 0;
    if (!arena->base) {
        SDL_Log("Could not allocate %llu bytes for arena '%s'", size, name);
        arena->size = 0;
        return false;
    }
    return true;
}

void arena_shutdown(Arena *arena) {
    assert(arena && "arena_shutdown needs an Arena instance");

    SDL_free(arena->base);
    arena->base = nullptr;
    arena->size = 0;
    arena->used = 0;
}
