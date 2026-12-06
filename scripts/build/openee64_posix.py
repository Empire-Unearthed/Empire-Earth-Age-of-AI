"""The mod's native module for OpenEE64 on Linux or macOS (scripts/build/openee64.sh, OPENEE64_TARGET): OpenEE64's
own POSIX module step (its tools/xbuild.py posix_module, the one that builds Art of Conquest's module in
`xbuild.py game`) over openee64/, against the game built for that target in <OpenEE64>/build/xbuild/<target>/game
(its exported names and marked functions: build the game there first, `python -I tools/xbuild.py game --game ee
--target ...`).
The module goes to that folder's mods/openee64/, which openee64.sh then names "Age of AI" and lays out.
linux-x86_64 builds on Windows (OpenEE64's sysroot: tools/fetch_posix.py); macOS needs a Mac (the SDK).
usage: python -I -B scripts/build/openee64_posix.py <OpenEE64's tree> <target> [jobs]"""
import pathlib
import sys

O = pathlib.Path(sys.argv[1]).resolve()
TARGET = sys.argv[2]
JOBS = int(sys.argv[3]) if len(sys.argv) > 3 else 8
REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(O / "tools"))
import ee  # noqa: E402  (OpenEE64's)
import native_mod  # noqa: E402
import xbuild  # noqa: E402

ee.set_game("ee")   # the mod is Empire Earth's (Art of Conquest beside it is a mod too)
t = xbuild.Target(TARGET)
if not t.posix:
    sys.exit("openee64_posix.py: %s is not Linux or macOS (Windows: openee64.sh without OPENEE64_TARGET)" % TARGET)
out = t.out / "game"
if not (out / "overridable.json").exists():
    sys.exit("openee64_posix.py: no game built in %s: python -I tools/xbuild.py game --game ee --target %s"
             % (out, TARGET))
# the game's headers as xbuild gives a module (its renderer's and SDL's not: the layer includes none of them)
third = O / "src" / "ThirdParty"
inc = [xbuild.COMPAT, O / "include", third / "dmusic" / "include", third / "lua" / "src", third / "stb",
       *[O / "src" / d for d in ee.EEX_INCLUDE_DIRS]]
module = native_mod.build(xbuild.posix_module(t, out, REPO / "openee64", inc, ["-O1"]), out, REPO / "openee64",
                          None, JOBS, keep=False)
print("openee64_posix: %s" % module)
