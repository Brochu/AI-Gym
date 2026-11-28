#pragma once

#include "boids.hpp"

constexpr f32 SPEED_RANGE_MIN = 10.0f;
constexpr f32 SPEED_RANGE_MAX = 400.0f;

/**
 * Fills the settings with their defaults, then overrides them with the file at path. Each non-empty line of the file
 * is "key = value"; '#' starts a comment and keys left out keep their default.
 * A missing file is not an error. Any other problem is logged as "path:line: reason".
 *
 * @param settings Settings to fill. Every field is written.
 * @param path     Null-terminated path of the settings file.
 * @return false if the file exists but cannot be read, or has an unknown key, a duplicate key, or a bad or out of
 *         range value.
 */
bool settings_load(BoidsSettings *settings, char *path);

/**
 * Writes every setting to the file at path as "key = value" lines, replacing its previous content.
 *
 * @param settings Settings to write.
 * @param path     Null-terminated path of the settings file.
 * @return false if the file could not be written; the error is logged.
 */
bool settings_save(BoidsSettings *settings, char *path);
