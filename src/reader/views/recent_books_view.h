#ifndef RECENT_BOOKS_VIEW_H_
#define RECENT_BOOKS_VIEW_H_

#include <cstdint>
#include "reader/view.h"

#include <SDL/SDL_video.h>

#include <filesystem>
#include <functional>
#include <memory>

struct RBVState;
struct StateStore;
struct SystemStyling;

// Startup "continue reading" screen: a cover grid (sharing cover_tile.h's
// rendering with GalleryView) over the shared device's most recently
// opened books, so whoever picks it up finds their own book in a couple of
// taps instead of renavigating the folder tree. Stays on the view stack as
// a home screen between reading sessions - closing a book returns here, not
// through it. Only an explicit B press on this screen itself drops down
// into the full browser underneath.
class RecentBooksView: public View
{
    std::unique_ptr<RBVState> state;

public:
    RecentBooksView(SystemStyling &styling, StateStore &state_store);
    virtual ~RecentBooksView();

    bool render(SDL_Surface *dest_surface, bool force_render) override;
    bool is_done() override;
    void on_keypress(SDLKey key) override;
    void on_keyheld(SDLKey key, uint32_t held_time_ms) override;
    void on_focus() override;

    void set_on_file_selected(std::function<void(const std::filesystem::path &)> on_file_selected);
};

#endif
