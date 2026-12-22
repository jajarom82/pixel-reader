#ifndef BUTTON_REMAP_H_
#define BUTTON_REMAP_H_

#include <SDL/SDL_keysym.h>

#include <vector>

// Loads KEYMAP_CONFIG_PATH if present, one "ACTION = KEY[,KEY...]" line per
// logical button (see cross-compile/miyoo-mini/keymap.cfg for the shipped
// defaults and valid names). Every action starts on its hardcoded default
// from sys/keymap.h; lines are then applied in file order, so a key listed
// on several lines ends up with the last one. A missing file means all
// defaults. Safe to call more than once - each call fully replaces the
// loaded mapping. Must be called once at startup before any of the
// functions below are used.
void load_button_remap();

// Translates a raw SDL keysym (as reported by SDL_PollEvent) into the
// canonical SW_BTN_* value the rest of the app already switches on. A
// physical key that isn't bound to any action passes through unchanged.
SDLKey remap_physical_key(SDLKey raw_key);

// All physical keys currently bound to any of the given canonical actions -
// used to seed HeldKeyTracker, which polls raw SDL key state directly
// rather than going through events, and so needs physical keys rather than
// canonical ones regardless of how many physical buttons an action has.
std::vector<SDLKey> physical_keys_for_actions(const std::vector<SDLKey> &actions);

#endif
