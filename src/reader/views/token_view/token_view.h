#ifndef TOKEN_VIEW_H_
#define TOKEN_VIEW_H_

#include <cstdint>
#include "reader/view.h"
#include "doc_api/doc_addr.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct DocReader;
struct SystemStyling;
struct TokenViewState;
struct TokenViewStyling;

class TokenView: public View
{
    std::unique_ptr<TokenViewState> state;

    void scroll(int num_lines);

    void start_auto_scroll();
    void stop_auto_scroll();
    void adjust_auto_scroll_speed(int dir);

public:
    TokenView(
        std::shared_ptr<DocReader> reader,
        DocAddr address,
        SystemStyling &sys_styling,
        TokenViewStyling &token_view_styling
    );
    virtual ~TokenView();

    bool render(SDL_Surface *dest_surface, bool force_render) override;
    bool is_done() override;
    void on_keypress(SDLKey key) override;
    void on_keyheld(SDLKey key, uint32_t held_time_ms) override;
    void on_tick(uint32_t elapsed_ms) override;
    bool wants_continuous_render() const override;

    DocAddr get_address() const;
    DocAddr get_last_visible_address() const;
    void seek_to_address(DocAddr address);

    void set_title(const std::string &title);
    void set_title_progress(int percent);

    void set_on_scroll(std::function<void(DocAddr)> callback);

    // Word cursor, used to pick a word for dictionary lookup. Moves over the
    // words of the visible text lines with the directional buttons.
    void enter_word_mode();
    void exit_word_mode();
    bool in_word_mode() const;
    std::optional<std::string> selected_word() const;
};

#endif
