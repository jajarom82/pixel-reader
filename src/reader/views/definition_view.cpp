#include <cstdint>
#include "./definition_view.h"

#include "reader/config.h"
#include "reader/system_styling.h"
#include "reader/text_wrap.h"
#include "sys/keymap.h"
#include "sys/screen.h"
#include "util/sdl_pointer.h"
#include "util/sdl_utils.h"

#include <algorithm>

namespace
{

constexpr int TITLE_PADDING = 4;

int body_line_height(TTF_Font *font)
{
    return detect_line_height(font) + 4;
}

int body_top(TTF_Font *font)
{
    return body_line_height(font) + TITLE_PADDING * 3;
}

} // namespace

DefinitionView::DefinitionView(const std::string &headword, const std::string &body, SystemStyling &styling)
    : styling(styling),
      headword(headword)
{
    TTF_Font *font = styling.get_loaded_font();
    int avail_w = SCREEN_WIDTH - TEXT_SIDE_MARGIN * 2;

    wrap_lines(
        body.c_str(),
        [font, avail_w](const char *s, uint32_t len) {
            std::string part(s, len);
            int w = 0, h = 0;
            TTF_SizeUTF8(font, part.c_str(), &w, &h);
            return w <= avail_w;
        },
        [this](const char *s, uint32_t len) {
            lines.emplace_back(s, len);
        }
    );
}

uint32_t DefinitionView::visible_line_count() const
{
    int line_h = body_line_height(styling.get_loaded_font());
    int available = SCREEN_HEIGHT - body_top(styling.get_loaded_font());
    return static_cast<uint32_t>(std::max(1, available / line_h));
}

bool DefinitionView::render(SDL_Surface *dest_surface, bool force_render)
{
    if (!needs_render && !force_render)
    {
        return false;
    }
    needs_render = false;

    const auto &theme = styling.get_loaded_color_theme();
    TTF_Font *font = styling.get_loaded_font();
    int line_h = body_line_height(font);

    SDL_Rect full_rect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_FillRect(dest_surface, &full_rect, SDL_MapRGB(dest_surface->format, theme.background.r, theme.background.g, theme.background.b));

    SDL_Rect title_bar = {0, 0, static_cast<Uint16>(SCREEN_WIDTH), static_cast<Uint16>(line_h + TITLE_PADDING * 2)};
    SDL_FillRect(dest_surface, &title_bar, SDL_MapRGB(dest_surface->format, theme.highlight_background.r, theme.highlight_background.g, theme.highlight_background.b));

    auto title = surface_unique_ptr { TTF_RenderUTF8_Shaded(font, headword.c_str(), theme.highlight_text, theme.highlight_background) };
    if (title)
    {
        SDL_Rect dest = { static_cast<Sint16>(TEXT_SIDE_MARGIN), static_cast<Sint16>(TITLE_PADDING), 0, 0 };
        SDL_BlitSurface(title.get(), NULL, dest_surface, &dest);
    }

    int top = body_top(font);
    uint32_t visible = visible_line_count();
    for (uint32_t i = 0; i < visible && scroll_pos + i < lines.size(); ++i)
    {
        const std::string &line = lines[scroll_pos + i];
        if (line.empty())
        {
            continue;
        }
        auto surface = surface_unique_ptr { TTF_RenderUTF8_Shaded(font, line.c_str(), theme.main_text, theme.background) };
        if (surface)
        {
            SDL_Rect dest = { static_cast<Sint16>(TEXT_SIDE_MARGIN), static_cast<Sint16>(top + i * line_h), 0, 0 };
            SDL_BlitSurface(surface.get(), NULL, dest_surface, &dest);
        }
    }

    return true;
}

bool DefinitionView::is_done()
{
    return _is_done;
}

void DefinitionView::on_keypress(SDLKey key)
{
    uint32_t visible = visible_line_count();
    uint32_t max_scroll = lines.size() > visible ? static_cast<uint32_t>(lines.size()) - visible : 0;

    switch (key)
    {
        case SW_BTN_A:
        case SW_BTN_B:
            _is_done = true;
            break;
        case SW_BTN_UP:
            if (scroll_pos > 0)
            {
                --scroll_pos;
                needs_render = true;
            }
            break;
        case SW_BTN_DOWN:
            if (scroll_pos < max_scroll)
            {
                ++scroll_pos;
                needs_render = true;
            }
            break;
        case SW_BTN_LEFT:
            scroll_pos = scroll_pos > visible ? scroll_pos - visible : 0;
            needs_render = true;
            break;
        case SW_BTN_RIGHT:
            scroll_pos = std::min(scroll_pos + visible, max_scroll);
            needs_render = true;
            break;
        default:
            break;
    }
}
