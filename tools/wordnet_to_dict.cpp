// Converts the WordNet 3.1 database files (the "dict" directory of
// wn3.1.dict.tar.gz) into a single sorted text dictionary:
//
//     headword<TAB>definition
//
// one entry per line, sorted by headword, so the device can binary-search
// the file without loading it. Build and run it with:
//
//     g++ -std=c++17 -O2 -o wordnet_to_dict tools/wordnet_to_dict.cpp
//     ./wordnet_to_dict path/to/dict build/dictionaries/en.dict

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace
{

struct Sense
{
    std::string part_of_speech;
    std::string gloss;
};

std::vector<std::string> split_whitespace(const std::string &text)
{
    std::istringstream stream(text);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token)
    {
        tokens.push_back(token);
    }
    return tokens;
}

std::string clean_text(std::string text)
{
    for (char &c : text)
    {
        if (c == '\t' || c == '\n' || c == '\r')
        {
            c = ' ';
        }
    }
    return text;
}

std::string normalize_headword(std::string word)
{
    // "good(a)" -> "good"; "ice_cream" -> "ice cream"
    auto paren = word.find('(');
    if (paren != std::string::npos)
    {
        word = word.substr(0, paren);
    }
    std::replace(word.begin(), word.end(), '_', ' ');
    for (char &c : word)
    {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return word;
}

std::string part_of_speech_label(const std::string &pos_file)
{
    if (pos_file == "noun") return "noun";
    if (pos_file == "verb") return "verb";
    if (pos_file == "adj") return "adjective";
    return "adverb";
}

// data.<pos> lines: offset lex_filenum ss_type w_cnt(hex) word lex_id ... | gloss
// Returns the synset's gloss keyed by its byte offset.
void read_data_file(const std::string &dir, const std::string &pos, std::map<std::string, Sense> &synsets)
{
    std::ifstream file(dir + "/data." + pos);
    std::string line;
    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == ' ')
        {
            continue; // license header
        }

        auto bar = line.find(" | ");
        if (bar == std::string::npos)
        {
            continue;
        }

        auto tokens = split_whitespace(line.substr(0, bar));
        if (tokens.size() < 4)
        {
            continue;
        }

        // A gloss is "definition; "example"; "example"". Keep only the
        // definition: examples are most of the file's size.
        std::string gloss = line.substr(bar + 3);
        auto example = gloss.find("; \"");
        if (example != std::string::npos)
        {
            gloss = gloss.substr(0, example);
        }

        synsets[tokens[0]] = Sense{part_of_speech_label(pos), clean_text(gloss)};
    }
}

// index.<pos> lines: lemma pos synset_cnt p_cnt [ptr...] sense_cnt tagsense_cnt offset...
void read_index_file(
    const std::string &dir,
    const std::string &pos,
    const std::map<std::string, Sense> &synsets,
    std::map<std::string, std::vector<Sense>> &entries
)
{
    std::ifstream file(dir + "/index." + pos);
    std::string line;
    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == ' ')
        {
            continue;
        }

        auto tokens = split_whitespace(line);
        if (tokens.size() < 6)
        {
            continue;
        }

        std::string headword = normalize_headword(tokens[0]);
        size_t synset_cnt = std::stoul(tokens[2]);
        size_t p_cnt = std::stoul(tokens[3]);
        size_t first_offset = 6 + p_cnt;

        for (size_t i = 0; i < synset_cnt && first_offset + i < tokens.size(); ++i)
        {
            auto it = synsets.find(tokens[first_offset + i]);
            if (it != synsets.end())
            {
                entries[headword].push_back(it->second);
            }
        }
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::cerr << "usage: " << argv[0] << " <wordnet dict dir> <output file>" << std::endl;
        return 1;
    }

    std::string dir = argv[1];
    std::string out_path = argv[2];

    std::map<std::string, std::vector<Sense>> entries;
    for (const std::string pos : {"noun", "verb", "adj", "adv"})
    {
        std::map<std::string, Sense> synsets;
        read_data_file(dir, pos, synsets);
        read_index_file(dir, pos, synsets, entries);
    }

    std::ofstream out(out_path, std::ios::binary);
    if (!out)
    {
        std::cerr << "cannot write " << out_path << std::endl;
        return 1;
    }

    size_t written = 0;
    for (const auto &[headword, senses] : entries)
    {
        if (headword.empty())
        {
            continue;
        }

        std::string definition;
        for (size_t i = 0; i < senses.size(); ++i)
        {
            if (i > 0)
            {
                definition += " ";
            }
            definition += std::to_string(i + 1) + ". [" + senses[i].part_of_speech + "] " + senses[i].gloss;
        }

        out << headword << '\t' << definition << '\n';
        ++written;
    }

    std::cerr << "wrote " << written << " headwords to " << out_path << std::endl;
    return 0;
}
