#include <cstdint>
#include "./gallery_view.h"

#include "./browse_state.h"
#include "./cover_tile.h"
#include "reader/state_store.h"
#include "reader/system_styling.h"
#include "sys/keymap.h"
#include "sys/screen.h"
#include "util/throttled.h"

#include <algorithm>

namespace
{

constexpr int TILE_COLUMNS = 3;
constexpr int TILE_PADDING = 8;
constexpr float COVER_ASPECT = 1.45f; // height/width, typical book cover

} // namespace

struct GVState
{
    BrowseState browse;
    StateStore &state_store;
    SystemStyling &styling;
    const uint32_t styling_sub_id;

    std::function<void(const std::filesystem::path &)> on_file_selected;
    std::function<void(const std::filesystem::path &)> on_file_focus;
    std::function<void()> on_view_focus;

    uint32_t cursor_pos = 0;
    uint32_t scroll_row = 0;

    bool needs_render = true;
    bool _is_done = false;

    CoverThumbnailLoader cover_loader;

    Throttled move_throttle;

    GVState(std::filesystem::path path, SystemStyling &styling, StateStore &state_store)
        : browse(std::move(path)),
          state_store(state_store),
          styling(styling),
          styling_sub_id(styling.subscribe_to_changes([this](SystemStyling::ChangeId) {
              needs_render = true;
          })),
          move_throttle(250, 100)
    {
    }

    ~GVState()
    {
        styling.unsubscribe_from_changes(styling_sub_id);
    }
};

namespace {

uint32_t find_entry_index(const std::vector<FSEntry> &entries, const std::string &name)
{
    for (uint32_t i = 0; i < entries.size(); ++i)
    {
        if (entries[i].name == name)
        {
            return i;
        }
    }
    return 0;
}

void notify_focus(GVState *s)
{
    const auto &entries = s->browse.get_entries();
    if (!entries.empty() && s->on_file_focus && s->cursor_pos < entries.size())
    {
        s->on_file_focus(s->browse.get_path() / entries[s->cursor_pos].name);
    }
}

} // namespace

GalleryView::GalleryView(std::filesystem::path path, SystemStyling &styling, StateStore &state_store)
    : state(std::make_unique<GVState>(path, styling, state_store))
{
    const auto &entries = state->browse.get_entries();
    if (path.has_filename())
    {
        state->cursor_pos = find_entry_index(entries, path.filename());
    }
    else if (entries.size() > 1)
    {
        state->cursor_pos = 1; // get past ".." entry
    }
}

GalleryView::~GalleryView()
{
}

bool GalleryView::render(SDL_Surface *dest_surface, bool force_render)
{
    if (!state->needs_render && !force_render)
    {
        return false;
    }
    state->needs_render = false;

    const auto &theme = state->styling.get_loaded_color_theme();
    TTF_Font *font = state->styling.get_loaded_font();

    uint32_t bg_color = SDL_MapRGB(dest_surface->format, theme.background.r, theme.background.g, theme.background.b);
    SDL_Rect full_rect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_FillRect(dest_surface, &full_rect, bg_color);

    const auto &entries = state->browse.get_entries();
    if (entries.empty())
    {
        return true;
    }

    int tile_w = SCREEN_WIDTH / TILE_COLUMNS;
    int cover_h = static_cast<int>(tile_w * COVER_ASPECT);
    int label_h = cover_tile_label_height(font);
    int tile_h = cover_h + label_h;
    int rows_visible = std::max(1, static_cast<int>(SCREEN_HEIGHT) / tile_h);

    uint32_t cursor_row = state->cursor_pos / TILE_COLUMNS;
    if (cursor_row < state->scroll_row)
    {
        state->scroll_row = cursor_row;
    }
    else if (cursor_row >= state->scroll_row + static_cast<uint32_t>(rows_visible))
    {
        state->scroll_row = cursor_row - rows_visible + 1;
    }

    uint32_t first_index = state->scroll_row * TILE_COLUMNS;
    uint32_t num_entries = static_cast<uint32_t>(entries.size());

    for (int row = 0; row < rows_visible; ++row)
    {
        for (int col = 0; col < TILE_COLUMNS; ++col)
        {
            uint32_t index = first_index + row * TILE_COLUMNS + col;
            if (index >= num_entries)
            {
                break;
            }

            const auto &entry = entries[index];
            bool is_highlighted = (index == state->cursor_pos);

            SDL_Rect tile_rect = {
                static_cast<Sint16>(col * tile_w),
                static_cast<Sint16>(row * tile_h),
                static_cast<Uint16>(tile_w),
                static_cast<Uint16>(tile_h)
            };

            int cover_max_w = std::max(0, tile_w - TILE_PADDING * 2);
            int cover_max_h = std::max(0, cover_h - TILE_PADDING * 2);
            SDL_Surface *cover = entry.is_dir ?
                nullptr :
                state->cover_loader.get(state->browse.get_path() / entry.name, cover_max_w, cover_max_h);

            uint32_t progress_percent = 0;
            if (!entry.is_dir)
            {
                auto book_id = state->state_store.get_book_id_for_path(state->browse.get_path() / entry.name);
                if (book_id)
                {
                    auto progress = state->state_store.get_book_progress(*book_id);
                    if (progress)
                    {
                        progress_percent = *progress;
                    }
                }
            }

            CoverTileInfo info{
                entry.is_dir ? entry.name + "/" : entry.name,
                entry.is_dir,
                progress_percent
            };

            render_cover_tile(dest_surface, tile_rect, TILE_PADDING, cover_h, cover, info, is_highlighted, theme, font);
        }
    }

    return true;
}

bool GalleryView::is_done()
{
    return state->_is_done;
}

void GalleryView::on_keypress(SDLKey key)
{
    const auto &entries = state->browse.get_entries();
    uint32_t num_entries = static_cast<uint32_t>(entries.size());

    if (num_entries == 0)
    {
        if (key == SW_BTN_B)
        {
            state->_is_done = true;
        }
        return;
    }

    switch (key)
    {
        case SW_BTN_LEFT:
            if (state->cursor_pos > 0)
            {
                state->cursor_pos--;
                state->needs_render = true;
                notify_focus(state.get());
            }
            break;
        case SW_BTN_RIGHT:
            if (state->cursor_pos + 1 < num_entries)
            {
                state->cursor_pos++;
                state->needs_render = true;
                notify_focus(state.get());
            }
            break;
        case SW_BTN_UP:
            if (state->cursor_pos > 0)
            {
                state->cursor_pos = (state->cursor_pos >= TILE_COLUMNS) ? state->cursor_pos - TILE_COLUMNS : 0;
                state->needs_render = true;
                notify_focus(state.get());
            }
            break;
        case SW_BTN_DOWN:
            {
                uint32_t new_pos = std::min(state->cursor_pos + TILE_COLUMNS, num_entries - 1);
                if (new_pos != state->cursor_pos)
                {
                    state->cursor_pos = new_pos;
                    state->needs_render = true;
                    notify_focus(state.get());
                }
            }
            break;
        case SW_BTN_A:
            {
                auto result = state->browse.enter(state->cursor_pos);
                if (result.file_selected)
                {
                    if (state->on_file_selected)
                    {
                        state->on_file_selected(*result.file_selected);
                    }
                }
                else if (result.nav_action == BrowseNavAction::WentUp)
                {
                    state->cursor_pos = find_entry_index(state->browse.get_entries(), result.restore_name);
                    state->scroll_row = 0;
                    state->needs_render = true;
                    notify_focus(state.get());
                }
                else if (result.nav_action == BrowseNavAction::WentDown)
                {
                    const auto &new_entries = state->browse.get_entries();
                    state->cursor_pos = new_entries.size() > 1 ? 1 : 0; // get past ".." entry
                    state->scroll_row = 0;
                    state->needs_render = true;
                    notify_focus(state.get());
                }
            }
            break;
        case SW_BTN_B:
            state->_is_done = true;
            break;
        default:
            break;
    }
}

void GalleryView::on_keyheld(SDLKey key, uint32_t held_time_ms)
{
    switch (key)
    {
        case SW_BTN_UP:
        case SW_BTN_DOWN:
        case SW_BTN_LEFT:
        case SW_BTN_RIGHT:
            if (state->move_throttle(held_time_ms))
            {
                on_keypress(key);
            }
            break;
        default:
            break;
    }
}

void GalleryView::on_focus()
{
    if (state->on_view_focus)
    {
        state->on_view_focus();
    }
}

void GalleryView::set_on_file_selected(std::function<void(const std::filesystem::path &)> callback)
{
    state->on_file_selected = callback;
}

void GalleryView::set_on_file_focus(std::function<void(const std::filesystem::path &)> callback)
{
    state->on_file_focus = callback;
}

void GalleryView::set_on_view_focus(std::function<void()> callback)
{
    state->on_view_focus = callback;
}
