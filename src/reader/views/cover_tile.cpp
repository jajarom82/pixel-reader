#include <cstdint>
#include "./cover_tile.h"

#include "extern/rotozoom/SDL_rotozoom.h"
#include "filetypes/epub/epub_cover.h"
#include "reader/text_wrap.h"
#include "sys/screen.h"
#include "util/sdl_utils.h"

#include <algorithm>

namespace
{

constexpr int MAX_LABEL_LINES = 3;

// Word-wrap (falling back to a hard character break for a single
// unbreakably-long word) into up to `max_lines` lines that fit `avail_w`,
// reusing the same pixel-width wrapper the reader itself wraps book text
// with (reader/text_wrap.h) instead of just truncating to one line.
std::vector<std::string> wrap_label(TTF_Font *font, const std::string &text, int avail_w, int max_lines)
{
    std::vector<std::string> lines;
    if (avail_w <= 0 || text.empty())
    {
        return lines;
    }

    wrap_lines(
        text.c_str(),
        [&](const char *s, uint32_t len) {
            int w = 0, h = 0;
            char *mut_s = (char *)s;
            char saved = mut_s[len];
            mut_s[len] = 0;
            TTF_SizeUTF8(font, mut_s, &w, &h);
            mut_s[len] = saved;
            return w <= avail_w;
        },
        [&](const char *s, uint32_t len) {
            if (static_cast<int>(lines.size()) < max_lines)
            {
                lines.emplace_back(s, len);
            }
        }
    );

    return lines;
}

} // namespace

SDL_Surface *CoverThumbnailLoader::get(const std::filesystem::path &path, int max_w, int max_h)
{
    std::string key = path.string();

    if (SDL_Surface *cached = cache.get_image(key))
    {
        return cached;
    }

    if (no_cover_paths.count(key) || path.extension() != ".epub")
    {
        return nullptr;
    }

    auto cover = get_epub_cover_image(path);
    if (!cover)
    {
        no_cover_paths.insert(key);
        return nullptr;
    }

    auto surface = load_surface_from_ptr(
        cover->data.data(),
        cover->data.size(),
        cover->extension,
        get_render_surface_format()
    );
    if (!surface || surface->w <= 0 || surface->h <= 0)
    {
        no_cover_paths.insert(key);
        return nullptr;
    }

    float scale = std::min(
        static_cast<float>(max_w) / surface->w,
        static_cast<float>(max_h) / surface->h
    );

    surface_unique_ptr final_surface = (scale > 0.001f && (scale < 0.999f || scale > 1.001f)) ?
        surface_unique_ptr { zoomSurface(surface.get(), scale, scale, 1) } :
        std::move(surface);

    if (!final_surface)
    {
        no_cover_paths.insert(key);
        return nullptr;
    }

    cache.put_image(key, std::move(final_surface));
    return cache.get_image(key);
}

void draw_cover_placeholder(SDL_Surface *dest, const SDL_Rect &rect, const ColorTheme &theme, bool is_directory)
{
    uint32_t accent = SDL_MapRGB(dest->format, theme.secondary_text.r, theme.secondary_text.g, theme.secondary_text.b);

    if (is_directory)
    {
        // Simple folder shape: a tab + a body.
        SDL_Rect tab = { rect.x, rect.y, static_cast<Uint16>(rect.w / 2), static_cast<Uint16>(rect.h / 6) };
        SDL_Rect body = { rect.x, static_cast<Sint16>(rect.y + rect.h / 6), rect.w, static_cast<Uint16>(rect.h - rect.h / 6) };
        SDL_FillRect(dest, &tab, accent);
        SDL_FillRect(dest, &body, accent);
    }
    else
    {
        // Simple document shape: an outlined rect.
        SDL_Rect outer = rect; // SDL_FillRect wants a non-const SDL_Rect*
        SDL_FillRect(dest, &outer, accent);
        SDL_Rect inner = {
            static_cast<Sint16>(rect.x + 3),
            static_cast<Sint16>(rect.y + 3),
            static_cast<Uint16>(std::max(0, rect.w - 6)),
            static_cast<Uint16>(std::max(0, rect.h - 6))
        };
        uint32_t bg_color = SDL_MapRGB(dest->format, theme.background.r, theme.background.g, theme.background.b);
        SDL_FillRect(dest, &inner, bg_color);
    }
}

int cover_tile_label_height(TTF_Font *font)
{
    int label_line_height = detect_line_height(font) + 2;
    return label_line_height * MAX_LABEL_LINES + 4;
}

void render_cover_tile(
    SDL_Surface *dest,
    const SDL_Rect &tile_rect,
    int tile_padding,
    int cover_h,
    SDL_Surface *cover,
    const CoverTileInfo &info,
    bool is_highlighted,
    const ColorTheme &theme,
    TTF_Font *font
)
{
    if (is_highlighted)
    {
        SDL_Rect hl_rect = tile_rect;
        uint32_t hl_bg = SDL_MapRGB(dest->format, theme.highlight_background.r, theme.highlight_background.g, theme.highlight_background.b);
        SDL_FillRect(dest, &hl_rect, hl_bg);
    }

    SDL_Rect cover_rect = {
        static_cast<Sint16>(tile_rect.x + tile_padding),
        static_cast<Sint16>(tile_rect.y + tile_padding),
        static_cast<Uint16>(std::max(0, tile_rect.w - tile_padding * 2)),
        static_cast<Uint16>(std::max(0, cover_h - tile_padding * 2))
    };

    if (cover)
    {
        SDL_Rect dst = {
            static_cast<Sint16>(cover_rect.x + (cover_rect.w - cover->w) / 2),
            static_cast<Sint16>(cover_rect.y + (cover_rect.h - cover->h) / 2),
            0, 0
        };
        SDL_BlitSurface(cover, NULL, dest, &dst);
    }
    else
    {
        draw_cover_placeholder(dest, cover_rect, theme, info.is_directory);
    }

    // Label: wrapped across up to MAX_LABEL_LINES lines using the full tile
    // width instead of truncating to one line.
    {
        int avail_w = tile_rect.w - tile_padding * 2;
        int label_line_height = detect_line_height(font) + 2;

        const SDL_Color &label_color = is_highlighted ? theme.highlight_text : (info.is_directory ? theme.secondary_text : theme.main_text);
        const SDL_Color &label_bg = is_highlighted ? theme.highlight_background : theme.background;

        auto lines = wrap_label(font, info.label, avail_w, MAX_LABEL_LINES);
        int line_y = tile_rect.y + cover_h + 2;
        for (const auto &line_text : lines)
        {
            if (!line_text.empty())
            {
                auto line_surface = surface_unique_ptr { TTF_RenderUTF8_Shaded(font, line_text.c_str(), label_color, label_bg) };
                if (line_surface)
                {
                    SDL_Rect line_rect = {
                        static_cast<Sint16>(tile_rect.x + tile_padding),
                        static_cast<Sint16>(line_y),
                        0, 0
                    };
                    SDL_BlitSurface(line_surface.get(), NULL, dest, &line_rect);
                }
            }
            line_y += label_line_height;
        }
    }

    // Progress badge: overlaid on the cover's corner (as a solid pill, not
    // shaded text) rather than next to the label, since it needs to stay
    // legible over an actual cover image instead of the theme's plain
    // background.
    if (!info.is_directory && info.progress_percent > 0)
    {
        std::string badge_text = std::to_string(info.progress_percent) + "%";
        auto badge_surface = surface_unique_ptr { TTF_RenderUTF8_Shaded(
            font,
            badge_text.c_str(),
            theme.background,
            theme.highlight_background
        ) };
        if (badge_surface)
        {
            SDL_Rect badge_rect = {
                static_cast<Sint16>(cover_rect.x + cover_rect.w - badge_surface->w - 4),
                static_cast<Sint16>(cover_rect.y + cover_rect.h - badge_surface->h - 4),
                0, 0
            };
            SDL_BlitSurface(badge_surface.get(), NULL, dest, &badge_rect);
        }
    }
}
