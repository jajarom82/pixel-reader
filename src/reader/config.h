#ifndef CONFIG_H_
#define CONFIG_H_

#define TARGET_FPS 20

// How long the main loop may block waiting for input when there's nothing
// held/animating, instead of polling at TARGET_FPS. Bounds CPU/battery use
// while idle without meaningfully affecting perceived input latency.
#define IDLE_POLL_TIMEOUT_MS 500

#define IDLE_SAVE_TIME_SEC 60

// How often to re-check the battery percentage. Coarse on purpose - it
// barely changes minute to minute, and re-reading it is one more thing
// woken up on each check.
#define BATTERY_POLL_INTERVAL_SEC 30

#define FONT_DIR            "resources/fonts"
#define DEFAULT_FONT_NAME   "resources/fonts/DejaVuSans.ttf"
#define SYSTEM_FONT         "resources/fonts/DejaVuSansMono.ttf"

#define MIN_FONT_SIZE      18
#define MAX_FONT_SIZE      40
#define DEFAULT_FONT_SIZE  26
#define FONT_SIZE_STEP     2

// Reserved blank space on the left/right edges of the reading area, kept
// separate from the vertical line padding below - readers who find text
// running flush to the screen edge uncomfortable need this every time,
// so it is a fixed reserve rather than another settings row.
#define TEXT_SIDE_MARGIN 2

#define DIALOG_PADDING       25
#define DIALOG_BORDER_WIDTH  3

#define DEFAULT_COLOR_THEME "night_contrast"

// Optional downloadable dictionary packs, used by word lookup. Shipped
// separately from the app: copy <name>.dict into DICTIONARY_DIR. The
// dictionary is chosen in the Settings menu (default: en).
#define DICTIONARY_DIR "dictionaries"
#define DEFAULT_DICTIONARY "en"

#define CONFIG_FILE_PATH "reader.cfg"
#define FALLBACK_STORE_PATH ".pixel_reader_store"

// Optional, hand-edited button remap file - see
// cross-compile/miyoo-mini/keymap.cfg for the shipped default and format.
// Missing entirely, or missing individual lines, falls back to the
// hardcoded defaults in sys/keymap.h.
#define KEYMAP_CONFIG_PATH "keymap.cfg"

#if PLATFORM_MIYOO_MINI
    #define DEFAULT_BROWSE_PATH "/mnt/SDCARD/Media/Books/"
    #define EXTRA_FONTS_LIST    {"/customer/app/wqy-microhei.ttc"}
#else
    #define DEFAULT_BROWSE_PATH std::filesystem::current_path() / ""
    #define EXTRA_FONTS_LIST    {}
#endif

#define DEFAULT_SHOW_PROGRESS true
#define DEFAULT_ROTATION "0"
#define DEFAULT_BROWSE_VIEW_MODE "list"

// How many recently-opened books the startup "continue reading" screen
// keeps track of. Several people sharing one device each want their own
// book within easy reach, but this is a quick-jump list, not history - kept
// small so it stays a handful of taps' worth, not a scrollable archive.
#define MAX_RECENT_BOOKS 12

#define DEFAULT_PROGRESS_REPORTING ProgressReporting::GLOBAL_PERCENT

#define MIN_AUTO_SCROLL_SPEED     1
#define MAX_AUTO_SCROLL_SPEED     10
#define DEFAULT_AUTO_SCROLL_SPEED 5
// Pixels/sec of smooth scroll per speed level, e.g. level 5 = 75px/sec.
// A starting guess - easy to retune here once tried on real hardware.
#define AUTO_SCROLL_PIXELS_PER_SEC_PER_LEVEL 15.0f

#endif
