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

// Physical buttons as named in the config file, mapped to the raw key code
// the device sends for them (right-hand side of a line). MENU and POWER are
// deliberately absent: they stay fixed and are never remapped.
const std::unordered_map<std::string, SDLKey> &button_names()
{
    static const std::unordered_map<std::string, SDLKey> names = {
        {"UP", SW_BTN_UP},
        {"DOWN", SW_BTN_DOWN},
        {"LEFT", SW_BTN_LEFT},
        {"RIGHT", SW_BTN_RIGHT},
        {"A", SW_BTN_A},
        {"B", SW_BTN_B},
        {"X", SW_BTN_X},
        {"Y", SW_BTN_Y},
        {"L1", SW_BTN_L1},
        {"R1", SW_BTN_R1},
        {"L2", SW_BTN_L2},
        {"R2", SW_BTN_R2},
        {"START", SW_BTN_START},
        {"SELECT", SW_BTN_SELECT},
    };
    return names;
}

struct ActionDef
{
    std::string name;             // left-hand side of a line
    SDLKey canonical;             // value the views handle for this action
    std::vector<std::string> default_buttons;
};

// Keep in sync with the defaults block in cross-compile/miyoo-mini/keymap.cfg.
const std::vector<ActionDef> &action_defs()
{
    static const std::vector<ActionDef> defs = {
        {"next_page",       SW_BTN_RIGHT,       {"RIGHT", "R1"}},
        {"prev_page",       SW_BTN_LEFT,        {"LEFT", "L1"}},
        {"next_line",       SW_BTN_DOWN,        {"DOWN"}},
        {"prev_line",       SW_BTN_UP,          {"UP"}},
        {"auto-scroll",     SW_BTN_Y,           {"Y"}},
        {"toggle_title",    SW_BTN_A,           {"A"}},
        {"back",            SW_BTN_B,           {"B"}},
        {"settings",        SW_BTN_X,           {"X"}},
        {"toc_bookmarks",   SW_BTN_SELECT,      {"SELECT"}},
        {"add_bookmark",    SW_BTN_START,       {"START"}},
        {"speed_up",        SW_BTN_SPEED_UP,    {"R2"}},
        {"speed_down",      SW_BTN_SPEED_DOWN,  {"L2"}},
        {"lookup",          SW_BTN_LOOKUP,      {}},
    };
    return defs;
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

struct Claim
{
    std::string action;
    int line_no;
};

// raw physical key -> canonical action key
std::unordered_map<SDLKey, SDLKey> g_physical_to_action;

} // namespace

void load_button_remap()
{
    // Each button starts with the action it has by default.
    g_physical_to_action.clear();
    for (const auto &def : action_defs())
    {
        for (const auto &button : def.default_buttons)
        {
            g_physical_to_action[button_names().at(button)] = def.canonical;
        }
    }

    std::ifstream file(KEYMAP_CONFIG_PATH);
    if (!file)
    {
        return;
    }

    // Lines are applied top to bottom: a button listed on several lines ends
    // up with the last one. Remember who claimed each button so a conflict
    // can be reported with both line numbers.
    std::unordered_map<SDLKey, Claim> claimed_by_file;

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
                << ": expected ACTION = BUTTON, ignoring" << std::endl;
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

            auto button_it = button_names().find(token);
            if (button_it == button_names().end())
            {
                std::cerr << KEYMAP_CONFIG_PATH << " line " << line_no
                    << ": unknown button \"" << token << "\", ignoring" << std::endl;
                continue;
            }
            SDLKey physical = button_it->second;

            auto prev = claimed_by_file.find(physical);
            if (prev != claimed_by_file.end() && prev->second.action != action_name)
            {
                std::cerr << KEYMAP_CONFIG_PATH << " line " << line_no
                    << ": button \"" << token << "\" was assigned to " << prev->second.action
                    << " on line " << prev->second.line_no
                    << ", now assigned to " << action_name << std::endl;
            }

            g_physical_to_action[physical] = def->canonical;
            claimed_by_file[physical] = Claim{action_name, line_no};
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
    for (const auto &[physical, canonical] : g_physical_to_action)
    {
        if (std::find(actions.begin(), actions.end(), canonical) != actions.end())
        {
            result.push_back(physical);
        }
    }
    return result;
}
