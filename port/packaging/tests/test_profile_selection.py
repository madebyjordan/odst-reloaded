"""Test Linux player selection using temporary preferences and synthetic names only."""
import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[3]


def function(text, name):
    match = re.search(r"^static [^\n;]+ " + name + r"\([^;{]*\)\s*\{.*?^\}", text, re.M | re.S)
    if not match:
        raise AssertionError(name)
    return match.group()


class Profiles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        scratch = tempfile.TemporaryDirectory()
        cls.addClassCleanup(scratch.cleanup)
        directory = Path(scratch.name)
        cls.binary = directory / ("selection.exe" if os.name == "nt" else "selection")
        source = (ROOT / "port/packaging/launcher_linux.c").read_text(encoding="utf8")
        live = (ROOT / "port/sdk/online/live.c").read_text(encoding="utf8")
        # Build just the launcher's preference parser and the name comparison.
        # This keeps X11, the renderer, online services and real accounts out of the test.
        code = """
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <ctype.h>
#include <assert.h>
"""
        for key in ("PATH_CAP", "GAMERTAG_MAX", "PROFILE_LIST_MAX"):
            code += re.search(r"^#define " + key + r" .+$", source, re.M).group() + "\n"
        end = source.index("} LauncherConfig;") + len("} LauncherConfig;")
        code += source[source.rindex("typedef struct {", 0, end):end] + "\nstatic LauncherConfig g_cfg;\n"
        for name in ("trim_ws", "join_path", "gamertag_ieq", "gamertag_valid", "add_profile_unique",
                     "user_data_folder", "halo3_profile_choice", "load_launcher_prefs"):
            code += function(source, name) + "\n"
        for name in ("str_len", "str_eq_ci_n", "same_text_ci", "share_selected_player"):
            code += function(live, name) + "\n"
        code += r"""
int main(void) {
    assert(share_selected_player(NULL, NULL, "Pilot", "Pilot"));
    assert(share_selected_player("1", "Pilot", "PILOT", "Pilot"));
    assert(!share_selected_player("1", NULL, "Pilot", "Pilot"));
    assert(!share_selected_player("1", "Player 1", "Player 1", "Player 1"));
    assert(!share_selected_player("1", "Pilot", "Pilot", "Pilot2"));
    assert(!share_selected_player("1", "Pilot", "Other", "Pilot"));
    strcpy(g_cfg.data_dir, "odst");
    strcpy(g_cfg.profiles_dir, "profiles");
    g_cfg.portable_mode = getenv("PORTABLE_TEST") != NULL;
    g_cfg.data_overridden = getenv("CUSTOM_TEST") != NULL;
    load_launcher_prefs();
    puts(g_cfg.profile_name);
    return 0;
}
"""
        src = directory / "selection.c"
        src.write_text(code, encoding="utf8")
        subprocess.run([os.environ.get("CC", "gcc"), "-std=gnu11", str(src), "-o", str(cls.binary)], check=True)

    def test_selection(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for sub in ("halo3", "odst", "profiles"):
                (root / sub).mkdir()

            def choose(**extra):
                env = {k: v for k, v in os.environ.items() if not k.startswith(("ODST_", "RECOMPLAUNCHER"))}
                env.update(XDG_DATA_HOME=str(root), HOME=str(root), **extra)
                return subprocess.check_output([self.binary], cwd=root, env=env, text=True).strip()

            self.assertEqual(choose(), "Player 1")
            pref = root / "halo3/launcher.ini"
            pref.write_bytes(b"profile=TooLongForAPlayerName\r\n")
            self.assertEqual(choose(), "Player 1")
            pref.write_bytes(b"profile=Night Owl\r\n")
            self.assertEqual(choose(), "Night Owl")
            for key in ("PORTABLE_TEST", "CUSTOM_TEST", "ODST_PROFILES", "RECOMPLAUNCHER"):
                self.assertEqual(choose(**{key: "1"}), "Player 1")
            (root / "profiles/catalog.txt").write_bytes(b"H3PROFILES 1\nE000000000000002 Pilot\n")
            self.assertEqual(choose(), "Player 1")
            (root / "odst/launcher.ini").write_bytes(b"profile=Pilot\n")
            self.assertEqual(choose(), "Pilot")
            self.assertEqual(choose(ODST_PROFILE_NAME="Nova"), "Nova")


if __name__ == "__main__":
    unittest.main()
