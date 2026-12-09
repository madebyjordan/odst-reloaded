// port/sdk/xam (both hosts): the console's local profiles and the users signed in to them (xam_profile.h).
//
// The four built-ins (none with ODST_NO_PROFILE) are followed by identities from <XUID>/profile.txt. The shared
// profile root also holds catalog.txt for older builds. Sign-in indices stay stable for the life of the process.
#ifdef _WIN32
__declspec(dllimport) char *__cdecl getenv(const char *name);
#else
char *getenv(const char *name);
#endif

#include "xam_profile.h"
#include "../kernel/storage.h"
#include "../kernel/storage_host.h"
#include "../online/live.h"
#include "../runtime/port_config.h"
#include "../runtime/port_runtime.h"

#define PROFILE_ERROR_SUCCESS 0ul
#define PROFILE_ERROR_FILE_NOT_FOUND 2ul
#define PROFILE_ERROR_PATH_NOT_FOUND 3ul
#define PROFILE_ERROR_TOO_MANY_NAMES 68ul
#define PROFILE_ERROR_TOO_MANY_PROFILES 82ul
#define PROFILE_ERROR_INSUFFICIENT_BUFFER 122ul
#define PROFILE_ERROR_INVALID_PARAMETER 87ul
#define PROFILE_ERROR_INVALID_NAME 123ul
#define PROFILE_ERROR_ALREADY_EXISTS 183ul
#define PROFILE_ERROR_ALREADY_ASSIGNED 85ul
#define PROFILE_ERROR_NOT_FOUND 1168ul
#define PROFILE_ERROR_NOT_LOGGED_ON 1245ul
#define PROFILE_ERROR_NO_SUCH_USER 1317ul

#define PROFILE_CATALOG_FILE "catalog.txt"
#define PROFILE_CATALOG_HEADER "H3PROFILES 1\n"
#define PROFILE_IDENTITY_HEADER "H3PROFILE 1\nxuid "
#define PROFILE_IDENTITY_BYTES (sizeof(PROFILE_IDENTITY_HEADER) + 16 + sizeof("\ngamertag ") + PORT_PROFILE_GAMERTAG_MAX)
#define PROFILE_CATALOG_LINE (16 + 1 + PORT_PROFILE_GAMERTAG_MAX + 1)
#define PROFILE_CREATED_MAX (PORT_PROFILE_CATALOG_MAX - PORT_PROFILE_BUILTIN)
#define PROFILE_CATALOG_BYTES (sizeof(PROFILE_CATALOG_HEADER) + PROFILE_CREATED_MAX * PROFILE_CATALOG_LINE)

typedef unsigned long long profile_qword;

typedef struct {
    char gamertag[PORT_PROFILE_GAMERTAG_MAX + 1];
    profile_qword xuid;
} profile_record;

typedef struct {
    profile_record records[PROFILE_CREATED_MAX];
    unsigned long count;
} profile_list;

typedef struct {
    int kind;
    unsigned long profile, sponsor, guest_number, serial;
    char bot_name[PORT_PROFILE_GAMERTAG_MAX + 1]; // a Firefight bot's name (a guest's), "" for a person
} profile_user;

static struct {
    volatile long ready; // 0 not read, 1 being read, 2 ready
    volatile char busy;
    profile_record catalog[PORT_PROFILE_CATALOG_MAX];
    unsigned long count;   // profiles in the catalog
    unsigned long builtin; // of which built in: PORT_PROFILE_BUILTIN, or 0 with ODST_NO_PROFILE
    profile_list created;   // includes identities hidden by a conflicting built-in
    unsigned long file_error; // reading the file failed (not "there is none"): creating would overwrite it
    volatile char creating;   // port_profile_create runs: one at a time
    profile_user users[PORT_PROFILE_USERS];
    unsigned long last_serial;
} g_profiles;

static void profiles_lock(void)
{
    while (__atomic_test_and_set(&g_profiles.busy, __ATOMIC_ACQUIRE))
        __builtin_ia32_pause();
}
static void profiles_unlock(void) { __atomic_clear(&g_profiles.busy, __ATOMIC_RELEASE); }

static unsigned long text_length(const char *text)
{
    unsigned long n = 0;
    while (text[n] != 0)
        n++;
    return n;
}

static char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c; }

static int same_gamertag(const char *a, const char *b)
{
    for (; *a != 0 && lower(*a) == lower(*b); a++, b++)
        ;
    return lower(*a) == lower(*b);
}

static profile_qword fnv1a(profile_qword hash, const char *text)
{
    for (; *text != 0; text++)
        hash = (hash ^ (unsigned char)*text) * 0x100000001b3ull;
    return hash;
}

// The offline XUID derived from a gamertag (the 0xE000... range, bit 1 set so never PORT_PROFILE_OFFLINE_XUID): a
// created profile's, and the built-in Player 1's under ODST_PROFILE_NAME.
static profile_qword gamertag_xuid(const char *gamertag)
{
    return 0xE000000000000000ull | (fnv1a(0xcbf29ce484222325ull, gamertag) & 0x0000ffffffffffffull) | 2;
}

int port_profile_gamertag_valid(const char *gamertag)
{
    if (gamertag == 0 || !((gamertag[0] >= 'a' && gamertag[0] <= 'z') || (gamertag[0] >= 'A' && gamertag[0] <= 'Z')))
        return 0;
    unsigned long n = 0;
    for (; gamertag[n] != 0; n++) {
        const char c = gamertag[n];
        const int letter_or_digit = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        if (n >= PORT_PROFILE_GAMERTAG_MAX || !(letter_or_digit || (c == ' ' && gamertag[n - 1] != ' ')))
            return 0;
    }
    return gamertag[n - 1] != ' ';
}

// ---- reading the state (once) ----

// ODST_PROFILE_NAME: letters, digits and spaces, at most 15; anything else is dropped. Empty: "Player 1".
static void builtin_player_one(char gamertag[PORT_PROFILE_GAMERTAG_MAX + 1], int *named)
{
    const char *name = getenv("ODST_PROFILE_NAME");
    unsigned long n = 0;
    for (; name != 0 && *name != 0 && n < PORT_PROFILE_GAMERTAG_MAX; name++) {
        const char c = *name;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == ' ' && n != 0))
            gamertag[n++] = c;
    }
    while (n != 0 && gamertag[n - 1] == ' ')
        n--;
    gamertag[n] = 0;
    *named = n != 0;
    if (!*named)
        __builtin_memcpy(gamertag, "Player 1", 9);
}

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

static void catalog_warning(const char *what, unsigned long error)
{
    char line[160] = "port: profiles: ";
    unsigned long n = text_length(line);
    for (; *what != 0 && n + 24 < sizeof(line); what++)
        line[n++] = *what;
    if (error != 0) {
        const char *prefix = " (error ";
        for (; *prefix != 0; prefix++)
            line[n++] = *prefix;
        char digits[12];
        unsigned long d = 0;
        do {
            digits[d++] = (char)('0' + error % 10);
            error /= 10;
        } while (error != 0);
        while (d != 0)
            line[n++] = digits[--d];
        line[n++] = ')';
    }
    line[n++] = '\n';
    line[n] = 0;
    port_write_error(line);
}

static int parse_xuid(const char *text, unsigned long size, profile_qword *xuid)
{
    if (size != 16)
        return 0;
    *xuid = 0;
    for (unsigned long i = 0; i < size; i++) {
        const int digit = hex_digit(text[i]);
        if (digit < 0)
            return 0;
        *xuid = *xuid << 4 | (profile_qword)digit;
    }
    return *xuid != 0;
}

static int parse_gamertag(const char *text, unsigned long size, char gamertag[PORT_PROFILE_GAMERTAG_MAX + 1])
{
    if (!size || size > PORT_PROFILE_GAMERTAG_MAX)
        return 0;
    __builtin_memcpy(gamertag, text, size);
    gamertag[size] = 0;
    return text_length(gamertag) == size && port_profile_gamertag_valid(gamertag);
}

static unsigned long take_line(const char **text, unsigned long *size, const char **line)
{
    *line = *text;
    unsigned long length = 0;
    while (length < *size && (*line)[length] != '\n')
        length++;
    const unsigned long consumed = length + (length < *size);
    *text += consumed;
    *size -= consumed;
    return length && (*line)[length - 1] == '\r' ? length - 1 : length;
}

static void put_hex(char *out, profile_qword value)
{
    for (int i = 0; i < 16; i++)
        out[i] = "0123456789ABCDEF"[(value >> (60 - 4 * i)) & 15];
}

static void identity_name(char name[sizeof("0000000000000000/profile.txt")], profile_qword xuid)
{
    put_hex(name, xuid);
    __builtin_memcpy(name + 16, "/profile.txt", sizeof("/profile.txt"));
}

static unsigned long identity_text(char text[PROFILE_IDENTITY_BYTES], const profile_record *record)
{
    unsigned long n = sizeof(PROFILE_IDENTITY_HEADER) - 1;
    __builtin_memcpy(text, PROFILE_IDENTITY_HEADER, n);
    put_hex(text + n, record->xuid);
    n += 16;
    __builtin_memcpy(text + n, "\ngamertag ", sizeof("\ngamertag ") - 1);
    n += sizeof("\ngamertag ") - 1;
    const unsigned long length = text_length(record->gamertag);
    __builtin_memcpy(text + n, record->gamertag, length);
    text[n + length] = '\n';
    return n + length + 1;
}

// Whether a profile in records[0..count) has `gamertag` (letter case ignored) or `xuid`.
static int name_taken(const profile_record *records, unsigned long count, const char *gamertag, profile_qword xuid)
{
    for (unsigned long i = 0; i < count; i++)
        if (same_gamertag(records[i].gamertag, gamertag) || records[i].xuid == xuid)
            return 1;
    return 0;
}

static void scan_identity(const char *folder, void *ctx)
{
    profile_record record;
    if (!parse_xuid(folder, text_length(folder), &record.xuid))
        return;
    char name[sizeof("0000000000000000/profile.txt")];
    __builtin_memcpy(name, folder, 16);
    __builtin_memcpy(name + 16, "/profile.txt", sizeof("/profile.txt"));
    char buffer[PROFILE_IDENTITY_BYTES + 3]; // allow CRLF
    unsigned int bytes;
    if (port_storage_profile_read(name, buffer, sizeof(buffer), &bytes) != PROFILE_ERROR_SUCCESS)
        return;
    const char *text = buffer, *line;
    unsigned long size = bytes;
    if (take_line(&text, &size, &line) != 11 || __builtin_memcmp(line, "H3PROFILE 1", 11) != 0)
        return;
    profile_qword xuid;
    if (take_line(&text, &size, &line) != 21 || __builtin_memcmp(line, "xuid ", 5) != 0 ||
        !parse_xuid(line + 5, 16, &xuid) || xuid != record.xuid)
        return;
    const unsigned long length = take_line(&text, &size, &line);
    if (size || length <= 9 || __builtin_memcmp(line, "gamertag ", 9) != 0 ||
        !parse_gamertag(line + 9, length - 9, record.gamertag))
        return;

    // Keep the lowest XUIDs and let the lowest XUID win a duplicate gamertag, regardless of enumeration order.
    profile_list *list = ctx;
    for (unsigned long i = 0; i < list->count; i++) {
        const profile_record *other = &list->records[i];
        if (other->xuid == record.xuid)
            return;
        if (same_gamertag(other->gamertag, record.gamertag)) {
            if (other->xuid < record.xuid)
                return;
            list->count--;
            __builtin_memmove(&list->records[i], &list->records[i + 1], (list->count - i) * sizeof(record));
            break;
        }
    }
    unsigned long at = list->count;
    while (at && list->records[at - 1].xuid > record.xuid)
        at--;
    if (at == PROFILE_CREATED_MAX)
        return;
    if (list->count < PROFILE_CREATED_MAX)
        list->count++;
    __builtin_memmove(&list->records[at + 1], &list->records[at], (list->count - at - 1) * sizeof(record));
    list->records[at] = record;
}

static int missing_file(unsigned long error)
{
    return error == PROFILE_ERROR_FILE_NOT_FOUND || error == PROFILE_ERROR_PATH_NOT_FOUND;
}

static unsigned long save_catalog(const profile_list *list)
{
    char text[PROFILE_CATALOG_BYTES] = PROFILE_CATALOG_HEADER;
    unsigned long size = sizeof(PROFILE_CATALOG_HEADER) - 1;
    for (unsigned long i = 0; i < list->count; i++) {
        const profile_record *record = &list->records[i];
        if (record->xuid >> 60 != 0xE)
            continue; // Older readers only accept offline XUIDs.
        put_hex(text + size, record->xuid);
        size += 16;
        text[size++] = ' ';
        const unsigned long length = text_length(record->gamertag);
        __builtin_memcpy(text + size, record->gamertag, length);
        size += length;
        text[size++] = '\n';
    }
    char existing[PROFILE_CATALOG_BYTES];
    unsigned int bytes;
    if (port_storage_profile_read(PROFILE_CATALOG_FILE, existing, sizeof(existing), &bytes) == PROFILE_ERROR_SUCCESS &&
        bytes == size && __builtin_memcmp(text, existing, size) == 0)
        return PROFILE_ERROR_SUCCESS;
    return port_storage_profile_write(PROFILE_CATALOG_FILE, text, size);
}

// Called with catalog.lock held. Once profile.txt is published, it is discoverable even if the mirror needs repair.
static unsigned long create_identity(profile_list *list, const profile_record *record)
{
    char name[sizeof("0000000000000000/profile.txt")], text[PROFILE_IDENTITY_BYTES];
    identity_name(name, record->xuid);
    unsigned int size;
    unsigned long result = port_storage_profile_read(name, text, sizeof(text), &size);
    if (!missing_file(result))
        return result == PROFILE_ERROR_SUCCESS || result == PROFILE_ERROR_INSUFFICIENT_BUFFER ?
            PROFILE_ERROR_ALREADY_EXISTS : result;
    size = identity_text(text, record);
    result = port_storage_profile_write(name, text, size);
    if (result != PROFILE_ERROR_SUCCESS) {
        catalog_warning("cannot save profile.txt", result);
        return result;
    }
    list->records[list->count++] = *record;
    result = save_catalog(list);
    if (result != PROFILE_ERROR_SUCCESS)
        catalog_warning("cannot update the catalog.txt compatibility mirror", result);
    return PROFILE_ERROR_SUCCESS;
}

static void upgrade_identity(const profile_record *record)
{
    char name[sizeof("0000000000000000/profile.txt")], path[PORT_STORAGE_PATH], text[PROFILE_IDENTITY_BYTES];
    identity_name(name, record->xuid);
    if (!port_storage_profile_file(name, path)) {
        catalog_warning("cannot prepare profile.txt", PROFILE_ERROR_PATH_NOT_FOUND);
        return;
    }
    const unsigned long size = identity_text(text, record);
    const unsigned long result = port_host_create_file_atomic(path, text, size);
    if (result != PROFILE_ERROR_SUCCESS && result != PROFILE_ERROR_ALREADY_EXISTS)
        catalog_warning("cannot write profile.txt from catalog.txt", result);
}

// Read the old format, retaining valid entries even if an individual line is malformed.
static int merge_catalog(const char *text, unsigned long size, profile_list *list, int *overflow)
{
    const char *line;
    if (take_line(&text, &size, &line) != 12 || __builtin_memcmp(line, "H3PROFILES 1", 12) != 0)
        return 0;
    int valid = 1;
    while (size) {
        const unsigned long length = take_line(&text, &size, &line);
        profile_record record;
        if (length <= 17 || line[16] != ' ' || !parse_xuid(line, 16, &record.xuid) || record.xuid >> 60 != 0xE ||
            !parse_gamertag(line + 17, length - 17, record.gamertag)) {
            valid = 0;
            continue;
        }
        if (!name_taken(list->records, list->count, record.gamertag, record.xuid)) {
            if (list->count < PROFILE_CREATED_MAX)
                list->records[list->count++] = record;
            else
                *overflow = 1;
        }
    }
    return valid;
}

static void import_legacy_catalog(profile_list *list)
{
    char path[PORT_STORAGE_PATH];
    if (!port_host_legacy_halo3_profiles_directory(path, sizeof(path)))
        return;
    const unsigned long length = text_length(path);
    if (length + 1 + sizeof(PROFILE_CATALOG_FILE) > sizeof(path))
        return;
    path[length] = PORT_HOST_SEPARATOR;
    __builtin_memcpy(path + length + 1, PROFILE_CATALOG_FILE, sizeof(PROFILE_CATALOG_FILE));
    char text[PROFILE_CATALOG_BYTES + PROFILE_CREATED_MAX + 1]; // allow CRLF
    unsigned int size;
    const unsigned long result = port_host_read_file(path, text, sizeof(text), &size);
    if (result == PROFILE_ERROR_SUCCESS) {
        int overflow = 0;
        merge_catalog(text, size, list, &overflow);
    } else if (!missing_file(result)) {
        catalog_warning("cannot read the legacy Halo 3 catalog", result);
    }
}

static unsigned long read_created_profiles(const char *root, profile_list *list, int writable)
{
    *list = (profile_list){ 0 };
    port_host_list_subdirectories(root, scan_identity, list);
    const unsigned long discovered = list->count;
    char text[PROFILE_CATALOG_BYTES + PROFILE_CREATED_MAX + 1];
    unsigned int size;
    int overflow = 0;
    unsigned long result = port_storage_profile_read(PROFILE_CATALOG_FILE, text, sizeof(text), &size);
    if (result == PROFILE_ERROR_SUCCESS || result == PROFILE_ERROR_INSUFFICIENT_BUFFER) {
        const int valid = result == PROFILE_ERROR_SUCCESS && merge_catalog(text, size, list, &overflow);
        if (!valid && writable) {
            result = port_storage_profile_set_aside(PROFILE_CATALOG_FILE);
            catalog_warning("catalog.txt has invalid contents", result);
            if (result != PROFILE_ERROR_SUCCESS)
                return result;
            // Save salvageable identities before creating any files so a partial upgrade can be retried.
            result = save_catalog(list);
            if (result != PROFILE_ERROR_SUCCESS)
                return result;
        }
    } else if (!missing_file(result)) {
        catalog_warning("cannot read catalog.txt", result);
        return result;
    }
    if (writable && !list->count && port_storage_profiles_is_shared_default()) {
        import_legacy_catalog(list);
        if (list->count) {
            // Seed the local mirror before importing so retries never depend on a partially imported legacy catalog.
            result = save_catalog(list);
            if (result != PROFILE_ERROR_SUCCESS) {
                catalog_warning("cannot save the imported catalog.txt", result);
                list->count = 0;
                return result;
            }
        }
    }
    for (unsigned long i = discovered; i < list->count; i++) {
        if (writable)
            upgrade_identity(&list->records[i]);
        // Insert each catalog entry into the already sorted prefix.
        const profile_record record = list->records[i];
        unsigned long at = i;
        while (at && list->records[at - 1].xuid > record.xuid) {
            list->records[at] = list->records[at - 1];
            at--;
        }
        list->records[at] = record;
    }
    if (writable && list->count && !overflow) {
        result = save_catalog(list);
        if (result != PROFILE_ERROR_SUCCESS)
            catalog_warning("cannot update the catalog.txt compatibility mirror", result);
    }
    return PROFILE_ERROR_SUCCESS;
}

static unsigned long lock_catalog(const char *root, void **lock)
{
    char path[PORT_STORAGE_PATH];
    const unsigned long length = text_length(root);
    if (length + sizeof("/catalog.lock") > sizeof(path))
        return PROFILE_ERROR_PATH_NOT_FOUND;
    __builtin_memcpy(path, root, length);
    path[length] = PORT_HOST_SEPARATOR;
    __builtin_memcpy(path + length + 1, "catalog.lock", sizeof("catalog.lock"));
    return port_host_acquire_file_lock(path, lock);
}

// The launcher selects a profile by name. Look it up before creating one so copied profiles keep their XUIDs.
static unsigned long startup_profile(int writable)
{
    const char *gamertag = getenv("ODST_STARTUP_PROFILE");
    if (!port_profile_gamertag_valid(gamertag))
        return 0;
    for (unsigned long i = 0; i < g_profiles.count; i++)
        if (same_gamertag(g_profiles.catalog[i].gamertag, gamertag))
            return i;
    if (!writable || g_profiles.file_error || g_profiles.created.count == PROFILE_CREATED_MAX)
        return 0;

    profile_record record;
    __builtin_memcpy(record.gamertag, gamertag, text_length(gamertag) + 1);
    record.xuid = gamertag_xuid(gamertag);
    if (name_taken(g_profiles.catalog, g_profiles.count, gamertag, record.xuid) ||
        name_taken(g_profiles.created.records, g_profiles.created.count, gamertag, record.xuid) ||
        create_identity(&g_profiles.created, &record) != PROFILE_ERROR_SUCCESS)
        return 0;
    const unsigned long index = g_profiles.count++;
    g_profiles.catalog[index] = record;
    return index;
}

unsigned int port_requested_local_players(void)
{
    static int count = -1;
    int requested = __atomic_load_n(&count, __ATOMIC_RELAXED);
    if (requested < 0) {
        const char *players = getenv("ODST_LOCAL_PLAYERS");
        requested = players && players[0] >= '1' && players[0] <= '0' + (char)PORT_PROFILE_USERS && players[1] == '\0'
            ? players[0] - '0' : 0;
        __atomic_store_n(&count, requested, __ATOMIC_RELAXED);
    }
    return (unsigned int)requested;
}

static void profiles_read(void)
{
    const char *no_profile = getenv("ODST_NO_PROFILE");
    const int none = no_profile != 0 && no_profile[0] != '\0' && no_profile[0] != '0';
    unsigned long count = 0;
    if (!none) {
        // the built-in profiles: Player 1 (PORT_PROFILE_OFFLINE_XUID, or its name's XUID under ODST_PROFILE_NAME), then
        // Players 2..4, whose XUIDs derive from Player 1's gamertag and their number (so the second players of two
        // machines with distinct gamertags, System Link, are distinct too)
        int named = 0;
        builtin_player_one(g_profiles.catalog[0].gamertag, &named);
        g_profiles.catalog[0].xuid = named ? gamertag_xuid(g_profiles.catalog[0].gamertag) : PORT_PROFILE_OFFLINE_XUID;
        const profile_qword base = fnv1a(0xcbf29ce484222325ull, g_profiles.catalog[0].gamertag);
        for (unsigned long n = 1; n < PORT_PROFILE_BUILTIN; n++) {
            __builtin_memcpy(g_profiles.catalog[n].gamertag, "Player 2", 9);
            g_profiles.catalog[n].gamertag[7] = (char)('1' + n);
            const char suffix[3] = { '/', (char)('0' + n), 0 };
            g_profiles.catalog[n].xuid =
                0xE000000000000000ull | (fnv1a(base, suffix) & 0x0000ffffffffffffull) | 2;
        }
        count = PORT_PROFILE_BUILTIN;
    }
    g_profiles.builtin = count;

    char root[PORT_STORAGE_PATH];
    void *lock = 0;
    if (port_storage_profiles_root(root)) {
        const int writable = lock_catalog(root, &lock) == PROFILE_ERROR_SUCCESS;
        g_profiles.file_error = read_created_profiles(root, &g_profiles.created, writable);
    }
    for (unsigned long i = 0; i < g_profiles.created.count; i++) {
        const profile_record *line = &g_profiles.created.records[i];
        if (name_taken(g_profiles.catalog, count, line->gamertag, line->xuid))
            catalog_warning("a created profile has the name or XUID of one listed before it; not listed (kept)", 0);
        else
            g_profiles.catalog[count++] = *line;
    }
    g_profiles.count = count;
    const unsigned long first_profile = none ? 0 : startup_profile(lock != 0);
    if (lock)
        port_host_release_file_lock(lock);

    // Fill the requested slots with built-ins, except for the launcher's selected profile on user 0.
    if (!none) {
        const unsigned int requested = port_requested_local_players();
        const unsigned long signed_in = requested ? requested : 1;
        for (unsigned long user = 0; user < signed_in; user++) {
            g_profiles.users[user].kind = PORT_SIGNIN_PROFILE;
            g_profiles.users[user].profile = user == 0 ? first_profile : user == first_profile ? 0 : user;
            g_profiles.users[user].serial = ++g_profiles.last_serial;
        }
        const char *guests = getenv("ODST_LOCAL_GUESTS");
        if (guests != 0 && guests[0] >= '1' && guests[0] <= '3' && guests[1] == '\0') {
            const unsigned long guest_count = (unsigned long)(guests[0] - '0');
            for (unsigned long g = 1; g <= guest_count && g < PORT_PROFILE_USERS; g++) {
                g_profiles.users[g].kind = PORT_SIGNIN_GUEST;
                g_profiles.users[g].sponsor = 0;
                g_profiles.users[g].guest_number = g;
                g_profiles.users[g].serial = ++g_profiles.last_serial;
            }
        }
    }
}

// The state, read on first use; then locked. Every caller of profiles_enter calls profiles_leave.
static void profiles_enter(void)
{
    if (__atomic_load_n(&g_profiles.ready, __ATOMIC_ACQUIRE) != 2) {
        long expected = 0;
        if (__atomic_compare_exchange_n(&g_profiles.ready, &expected, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
            profiles_read();
            __atomic_store_n(&g_profiles.ready, 2, __ATOMIC_RELEASE);
        }
        while (__atomic_load_n(&g_profiles.ready, __ATOMIC_ACQUIRE) != 2)
            __builtin_ia32_pause();
    }
    profiles_lock();
}
static void profiles_leave(void) { profiles_unlock(); }

// ---- users (under the lock) ----

static int user_signed_in(unsigned long user) { return g_profiles.users[user].kind != PORT_SIGNIN_NONE; }

static unsigned long signed_in_mask(void)
{
    unsigned long mask = 0;
    for (unsigned long user = 0; user < PORT_PROFILE_USERS; user++)
        if (user_signed_in(user))
            mask |= 1ul << user;
    return mask;
}

// Signs `user` and the guests it sponsors out; returns their bits.
// Callers invoke port_live_sign_out(user) after dropping profiles_lock so Live/LAN mutexes are never nested inside it.
static unsigned long sign_out_locked(unsigned long user)
{
    unsigned long changed = 0;
    if (g_profiles.users[user].kind == PORT_SIGNIN_PROFILE)
        for (unsigned long guest = 0; guest < PORT_PROFILE_USERS; guest++)
            if (g_profiles.users[guest].kind == PORT_SIGNIN_GUEST && g_profiles.users[guest].sponsor == user) {
                __builtin_memset(&g_profiles.users[guest], 0, sizeof(g_profiles.users[guest]));
                changed |= 1ul << guest;
            }
    if (user_signed_in(user)) {
        __builtin_memset(&g_profiles.users[user], 0, sizeof(g_profiles.users[user]));
        changed |= 1ul << user;
    }
    return changed;
}

static long guest_sponsor_locked(unsigned long user)
{
    for (unsigned long sponsor = 0; sponsor < PORT_PROFILE_USERS; sponsor++)
        if (sponsor != user && g_profiles.users[sponsor].kind == PORT_SIGNIN_PROFILE)
            return (long)sponsor;
    return -1;
}

void port_profile_guest_name(const char *sponsor, unsigned long guest_number, char name[PORT_PROFILE_GAMERTAG_MAX + 1])
{
    const char suffix[5] = { ' ', '(', (char)('0' + guest_number % 10), ')', 0 };
    unsigned long n = text_length(sponsor);
    if (n > PORT_PROFILE_GAMERTAG_MAX - 4)
        n = PORT_PROFILE_GAMERTAG_MAX - 4;
    while (n != 0 && sponsor[n - 1] == ' ')
        n--; // a sponsor's name cut at a space would leave two spaces
    __builtin_memcpy(name, sponsor, n);
    __builtin_memcpy(name + n, suffix, sizeof(suffix));
}

static void user_info_locked(unsigned long user, port_profile_user_info *info)
{
    __builtin_memset(info, 0, sizeof(*info));
    const profile_user *record = &g_profiles.users[user];
    info->kind = record->kind;
    if (record->kind == PORT_SIGNIN_NONE)
        return;
    info->serial = record->serial;
    if (record->kind == PORT_SIGNIN_PROFILE) {
        info->profile = record->profile;
        info->xuid = g_profiles.catalog[record->profile].xuid;
        __builtin_memcpy(info->name, g_profiles.catalog[record->profile].gamertag,
            text_length(g_profiles.catalog[record->profile].gamertag) + 1);
        return;
    }
    const profile_user *sponsor = &g_profiles.users[record->sponsor];
    info->sponsor = record->sponsor;
    info->guest_number = record->guest_number;
    info->profile = sponsor->profile;
    info->xuid = g_profiles.catalog[sponsor->profile].xuid | ((profile_qword)record->guest_number << 54);
    if (record->bot_name[0] != 0)
        __builtin_memcpy(info->name, record->bot_name, sizeof(record->bot_name));
    else
        port_profile_guest_name(g_profiles.catalog[sponsor->profile].gamertag, record->guest_number, info->name);
}

PORT_MS_ABI int port_profile_signed_in(unsigned int user_index)
{
    if (user_index >= PORT_PROFILE_USERS)
        return 0;
    profiles_enter();
    const int signed_in = user_signed_in(user_index);
    profiles_leave();
    return signed_in;
}

unsigned long port_profile_signed_in_mask(void)
{
    profiles_enter();
    const unsigned long mask = signed_in_mask();
    profiles_leave();
    return mask;
}

int port_profile_user(unsigned long user_index, port_profile_user_info *info)
{
    __builtin_memset(info, 0, sizeof(*info));
    if (user_index >= PORT_PROFILE_USERS)
        return 0;
    profiles_enter();
    user_info_locked(user_index, info);
    profiles_leave();
    return info->kind != PORT_SIGNIN_NONE;
}

PORT_MS_ABI int port_profile_user_is_guest(unsigned int user_index)
{
    port_profile_user_info info;
    port_profile_user(user_index, &info);
    return info.kind == PORT_SIGNIN_GUEST;
}

PORT_MS_ABI unsigned long long port_profile_user_xuid(unsigned int user_index)
{
    port_profile_user_info info;
    port_profile_user(user_index, &info);
    return info.xuid;
}

PORT_MS_ABI unsigned int port_profile_user_serial(unsigned int user_index)
{
    port_profile_user_info info;
    port_profile_user(user_index, &info);
    return (unsigned int)info.serial;
}

unsigned long port_profile_sign_in(unsigned long user_index, unsigned long profile, unsigned long *changed)
{
    if (changed != 0)
        *changed = 0;
    if (user_index >= PORT_PROFILE_USERS)
        return PROFILE_ERROR_INVALID_PARAMETER;
    profiles_enter();
    unsigned long result = PROFILE_ERROR_SUCCESS, bits = 0;
    if (g_profiles.count == 0) {
        result = PROFILE_ERROR_NOT_FOUND;
    } else if (profile >= g_profiles.count) {
        result = PROFILE_ERROR_INVALID_PARAMETER;
    } else {
        profile_user *record = &g_profiles.users[user_index];
        if (record->kind == PORT_SIGNIN_PROFILE && record->profile == profile) {
            // already signed in to it: nothing changes
        } else {
            for (unsigned long other = 0; other < PORT_PROFILE_USERS && result == PROFILE_ERROR_SUCCESS; other++)
                if (other != user_index && g_profiles.users[other].kind == PORT_SIGNIN_PROFILE &&
                    g_profiles.users[other].profile == profile)
                    result = PROFILE_ERROR_ALREADY_ASSIGNED;
            if (result == PROFILE_ERROR_SUCCESS) {
                bits = sign_out_locked(user_index) | 1ul << user_index;
                record->kind = PORT_SIGNIN_PROFILE;
                record->profile = profile;
                record->serial = ++g_profiles.last_serial;
            }
        }
    }
    profiles_leave();
    if (bits != 0)
        port_live_sign_out(user_index);
    if (changed != 0)
        *changed = bits;
    return result;
}

static unsigned long sign_in_guest(unsigned long user_index, const char *bot_name, unsigned long *changed);

unsigned long port_profile_sign_in_guest(unsigned long user_index, unsigned long *changed)
{
    return sign_in_guest(user_index, 0, changed);
}

unsigned long port_profile_sign_in_bot(unsigned long user_index, const char *name, unsigned long *changed)
{
    return sign_in_guest(user_index, name != 0 && name[0] != 0 ? name : "Bot", changed);
}

int port_profile_user_is_bot(unsigned long user_index)
{
    if (user_index >= PORT_PROFILE_USERS)
        return 0;
    profiles_enter();
    const int bot = g_profiles.users[user_index].kind == PORT_SIGNIN_GUEST && g_profiles.users[user_index].bot_name[0] != 0;
    profiles_leave();
    return bot;
}

static unsigned long sign_in_guest(unsigned long user_index, const char *bot_name, unsigned long *changed)
{
    if (changed != 0)
        *changed = 0;
    if (user_index >= PORT_PROFILE_USERS)
        return PROFILE_ERROR_INVALID_PARAMETER;
    profiles_enter();
    unsigned long result = PROFILE_ERROR_SUCCESS, bits = 0;
    const long sponsor = guest_sponsor_locked(user_index);
    profile_user *record = &g_profiles.users[user_index];
    if (sponsor < 0) {
        result = PROFILE_ERROR_NO_SUCH_USER;
    } else if (!(record->kind == PORT_SIGNIN_GUEST && record->sponsor == (unsigned long)sponsor)) {
        unsigned long used = 0; // a bit per guest number the sponsor has given out
        for (unsigned long other = 0; other < PORT_PROFILE_USERS; other++)
            if (other != user_index && g_profiles.users[other].kind == PORT_SIGNIN_GUEST &&
                g_profiles.users[other].sponsor == (unsigned long)sponsor)
                used |= 1ul << g_profiles.users[other].guest_number;
        unsigned long number = 1;
        while (number <= PORT_PROFILE_GUESTS && (used & (1ul << number)) != 0)
            number++;
        if (number > PORT_PROFILE_GUESTS) {
            result = PROFILE_ERROR_TOO_MANY_NAMES;
        } else {
            bits = sign_out_locked(user_index) | 1ul << user_index;
            record->kind = PORT_SIGNIN_GUEST;
            record->sponsor = (unsigned long)sponsor;
            record->guest_number = number;
            record->serial = ++g_profiles.last_serial;
            if (bot_name != 0) {
                unsigned long n = text_length(bot_name);
                if (n > PORT_PROFILE_GAMERTAG_MAX)
                    n = PORT_PROFILE_GAMERTAG_MAX;
                __builtin_memcpy(record->bot_name, bot_name, n);
                record->bot_name[n] = 0;
            }
        }
    }
    profiles_leave();
    if (bits != 0)
        port_live_sign_out(user_index);
    if (changed != 0)
        *changed = bits;
    return result;
}

unsigned long port_profile_sign_out(unsigned long user_index, unsigned long *changed)
{
    if (changed != 0)
        *changed = 0;
    if (user_index >= PORT_PROFILE_USERS)
        return PROFILE_ERROR_INVALID_PARAMETER;
    profiles_enter();
    const unsigned long bits = sign_out_locked(user_index);
    profiles_leave();
    if (bits != 0)
        port_live_sign_out(user_index);
    if (changed != 0)
        *changed = bits;
    return bits != 0 ? PROFILE_ERROR_SUCCESS : PROFILE_ERROR_NOT_LOGGED_ON;
}

long port_profile_guest_sponsor(unsigned long user_index)
{
    profiles_enter();
    const long sponsor = guest_sponsor_locked(user_index);
    profiles_leave();
    return sponsor;
}

// ---- the catalog ----

unsigned long port_profile_count(void)
{
    profiles_enter();
    const unsigned long count = g_profiles.count;
    profiles_leave();
    return count;
}

int port_profile_get(unsigned long index, char gamertag[PORT_PROFILE_GAMERTAG_MAX + 1], unsigned long long *xuid)
{
    profiles_enter();
    const int found = index < g_profiles.count;
    if (found) {
        if (gamertag != 0)
            __builtin_memcpy(gamertag, g_profiles.catalog[index].gamertag,
                text_length(g_profiles.catalog[index].gamertag) + 1);
        if (xuid != 0)
            *xuid = g_profiles.catalog[index].xuid;
    }
    profiles_leave();
    if (!found) {
        if (gamertag != 0)
            gamertag[0] = 0;
        if (xuid != 0)
            *xuid = 0;
    }
    return found;
}

long port_profile_signed_in_on(unsigned long index)
{
    profiles_enter();
    long user = -1;
    for (unsigned long n = 0; n < PORT_PROFILE_USERS && user < 0; n++)
        if (g_profiles.users[n].kind == PORT_SIGNIN_PROFILE && g_profiles.users[n].profile == index)
            user = (long)n;
    profiles_leave();
    return user;
}

static unsigned long create_error_locked(const char *gamertag, profile_qword xuid)
{
    if (g_profiles.file_error != PROFILE_ERROR_SUCCESS)
        return g_profiles.file_error;
    if (name_taken(g_profiles.catalog, g_profiles.count, gamertag, xuid) ||
        name_taken(g_profiles.created.records, g_profiles.created.count, gamertag, xuid))
        return PROFILE_ERROR_ALREADY_EXISTS;
    if (g_profiles.created.count == PROFILE_CREATED_MAX || g_profiles.count == PORT_PROFILE_CATALOG_MAX)
        return PROFILE_ERROR_TOO_MANY_PROFILES;
    return PROFILE_ERROR_SUCCESS;
}

unsigned long port_profile_create_error(const char *gamertag)
{
    if (!port_profile_gamertag_valid(gamertag))
        return PROFILE_ERROR_INVALID_NAME;
    profiles_enter();
    const unsigned long result = create_error_locked(gamertag, gamertag_xuid(gamertag));
    profiles_leave();
    return result;
}

unsigned long port_profile_create(const char *gamertag, unsigned long *index)
{
    if (index != 0)
        *index = 0;
    if (!port_profile_gamertag_valid(gamertag))
        return PROFILE_ERROR_INVALID_NAME;
    profile_record record;
    __builtin_memcpy(record.gamertag, gamertag, text_length(gamertag) + 1);
    record.xuid = gamertag_xuid(gamertag);
    // Serialize local creates, keeping disk I/O outside the sign-in state lock.
    while (__atomic_test_and_set(&g_profiles.creating, __ATOMIC_ACQUIRE))
        __builtin_ia32_pause();
    profiles_enter();
    unsigned long result = create_error_locked(gamertag, record.xuid);
    profiles_leave();

    char root[PORT_STORAGE_PATH];
    void *lock = 0;
    profile_list latest;
    if (result == PROFILE_ERROR_SUCCESS)
        result = port_storage_profiles_root(root) ? lock_catalog(root, &lock) : PROFILE_ERROR_PATH_NOT_FOUND;
    if (result == PROFILE_ERROR_SUCCESS)
        result = read_created_profiles(root, &latest, 1);
    if (result == PROFILE_ERROR_SUCCESS) {
        if (name_taken(latest.records, latest.count, gamertag, record.xuid))
            result = PROFILE_ERROR_ALREADY_EXISTS;
        else if (latest.count == PROFILE_CREATED_MAX)
            result = PROFILE_ERROR_TOO_MANY_PROFILES;
    }
    if (result == PROFILE_ERROR_SUCCESS)
        result = create_identity(&latest, &record);
    if (lock)
        port_host_release_file_lock(lock);
    unsigned long created = 0;
    if (result == PROFILE_ERROR_SUCCESS) {
        profiles_enter();
        g_profiles.created = latest;
        created = g_profiles.count++; // room: at most PORT_PROFILE_BUILTIN + PROFILE_CREATED_MAX are listed
        g_profiles.catalog[created] = record;
        profiles_leave();
    }
    __atomic_clear(&g_profiles.creating, __ATOMIC_RELEASE);
    if (result == PROFILE_ERROR_SUCCESS && index != 0)
        *index = created;
    return result;
}

void port_profile_suggest_gamertag(char gamertag[PORT_PROFILE_GAMERTAG_MAX + 1])
{
    profiles_enter();
    for (unsigned long number = 5; number < 100; number++) {
        __builtin_memcpy(gamertag, "Player ", 7);
        unsigned long n = 7;
        if (number >= 10)
            gamertag[n++] = (char)('0' + number / 10);
        gamertag[n++] = (char)('0' + number % 10);
        gamertag[n] = 0;
        int used = 0;
        for (unsigned long i = 0; i < g_profiles.count && !used; i++)
            used = same_gamertag(g_profiles.catalog[i].gamertag, gamertag);
        if (!used)
            break;
    }
    profiles_leave();
}

PORT_MS_ABI int port_coop_4p_enabled(void) { return port_config_coop_4p(); }
