// Converts a StarDict dictionary (.idx + uncompressed .dict) into the
// "headword<TAB>definition" text format read by src/reader/dictionary.cpp.
//
// Each entry keeps only its first paragraph, with markup removed and the text
// cut to at most max_chars characters, so long encyclopedic entries (citations,
// etymologies) do not inflate the file. Homographs are joined with " | ".
//
//     g++ -std=c++17 -O2 -o stardict_to_dict tools/stardict_to_dict.cpp
//     ./stardict_to_dict XMLittre.idx XMLittre.dict out.dict 600

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace
{

uint32_t read_be32(const unsigned char *p)
{
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

std::string strip_markup(const std::string &text)
{
    std::string out;
    bool in_tag = false;
    for (char c : text)
    {
        if (c == '<')
        {
            in_tag = true;
        }
        else if (c == '>')
        {
            in_tag = false;
        }
        else if (!in_tag)
        {
            out += c;
        }
    }

    // Collapse runs of whitespace (including the newlines of the source) to one space.
    std::string collapsed;
    bool last_space = true;
    for (char c : out)
    {
        if (std::isspace(static_cast<unsigned char>(c)))
        {
            if (!last_space)
            {
                collapsed += ' ';
            }
            last_space = true;
        }
        else
        {
            collapsed += c;
            last_space = false;
        }
    }
    while (!collapsed.empty() && collapsed.back() == ' ')
    {
        collapsed.pop_back();
    }
    return collapsed;
}

// The start of an entry, markup removed, cut at max_chars on a word boundary.
// Cutting at the first paragraph would drop the sense list in entries that
// open with a pronunciation line, so the cut is by length only.
std::string entry_start(const std::string &entry, size_t max_chars)
{
    std::string text = strip_markup(entry);
    if (text.size() <= max_chars)
    {
        return text;
    }

    size_t cut = text.rfind(' ', max_chars);
    if (cut == std::string::npos || cut == 0)
    {
        cut = max_chars;
    }
    // Never end inside a multi-byte UTF-8 character (continuation bytes are 10xxxxxx).
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80)
    {
        --cut;
    }
    return text.substr(0, cut) + " …";
}

// ASCII letters, plus the UTF-8 Latin-1 capitals (U+00C0..U+00DE, except the
// multiplication sign U+00D7), so that "Élève" is stored and found as "élève".
std::string lowercase(std::string s)
{
    for (size_t i = 0; i < s.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80)
        {
            s[i] = static_cast<char>(std::tolower(c));
        }
        else if (c == 0xC3 && i + 1 < s.size())
        {
            unsigned char next = static_cast<unsigned char>(s[i + 1]);
            if (next >= 0x80 && next <= 0x9E && next != 0x97)
            {
                s[i + 1] = static_cast<char>(next + 0x20);
            }
        }
    }
    return s;
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 5)
    {
        std::cerr << "usage: " << argv[0] << " <file.idx> <file.dict> <output> <max_chars>" << std::endl;
        return 1;
    }

    std::ifstream idx_file(argv[1], std::ios::binary);
    std::vector<unsigned char> idx((std::istreambuf_iterator<char>(idx_file)), std::istreambuf_iterator<char>());

    std::ifstream dict_file(argv[2], std::ios::binary);
    std::vector<char> dict((std::istreambuf_iterator<char>(dict_file)), std::istreambuf_iterator<char>());

    size_t max_chars = std::stoul(argv[4]);

    std::map<std::string, std::vector<std::string>> entries;
    size_t pos = 0;
    while (pos < idx.size())
    {
        size_t word_end = pos;
        while (word_end < idx.size() && idx[word_end] != '\0')
        {
            ++word_end;
        }
        if (word_end + 8 >= idx.size())
        {
            break;
        }

        std::string word(idx.begin() + pos, idx.begin() + word_end);
        uint32_t offset = read_be32(&idx[word_end + 1]);
        uint32_t size = read_be32(&idx[word_end + 5]);
        pos = word_end + 9;

        if (offset + size > dict.size())
        {
            continue;
        }

        std::string body(dict.begin() + offset, dict.begin() + offset + size);
        std::string definition = entry_start(body, max_chars);
        if (definition.empty())
        {
            continue;
        }

        std::string key = lowercase(word);
        auto &senses = entries[key];
        if (std::find(senses.begin(), senses.end(), definition) == senses.end())
        {
            senses.push_back(definition);
        }
    }

    std::ofstream out(argv[3], std::ios::binary);
    if (!out)
    {
        std::cerr << "cannot write " << argv[3] << std::endl;
        return 1;
    }

    size_t written = 0;
    for (const auto &[headword, senses] : entries)
    {
        std::string definition;
        for (size_t i = 0; i < senses.size(); ++i)
        {
            if (i > 0)
            {
                definition += " | ";
            }
            definition += senses[i];
        }
        out << headword << '\t' << definition << '\n';
        ++written;
    }

    std::cerr << "wrote " << written << " headwords to " << argv[3] << std::endl;
    return 0;
}
