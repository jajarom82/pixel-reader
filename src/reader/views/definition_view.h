#ifndef DEFINITION_VIEW_H_
#define DEFINITION_VIEW_H_

#include "reader/view.h"

#include <SDL/SDL_video.h>

#include <cstdint>
#include <string>
#include <vector>

struct SystemStyling;

// Shows one dictionary entry: the headword, then its definition word-wrapped
// and scrollable. Closed with A or B.
class DefinitionView: public View
{
    SystemStyling &styling;
    std::string headword;
    std::vector<std::string> lines;
    uint32_t scroll_pos = 0;
    bool needs_render = true;
    bool _is_done = false;

    uint32_t visible_line_count() const;

public:
    DefinitionView(const std::string &headword, const std::string &body, SystemStyling &styling);

    bool render(SDL_Surface *dest_surface, bool force_render) override;
    bool is_done() override;
    void on_keypress(SDLKey key) override;
};

#endif
