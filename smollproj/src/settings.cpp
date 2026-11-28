#include "settings.hpp"

#include <assert.h>
#include <stddef.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>

constexpr i64 SETTINGS_FILE_MAX_SIZE = 4096;
constexpr i64 SETTINGS_VALUE_MAX_LENGTH = 31;

enum SettingId {
    SETTING_BOID_COUNT,
    SETTING_WORLD_WIDTH,
    SETTING_WORLD_HEIGHT,
    SETTING_NEIGHBOR_RADIUS,
    SETTING_MIN_SPEED,
    SETTING_MAX_SPEED,
    SETTING_SEPARATION_RADIUS,
    SETTING_ALIGNMENT_WEIGHT,
    SETTING_COHESION_WEIGHT,
    SETTING_SEPARATION_WEIGHT,
    SETTING_COUNT,
};

struct SettingField {
    char *name;
    u32 offset;
    bool is_int;
    f32 default_value;
    f32 min;
    f32 max;
};

// The largest boid count and grid these ranges allow must fit in PROGRAM_ARENA_SIZE (main.cpp).
static SettingField SETTING_FIELDS[] = {
    {"boid_count", offsetof(BoidsSettings, boid_count), true, 1024.0f, 1.0f, 100000.0f},
    {"world_width", offsetof(BoidsSettings, world_width), false, 1280.0f, 64.0f, 4096.0f},
    {"world_height", offsetof(BoidsSettings, world_height), false, 720.0f, 64.0f, 4096.0f},
    {"neighbor_radius", offsetof(BoidsSettings, neighbor_radius), false, 32.0f, 8.0f, 256.0f},
    {"min_speed", offsetof(BoidsSettings, min_speed), false, 60.0f, SPEED_RANGE_MIN, SPEED_RANGE_MAX},
    {"max_speed", offsetof(BoidsSettings, max_speed), false, 140.0f, SPEED_RANGE_MIN, SPEED_RANGE_MAX},
    {"separation_radius", offsetof(BoidsSettings, separation_radius), false, 12.0f, 0.0f, 256.0f},
    {"alignment_weight", offsetof(BoidsSettings, alignment_weight), false, 1.0f, 0.0f, 100.0f},
    {"cohesion_weight", offsetof(BoidsSettings, cohesion_weight), false, 1.0f, 0.0f, 100.0f},
    {"separation_weight", offsetof(BoidsSettings, separation_weight), false, 15.0f, 0.0f, 100.0f},
};
static_assert(SDL_arraysize(SETTING_FIELDS) == SETTING_COUNT, "SETTING_FIELDS must list every SettingId in order");

bool settings_load(BoidsSettings *settings, char *path) {
    assert(settings && "settings_load needs a BoidsSettings instance");
    assert(path && "settings_load needs a path");

    u8 *settings_bytes = (u8 *)settings;
    for (i32 id = 0; id < SETTING_COUNT; id++) {
        SettingField *field = &SETTING_FIELDS[id];
        if (field->is_int) {
            *(i32 *)(settings_bytes + field->offset) = (i32)field->default_value;
        } else {
            *(f32 *)(settings_bytes + field->offset) = field->default_value;
        }
    }

    SDL_PathInfo path_info = {};
    if (!SDL_GetPathInfo(path, &path_info)) {
        SDL_Log("No settings file at %s, using the defaults", path);
        return true;
    }
    if (path_info.type != SDL_PATHTYPE_FILE) {
        SDL_Log("%s: not a file", path);
        return false;
    }
    if (path_info.size > (u64)SETTINGS_FILE_MAX_SIZE) {
        SDL_Log("%s: file is larger than %lld bytes", path, SETTINGS_FILE_MAX_SIZE);
        return false;
    }

    char text[SETTINGS_FILE_MAX_SIZE];
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (!file) {
        SDL_Log("%s: could not open: %s", path, SDL_GetError());
        return false;
    }
    u64 text_size = SDL_ReadIO(file, text, path_info.size);
    SDL_CloseIO(file);
    if (text_size != path_info.size) {
        SDL_Log("%s: could not read: %s", path, SDL_GetError());
        return false;
    }

    i32 setting_lines[SETTING_COUNT] = {};
    char *cursor = text;
    char *text_end = text + text_size;
    for (i32 line_number = 1; cursor < text_end; line_number++) {
        char *line = cursor;
        while (cursor < text_end && *cursor != '\n') {
            cursor++;
        }
        char *line_end = cursor;
        cursor++;

        for (char *c = line; c < line_end; c++) {
            if (*c == '#') {
                line_end = c;
                break;
            }
        }
        while (line < line_end && SDL_isspace(*line)) {
            line++;
        }
        while (line_end > line && SDL_isspace(line_end[-1])) {
            line_end--;
        }
        if (line == line_end) {
            continue;
        }

        char *equals = line;
        while (equals < line_end && *equals != '=') {
            equals++;
        }
        if (equals == line_end) {
            SDL_Log("%s:%d: expected \"key = value\"", path, line_number);
            return false;
        }
        char *key = line;
        char *key_end = equals;
        while (key_end > key && SDL_isspace(key_end[-1])) {
            key_end--;
        }
        i32 key_length = (i32)(key_end - key);
        char *value = equals + 1;
        while (value < line_end && SDL_isspace(*value)) {
            value++;
        }
        i32 value_length = (i32)(line_end - value);

        i32 id = 0;
        while (id < SETTING_COUNT && !((i32)SDL_strlen(SETTING_FIELDS[id].name) == key_length &&
                                       SDL_memcmp(SETTING_FIELDS[id].name, key, key_length) == 0)) {
            id++;
        }
        if (id == SETTING_COUNT) {
            SDL_Log("%s:%d: unknown key '%.*s'", path, line_number, key_length, key);
            return false;
        }
        SettingField *field = &SETTING_FIELDS[id];
        if (setting_lines[id] != 0) {
            SDL_Log("%s:%d: '%s' is already set on line %d", path, line_number, field->name, setting_lines[id]);
            return false;
        }
        if (value_length == 0) {
            SDL_Log("%s:%d: '%s' has no value", path, line_number, field->name);
            return false;
        }
        if (value_length > SETTINGS_VALUE_MAX_LENGTH) {
            SDL_Log("%s:%d: value of '%s' is longer than %lld characters", path, line_number, field->name,
                    SETTINGS_VALUE_MAX_LENGTH);
            return false;
        }

        char value_text[SETTINGS_VALUE_MAX_LENGTH + 1];
        SDL_memcpy(value_text, value, value_length);
        value_text[value_length] = '\0';
        char *parse_end = nullptr;
        f64 number = field->is_int ? (f64)SDL_strtoll(value_text, &parse_end, 10) : SDL_strtod(value_text, &parse_end);
        if (parse_end != value_text + value_length) {
            SDL_Log("%s:%d: '%s' is not %s", path, line_number, value_text, field->is_int ? "an integer" : "a number");
            return false;
        }
        if (!(number >= field->min && number <= field->max)) {
            SDL_Log("%s:%d: %s = %s is outside [%g, %g]", path, line_number, field->name, value_text, field->min,
                    field->max);
            return false;
        }

        if (field->is_int) {
            *(i32 *)(settings_bytes + field->offset) = (i32)number;
        } else {
            *(f32 *)(settings_bytes + field->offset) = (f32)number;
        }
        setting_lines[id] = line_number;
    }

    // A setting left at its default has line 0, so the max is the line of the setting the file got wrong.
    if (settings->min_speed > settings->max_speed) {
        SDL_Log("%s:%d: min_speed (%g) is greater than max_speed (%g)", path,
                SDL_max(setting_lines[SETTING_MIN_SPEED], setting_lines[SETTING_MAX_SPEED]), settings->min_speed,
                settings->max_speed);
        return false;
    }
    if (settings->separation_radius > settings->neighbor_radius) {
        SDL_Log("%s:%d: separation_radius (%g) is greater than neighbor_radius (%g)", path,
                SDL_max(setting_lines[SETTING_SEPARATION_RADIUS], setting_lines[SETTING_NEIGHBOR_RADIUS]),
                settings->separation_radius, settings->neighbor_radius);
        return false;
    }
    if ((i32)(settings->world_width / settings->neighbor_radius) < 3 ||
        (i32)(settings->world_height / settings->neighbor_radius) < 3) {
        i32 world_line = SDL_max(setting_lines[SETTING_WORLD_WIDTH], setting_lines[SETTING_WORLD_HEIGHT]);
        SDL_Log("%s:%d: world (%g x %g) must be at least 3 neighbor_radius (%g) wide and tall", path,
                SDL_max(world_line, setting_lines[SETTING_NEIGHBOR_RADIUS]), settings->world_width,
                settings->world_height, settings->neighbor_radius);
        return false;
    }

    SDL_Log("Loaded settings from %s", path);
    return true;
}

bool settings_save(BoidsSettings *settings, char *path) {
    assert(settings && "settings_save needs a BoidsSettings instance");
    assert(path && "settings_save needs a path");

    SDL_IOStream *file = SDL_IOFromFile(path, "wb");
    if (!file) {
        SDL_Log("%s: could not open for writing: %s", path, SDL_GetError());
        return false;
    }

    u8 *settings_bytes = (u8 *)settings;
    bool written = true;
    for (i32 id = 0; id < SETTING_COUNT; id++) {
        SettingField *field = &SETTING_FIELDS[id];
        size_t line_size = 0;
        if (field->is_int) {
            line_size = SDL_IOprintf(file, "%s = %d\n", field->name, *(i32 *)(settings_bytes + field->offset));
        } else {
            line_size = SDL_IOprintf(file, "%s = %g\n", field->name, *(f32 *)(settings_bytes + field->offset));
        }
        if (line_size == 0) {
            written = false;
        }
    }
    if (!SDL_CloseIO(file)) {
        written = false;
    }

    if (!written) {
        SDL_Log("%s: could not write: %s", path, SDL_GetError());
        return false;
    }
    SDL_Log("Saved settings to %s", path);
    return true;
}
