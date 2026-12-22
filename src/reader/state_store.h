#ifndef STATE_STORE_H_
#define STATE_STORE_H_

#include <cstdint>
#include "doc_api/doc_addr.h"

#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

using string_unordered_map = std::unordered_map<std::string, std::string>;

// A reader-placed marker at a precise position, distinct from the table of
// contents (author-defined chapter structure): label is a short snippet of
// the book's own text at that position, so the bookmark is recognizable in
// a list without needing to jump to it first.
struct Bookmark
{
    DocAddr address;
    std::string label;
};

class StateStore {
    mutable bool activity_dirty = false;
    mutable bool settings_dirty = false;

    // activity
    std::filesystem::path activity_store_path;
    mutable std::unordered_map<std::string, DocAddr> book_addresses; // using string key instead of path due to compile error on gcc 8.3.0
    std::optional<std::filesystem::path> current_browse_path;

    // book addresses
    std::filesystem::path book_data_root_path;

    // reader cache
    mutable std::unordered_map<std::string, string_unordered_map> book_reader_caches;
    mutable std::set<std::string> reader_cache_dirty;

    // settings
    std::filesystem::path settings_store_path;
    string_unordered_map settings;

    // path -> book id, so the book list can show per-book info (e.g. read %)
    // without needing to open/parse each book.
    mutable bool book_ids_dirty = false;
    std::filesystem::path book_ids_store_path;
    string_unordered_map book_ids;

    // book progress (0-100), keyed by book id. Kept separate from
    // book_addresses (whose flush() rewrites every entry it holds) so that
    // just reading a progress value for display doesn't cause it to be
    // rewritten to disk.
    mutable std::unordered_map<std::string, uint32_t> book_progress;
    mutable std::set<std::string> book_progress_dirty;

    // bookmarks, keyed by book id
    mutable std::unordered_map<std::string, std::vector<Bookmark>> book_bookmarks;
    mutable std::set<std::string> bookmarks_dirty;

    // recently opened books, most-recently-opened first, capped at
    // MAX_RECENT_BOOKS. Shared across however many people use the device -
    // there's no concept of separate user accounts, just whoever most
    // recently opened a book moving to the front.
    mutable bool recent_books_dirty = false;
    std::filesystem::path recent_books_store_path;
    std::vector<std::filesystem::path> recent_books;

public:
    StateStore(std::filesystem::path base_dir);
    virtual ~StateStore();

    // activity
    const std::optional<std::filesystem::path> &get_current_browse_path() const;
    void set_current_browse_path(std::filesystem::path path);
    void remove_current_browse_path();

    // book addresses
    std::optional<DocAddr> get_book_address(const std::string &book_id) const;
    void set_book_address(const std::string &book_id, DocAddr address);

    // reader cache
    const string_unordered_map &get_reader_cache(const std::string &book_id) const;
    void set_reader_cache(const std::string &book_id, const string_unordered_map &cache);

    // path -> book id
    std::optional<std::string> get_book_id_for_path(const std::filesystem::path &path) const;
    void set_book_id_for_path(const std::filesystem::path &path, const std::string &book_id);

    // book progress
    std::optional<uint32_t> get_book_progress(const std::string &book_id) const;
    void set_book_progress(const std::string &book_id, uint32_t percent);

    // bookmarks
    const std::vector<Bookmark> &get_bookmarks(const std::string &book_id) const;
    void add_bookmark(const std::string &book_id, DocAddr address, const std::string &label);
    void remove_bookmark(const std::string &book_id, DocAddr address);

    // recently opened books
    const std::vector<std::filesystem::path> &get_recent_books() const;
    void add_recent_book(const std::filesystem::path &path);

    // generic settings
    std::optional<std::string> get_setting(const std::string &name) const;
    void set_setting(const std::string &name, const std::string &value);

    void flush() const;
};

#endif
