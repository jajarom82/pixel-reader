#include "./button_remap.h"

#include "./config.h"
#include "sys/keymap.h"
#include "util/str_utils.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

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

const ActionDef *find_action_by_name(const std::string &name)
{
    for (const auto &def : action_defs())
    {
        if (def.name == name)
        {
            return &def;
        }
    }
    return nullptr;
}

std::string action_name_of(SDLKey action)
{
    for (const auto &def : action_defs())
    {
        if (def.action == action)
        {
            return def.name;
        }
    }
    return "?";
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

struct Binding
{
    SDLKey action;
    int line_no;
};

std::unordered_map<SDLKey, SDLKey> g_physical_to_action;

} // namespace

void load_button_remap()
{
    // Every action starts on its built-in key, so anything the file doesn't
    // mention keeps working exactly as before.
    g_physical_to_action.clear();
    for (const auto &def : action_defs())
    {
        g_physical_to_action[def.action] = def.action;
    }

    std::ifstream file(KEYMAP_CONFIG_PATH);
    if (!file)
    {
        return;
    }

    // Lines are applied top to bottom, so when a physical key is listed
    // more than once the last line in the file wins. Remember which line
    // claimed each key so a conflict can be reported with both locations.
    std::unordered_map<SDLKey, Binding> claimed_by_file;

    std::string raw_line;
    int line_no = 0;
    while (std::getline(file, raw_line))
    {
        ++line_no;

        std::string line = strip_whitespace(raw_line);
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        auto eq_pos = line.find('=');
        if (eq_pos == std::string::npos)
        {
            std::cerr << KEYMAP_CONFIG_PATH << " line " << line_no
                << ": expected ACTION = KEY, ignoring" << std::endl;
            continue;
        }

        std::string action_name = strip_whitespace(line.substr(0, eq_pos));
        const ActionDef *def = find_action_by_name(action_name);
        if (!def)
        {
            std::cerr << KEYMAP_CONFIG_PATH << " line " << line_no
                << ": unknown action \"" << action_name << "\", ignoring" << std::endl;
            continue;
        }

        for (const auto &token : split_on_commas(line.substr(eq_pos + 1)))
        {
            if (token.empty())
            {
                continue;
            }

            auto key_it = physical_key_names().find(token);
            if (key_it == physical_key_names().end())
            {
                std::cerr << KEYMAP_CONFIG_PATH << " line " << line_no
                    << ": unknown key \"" << token << "\", ignoring" << std::endl;
                continue;
            }
            SDLKey physical = key_it->second;

            auto prev = claimed_by_file.find(physical);
            if (prev != claimed_by_file.end() && prev->second.action != def->action)
            {
                std::cerr << KEYMAP_CONFIG_PATH << " line " << line_no
                    << ": key \"" << token << "\" was bound to " << action_name_of(prev->second.action)
                    << " on line " << prev->second.line_no
                    << ", now bound to " << action_name << std::endl;
            }

            g_physical_to_action[physical] = def->action;
            claimed_by_file[physical] = Binding{def->action, line_no};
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
