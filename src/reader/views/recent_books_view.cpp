#include <cstdint>
#include "./recent_books_view.h"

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

struct RBVState
{
    SystemStyling &styling;
    StateStore &state_store;
    const uint32_t styling_sub_id;

    // Recently-opened books, most-recent-first, filtered down to paths that
    // still exist on disk (a book might have been removed from the SD card
    // since it was last opened).
    std::vector<std::filesystem::path> paths;
    uint32_t cursor_pos = 0;
    uint32_t scroll_row = 0;

    bool needs_render = true;
    bool _is_done = false;

    CoverThumbnailLoader cover_loader;
    Throttled move_throttle;

    std::function<void(const std::filesystem::path &)> on_file_selected;

    RBVState(SystemStyling &styling, StateStore &state_store)
        : styling(styling),
          state_store(state_store),
          styling_sub_id(styling.subscribe_to_changes([this](SystemStyling::ChangeId) {
              needs_render = true;
          })),
          move_throttle(250, 100)
    {
    }

    ~RBVState()
    {
        styling.unsubscribe_from_changes(styling_sub_id);
    }
};

namespace
{

std::vector<std::filesystem::path> filtered_existing(const std::vector<std::filesystem::path> &paths)
{
    std::vector<std::filesystem::path> result;
    for (const auto &path : paths)
    {
        if (std::filesystem::exists(path))
        {
            result.push_back(path);
        }
    }
    return result;
}

// Re-pulls the recent-books list from the store (it can have changed -
// reading a book moves it to the front, and a book may have disappeared
// from disk since), preserving which book is highlighted across the
// refresh by path rather than by index.
void refresh_paths(RBVState *s)
{
    std::filesystem::path highlighted = s->cursor_pos < s->paths.size() ? s->paths[s->cursor_pos] : std::filesystem::path();

    s->paths = filtered_existing(s->state_store.get_recent_books());

    auto it = highlighted.empty() ? s->paths.end() : std::find(s->paths.begin(), s->paths.end(), highlighted);
    s->cursor_pos = it != s->paths.end() ? static_cast<uint32_t>(it - s->paths.begin()) : 0;

    s->needs_render = true;
}

} // namespace

RecentBooksView::RecentBooksView(SystemStyling &styling, StateStore &state_store)
    : state(std::make_unique<RBVState>(styling, state_store))
{
    state->paths = filtered_existing(state_store.get_recent_books());
}

RecentBooksView::~RecentBooksView()
{
}

bool RecentBooksView::render(SDL_Surface *dest_surface, bool force_render)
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

    uint32_t num_entries = static_cast<uint32_t>(state->paths.size());
    if (num_entries == 0)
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

    for (int row = 0; row < rows_visible; ++row)
    {
        for (int col = 0; col < TILE_COLUMNS; ++col)
        {
            uint32_t index = first_index + row * TILE_COLUMNS + col;
            if (index >= num_entries)
            {
                break;
            }

            const auto &path = state->paths[index];
            bool is_highlighted = (index == state->cursor_pos);

            SDL_Rect tile_rect = {
                static_cast<Sint16>(col * tile_w),
                static_cast<Sint16>(row * tile_h),
                static_cast<Uint16>(tile_w),
                static_cast<Uint16>(tile_h)
            };

            int cover_max_w = std::max(0, tile_w - TILE_PADDING * 2);
            int cover_max_h = std::max(0, cover_h - TILE_PADDING * 2);
            SDL_Surface *cover = state->cover_loader.get(path, cover_max_w, cover_max_h);

            uint32_t progress_percent = 0;
            auto book_id = state->state_store.get_book_id_for_path(path);
            if (book_id)
            {
                auto progress = state->state_store.get_book_progress(*book_id);
                if (progress)
                {
                    progress_percent = *progress;
                }
            }

            CoverTileInfo info{ path.filename().string(), false, progress_percent };

            render_cover_tile(dest_surface, tile_rect, TILE_PADDING, cover_h, cover, info, is_highlighted, theme, font);
        }
    }

    return true;
}

bool RecentBooksView::is_done()
{
    return state->_is_done;
}

void RecentBooksView::on_keypress(SDLKey key)
{
    uint32_t num_entries = static_cast<uint32_t>(state->paths.size());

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
            }
            break;
        case SW_BTN_RIGHT:
            if (state->cursor_pos + 1 < num_entries)
            {
                state->cursor_pos++;
                state->needs_render = true;
            }
            break;
        case SW_BTN_UP:
            if (state->cursor_pos > 0)
            {
                state->cursor_pos = (state->cursor_pos >= TILE_COLUMNS) ? state->cursor_pos - TILE_COLUMNS : 0;
                state->needs_render = true;
            }
            break;
        case SW_BTN_DOWN:
            {
                uint32_t new_pos = std::min(state->cursor_pos + TILE_COLUMNS, num_entries - 1);
                if (new_pos != state->cursor_pos)
                {
                    state->cursor_pos = new_pos;
                    state->needs_render = true;
                }
            }
            break;
        case SW_BTN_A:
            if (state->on_file_selected)
            {
                state->on_file_selected(state->paths[state->cursor_pos]);
            }
            break;
        case SW_BTN_B:
            state->_is_done = true;
            break;
        default:
            break;
    }
}

void RecentBooksView::on_keyheld(SDLKey key, uint32_t held_time_ms)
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

void RecentBooksView::on_focus()
{
    // Regained focus after closing a book (or after it was first pushed) -
    // refresh order/progress/existence, since reading a book moves it to
    // the front and changes its progress %.
    refresh_paths(state.get());
}

void RecentBooksView::set_on_file_selected(std::function<void(const std::filesystem::path &)> callback)
{
    state->on_file_selected = callback;
}
