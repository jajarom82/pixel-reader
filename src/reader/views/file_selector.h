#ifndef FILE_SELECTOR_H_
#define FILE_SELECTOR_H_

#include <cstdint>
#include "reader/view.h"

#include <SDL/SDL_video.h>

#include <functional>
#include <filesystem>
#include <memory>
#include <string>

struct FSState;
struct StateStore;
struct SystemStyling;

class FileSelector: public View
{
    std::unique_ptr<FSState> state;

public:
    // Expects to receive a path to a file, or directory with trailing separator.
    FileSelector(std::filesystem::path path, SystemStyling &styling, StateStore &state_store);
    virtual ~FileSelector();

    bool render(SDL_Surface *dest_surface, bool force_render) override;
    bool is_done() override;
    void on_keypress(SDLKey key) override;
    void on_keyheld(SDLKey key, uint32_t held_time_ms) override;
    void on_tick(uint32_t elapsed_ms) override;
    bool wants_continuous_render() const override;
    void on_focus() override;

    void set_on_file_selected(std::function<void(const std::filesystem::path &)> on_file_selected);
    void set_on_file_focus(std::function<void(const std::filesystem::path &)> on_file_focus);
    void set_on_view_focus(std::function<void()> on_view_focus);
};

#endif
