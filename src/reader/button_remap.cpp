#include "./button_remap.h"

#include "./config.h"
#include "sys/keymap.h"
#include "util/key_value_file.h"
#include "util/str_utils.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>

namespace
{

struct ActionDef
{
    std::string name;
    SDLKey action; // also doubles as this action's default physical key -
                   // SW_BTN_* is literally defined as that default keysym.
};

const std::vector<ActionDef> &action_defs()
{
    static const std::vector<ActionDef> defs = {
        {"UP",     SW_BTN_UP},
        {"DOWN",   SW_BTN_DOWN},
        {"LEFT",   SW_BTN_LEFT},
        {"RIGHT",  SW_BTN_RIGHT},
        {"A",      SW_BTN_A},
        {"B",      SW_BTN_B},
        {"X",      SW_BTN_X},
        {"Y",      SW_BTN_Y},
        {"L1",     SW_BTN_L1},
        {"R1",     SW_BTN_R1},
        {"L2",     SW_BTN_L2},
        {"R2",     SW_BTN_R2},
        {"SELECT", SW_BTN_SELECT},
        {"START",  SW_BTN_START},
        {"MENU",   SW_BTN_MENU},
        {"POWER",  SW_BTN_POWER},
    };
    return defs;
}

// Symbolic names for the physical keysyms this app's defaults use, so the
// config file can be written/read without anyone needing to know raw SDL
// keysym numbers. Not a generic SDL keysym name parser - just this closed,
// known set.
const std::unordered_map<std::string, SDLKey> &physical_key_names()
{
    static const std::unordered_map<std::string, SDLKey> names = {
        {"UP", SDLK_UP},
        {"DOWN", SDLK_DOWN},
        {"LEFT", SDLK_LEFT},
        {"RIGHT", SDLK_RIGHT},
        {"SPACE", SDLK_SPACE},
        {"LCTRL", SDLK_LCTRL},
        {"LSHIFT", SDLK_LSHIFT},
        {"LALT", SDLK_LALT},
        {"RCTRL", SDLK_RCTRL},
        {"RETURN", SDLK_RETURN},
        {"ESCAPE", SDLK_ESCAPE},
        {"TAB", SDLK_TAB},
        {"BACKSPACE", SDLK_BACKSPACE},
        {"e", SDLK_e},
        {"t", SDLK_t},
        {"POWER", SDLK_FIRST},
    };
    return names;
}

std::vector<std::string> split_on_commas(const std::string &value)
{
    std::vector<std::string> parts;
    std::string current;
    for (char c : value)
    {
        if (c == ',')
        {
            parts.push_back(strip_whitespace(current));
            current.clear();
        }
        else
        {
            current += c;
        }
    }
    parts.push_back(strip_whitespace(current));
    return parts;
}

std::unordered_map<SDLKey, SDLKey> g_physical_to_action;

} // namespace

void load_button_remap()
{
    g_physical_to_action.clear();

    auto kv = load_key_value(KEYMAP_CONFIG_PATH); // empty map if the file doesn't exist

    for (const auto &def : action_defs())
    {
        auto it = kv.find(def.name);
        if (it == kv.end())
        {
            g_physical_to_action[def.action] = def.action;
            continue;
        }

        bool any_bound = false;
        for (const auto &token : split_on_commas(it->second))
        {
            auto name_it = physical_key_names().find(token);
            if (name_it == physical_key_names().end())
            {
                std::cerr << KEYMAP_CONFIG_PATH << ": unknown physical key name \""
                    << token << "\" for action " << def.name << ", ignoring" << std::endl;
                continue;
            }
            g_physical_to_action[name_it->second] = def.action;
            any_bound = true;
        }

        if (!any_bound)
        {
            // The line was present but nothing on it parsed - fall back
            // rather than leaving this action completely unreachable.
            g_physical_to_action[def.action] = def.action;
        }
    }
}

SDLKey remap_physical_key(SDLKey raw_key)
{
    auto it = g_physical_to_action.find(raw_key);
    return it != g_physical_to_action.end() ? it->second : raw_key;
}

std::vector<SDLKey> physical_keys_for_actions(const std::vector<SDLKey> &actions)
{
    std::vector<SDLKey> result;
    for (const auto &[physical, action] : g_physical_to_action)
    {
        if (std::find(actions.begin(), actions.end(), action) != actions.end())
        {
            result.push_back(physical);
        }
    }
    return result;
}
