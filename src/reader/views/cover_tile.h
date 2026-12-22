#ifndef COVER_TILE_H_
#define COVER_TILE_H_

#include <cstdint>
#include "reader/color_theme.h"
#include "util/sdl_image_cache.h"

#include <SDL/SDL_ttf.h>
#include <SDL/SDL_video.h>

#include <filesystem>
#include <set>
#include <string>

// Caches cover thumbnails (and cover-less misses) for a cover-grid view
// (GalleryView, RecentBooksView), so re-rendering (e.g. moving the cursor
// around) doesn't re-open/re-parse the same epub's zip/XML repeatedly.
class CoverThumbnailLoader
{
    SDLImageCache cache;
    std::set<std::string> no_cover_paths;

public:
    // Returns a cached, pre-scaled cover thumbnail for `path`, or nullptr if
    // it has none (not an epub, or an epub with no declared cover).
    SDL_Surface *get(const std::filesystem::path &path, int max_w, int max_h);
};

void draw_cover_placeholder(SDL_Surface *dest, const SDL_Rect &rect, const ColorTheme &theme, bool is_directory);

// Height, in pixels, of a tile's label area (below the cover) for `font` -
// callers need this up front to lay out their grid (rows visible per
// screen, overall tile height).
int cover_tile_label_height(TTF_Font *font);

struct CoverTileInfo
{
    std::string label;
    bool is_directory = false;
    uint32_t progress_percent = 0; // 0 = no badge drawn
};

// Draws one full grid tile: highlight background (if selected), the cover
// (or a placeholder if `cover` is nullptr), a word-wrapped label below it,
// and a progress badge overlaid on the cover's corner when
// info.progress_percent > 0.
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
);

#endif
