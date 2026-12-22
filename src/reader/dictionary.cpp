#include "./dictionary.h"

#include <algorithm>
#include <fstream>
#include <system_error>

namespace
{

// Byte offset of the first character of the line containing `pos`.
std::streamoff line_start_at_or_before(std::ifstream &file, std::streamoff pos)
{
    while (pos > 0)
    {
        file.seekg(pos - 1);
        if (file.get() == '\n')
        {
            break;
        }
        --pos;
    }
    return pos;
}

// Reads the line beginning at `start`. Returns false at end of file.
bool read_line_at(std::ifstream &file, std::streamoff start, std::string &line, std::streamoff &next_start)
{
    file.clear();
    file.seekg(start);
    if (!std::getline(file, line))
    {
        return false;
    }
    next_start = start + static_cast<std::streamoff>(line.size()) + 1;
    return true;
}

} // namespace

std::optional<std::string> lookup_dictionary_definition(
    const std::filesystem::path &dictionary_path,
    const std::string &headword
)
{
    std::ifstream file(dictionary_path, std::ios::binary);
    if (!file)
    {
        return std::nullopt;
    }

    file.seekg(0, std::ios::end);
    std::streamoff size = file.tellg();

    // Invariant: `lo` is always the start of a line, and every line starting
    // before `lo` sorts before `headword`. `hi` is never a line start that
    // sorts before `headword`, so the answer lies in [lo, hi].
    std::streamoff lo = 0;
    std::streamoff hi = size;
    std::string line;
    std::streamoff next_start = 0;

    while (lo < hi)
    {
        std::streamoff mid = lo + (hi - lo) / 2;
        std::streamoff start = line_start_at_or_before(file, mid);

        if (!read_line_at(file, start, line, next_start))
        {
            break;
        }

        auto tab = line.find('\t');
        std::string key = line.substr(0, tab);

        if (key < headword)
        {
            lo = next_start;
        }
        else
        {
            hi = start;
        }
    }

    if (lo >= size || !read_line_at(file, lo, line, next_start))
    {
        return std::nullopt;
    }

    auto tab = line.find('\t');
    if (tab == std::string::npos || line.substr(0, tab) != headword)
    {
        return std::nullopt;
    }

    return line.substr(tab + 1);
}

std::vector<std::string> list_installed_dictionaries(const std::filesystem::path &dir)
{
    std::vector<std::string> names;

    std::error_code error;
    for (const auto &entry : std::filesystem::directory_iterator(dir, error))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".dict")
        {
            names.push_back(entry.path().stem().string());
        }
    }

    std::sort(names.begin(), names.end());
    return names;
}
