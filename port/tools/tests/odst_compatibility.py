"""CPU-only ODST checkpoint and launcher regressions. Run with Python and clang++."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
film = (ROOT / "src/blamlibxbox/saved_film.cpp").read_text(encoding="utf-8")
types = (ROOT / "include/saved_games/saved_film_work_types.h").read_text(encoding="utf-8")
# The production game uses 32-bit long even on 64-bit hosts.
entry = types[types.index("struct s_saved_film_work_entry"):types.index("class c_async_double_buffer")]
alloc = film[film.index("static __forceinline int saved_film_work_entry_find_free"):]
alloc = alloc[:alloc.index("\n}", alloc.index('extern "C" int saved_film_find_evictable_work_entry')) + 2]
source = r"""
#include <stddef.h>
#include <stdio.h>
#include "port/shaders/managed_shader_abi.h"
#define __forceinline inline
#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s failed at %d\n", #test, __LINE__); return false; } } while (0)
""" + entry.replace("long", "int") + r"""
extern "C" int saved_film_find_evictable_work_entry(s_saved_film_work_entry *);
""" + alloc.replace("long", "int") + r"""
// Adapted from Halo 3 Reloaded ca887e6.
static bool check_checkpoints()
{
    s_saved_film_work_entry entries[16] = {};
    for (int i = 0; i < 16; ++i) {
        auto *entry = saved_film_new_work_entry(entries, true);
        CHECK(entry == entries + i && entry->buffer_offset == i * 0x7f0000);
        entry->value = i * 300;
        entry->active = 1;
        entry->flags[2] = 0;
    }
    CHECK(saved_film_new_work_entry(entries, false) == 0);
    CHECK(saved_film_new_work_entry(entries, true) == 0);
    for (int i = 0; i < 16; ++i)
        CHECK(entries[i].active && entries[i].flags[0] && entries[i].value == i * 300);
    entries[3].flags[0] = entries[10].flags[0] = 0;
    CHECK(saved_film_new_work_entry(entries, false) == &entries[3]);
    CHECK(!entries[3].active && entries[3].flags[2] && entries[10].active);
    return true;
}

static bool check_shaders()
{
    constexpr int legacy = XE_ABI_VERSION, bindless = XE_ABI_VERSION_BINDLESS;
    CHECK(odst_shader_request(legacy, legacy, 0, 1) == ODST_REQUEST_ABI6);
    CHECK(odst_shader_request(bindless, bindless, 1, 0) == ODST_REQUEST_ABI5);
    CHECK(!odst_shader_request(legacy, legacy, 1, 1));
    CHECK(!odst_shader_request(legacy, legacy, 0, 0));
    CHECK(!odst_shader_request(0, legacy, 0, 1));
    CHECK(!odst_shader_request(legacy, bindless, 1, 0));
    CHECK(odst_shader_retry(ODST_REQUEST_ABI6, legacy, 0) == bindless);
    CHECK(odst_shader_retry(ODST_REQUEST_ABI5, bindless, 0) == legacy);
    CHECK(!odst_shader_retry(ODST_REQUEST_ABI6, legacy, 1));
    CHECK(!odst_shader_retry(ODST_REQUEST_ABI5, 0, 0));
    CHECK(!odst_shader_retry(1, legacy, 0));
    CHECK(!odst_legacy_layout_fits(1, 128, 128, 128, 8));
    CHECK(odst_legacy_layout_fits(4096, 4096, 128, 128, 8));
    return true;
}

int main() { return check_checkpoints() && check_shaders() ? 0 : 1; }
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "odst_compatibility.exe"
    subprocess.run(["clang++", "-std=c++17", "-I", ROOT, "-x", "c++", "-", "-o", exe],
                   input=source, text=True, check=True)
    subprocess.run([exe], check=True)
