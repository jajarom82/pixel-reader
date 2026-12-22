#ifndef DICTIONARY_H_
#define DICTIONARY_H_

#include <filesystem>
#include <optional>
#include <string>

// Looks up `headword` (already lowercase) in a dictionary file produced by
// tools/wordnet_to_dict.cpp: sorted "headword<TAB>definition" lines. The
// file is binary-searched in place, so it is never loaded into memory.
std::optional<std::string> lookup_dictionary_definition(
    const std::filesystem::path &dictionary_path,
    const std::string &headword
);

#endif
