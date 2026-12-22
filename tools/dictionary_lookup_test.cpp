// Checks src/reader/dictionary.cpp against a generated dictionary: every
// headword in the file must be found with its own definition, and words that
// are not in the file must not be. Build and run with:
//
//     g++ -std=c++17 -O2 -Isrc -o dict_test tools/dictionary_lookup_test.cpp src/reader/dictionary.cpp
//     ./dict_test build/dictionaries/en.dict

#include "reader/dictionary.h"

#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "usage: " << argv[0] << " <dictionary file>" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);
    std::string line;
    size_t checked = 0, failures = 0;

    while (std::getline(file, line))
    {
        auto tab = line.find('\t');
        std::string headword = line.substr(0, tab);
        std::string definition = line.substr(tab + 1);

        auto found = lookup_dictionary_definition(argv[1], headword);
        ++checked;
        if (!found || *found != definition)
        {
            if (failures < 10)
            {
                std::cerr << "FAIL: " << headword << std::endl;
            }
            ++failures;
        }
    }

    for (const std::string absent : {"", "zzzzqqq", "aaaa", "~", "zzz zzz", "\x01"})
    {
        if (lookup_dictionary_definition(argv[1], absent))
        {
            std::cerr << "FAIL: unexpectedly found \"" << absent << "\"" << std::endl;
            ++failures;
        }
    }

    std::cout << "checked " << checked << " headwords, " << failures << " failures" << std::endl;
    return failures == 0 ? 0 : 1;
}
