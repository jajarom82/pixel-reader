#ifndef SETTINGS_STORE_H_
#define SETTINGS_STORE_H_

#include <cstdint>
#include "./reader/progress_reporting.h"

#include <SDL/SDL_video.h>

#include <optional>
#include <string>

struct StateStore;

// Title bar
std::optional<bool> settings_get_show_title_bar(const StateStore &state_store);
void settings_set_show_title_bar(StateStore &state_store, bool show_title_bar);

// Progress reporting
std::optional<ProgressReporting> settings_get_progress_reporting(const StateStore &state_store);
void settings_set_progress_reporting(StateStore &state_store, ProgressReporting progress_reporting);

// Color theme
std::optional<std::string> settings_get_color_theme(const StateStore &state_store);
void settings_set_color_theme(StateStore &state_store, const std::string &color_theme);

// Font name
std::optional<std::string> settings_get_font_name(const StateStore &state_store);
void settings_set_font_name(StateStore &state_store, const std::string &font_name);

// Font size
std::optional<uint32_t> settings_get_font_size(const StateStore &state_store);
void settings_set_font_size(StateStore &state_store, uint32_t font_size);

// Auto-scroll speed
std::optional<uint32_t> settings_get_auto_scroll_speed(const StateStore &state_store);
void settings_set_auto_scroll_speed(StateStore &state_store, uint32_t speed);

// Rotation
std::optional<std::string> settings_get_rotation(const StateStore &state_store);
void settings_set_rotation(StateStore &state_store, const std::string &rotation);

// Custom theme colors
std::optional<SDL_Color> settings_get_custom_background_color(const StateStore &state_store);
void settings_set_custom_background_color(StateStore &state_store, SDL_Color color);
std::optional<SDL_Color> settings_get_custom_main_text_color(const StateStore &state_store);
void settings_set_custom_main_text_color(StateStore &state_store, SDL_Color color);

// Dictionary used by word lookup: the name of an installed dictionary file
// (see DICTIONARY_DIR), default "en"
std::optional<std::string> settings_get_dictionary(const StateStore &state_store);
void settings_set_dictionary(StateStore &state_store, const std::string &name);

// Browse view mode ("list" or "gallery")
std::optional<std::string> settings_get_browse_view_mode(const StateStore &state_store);
void settings_set_browse_view_mode(StateStore &state_store, const std::string &mode);

#endif
