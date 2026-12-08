# For Grille, part 2: Age of AI on Linux and macOS (2026-12-07)

Second notes from the OpenEE64 side, after the merge of the port (your f0bf5ed) and your work on top of it. Line
numbers are your main at 5995efe. Nothing here is urgent; it is what stands between the mod and "the same game on
every PC", which is OpenEE64's main rule.

## What changed on OpenEE64 since the first notes

- **The join transfer is fast now.** The first notes said a joining player waits about two minutes for the
  personalities when he has none of the host's files. OpenEE64's develop (2c0c792, pushed) sends them outside the
  game's shared ticks, to the joining player alone, who asks for them in pieces: about a second for 154 KB in tests over
  a simulated network. A player who has the same files is still sent only their list. Nothing in your code changed.
- **A retail crash is gone.** The old transfer's messages went to every player of the game, and by the code a retail
  player's game stops on a message kind it does not know. They are gone; a player's civilization tags go only to a
  host of ours.
- **`Libs.windows`** in module.build is an approved key now, as your module uses it.
- Still not run anywhere: a join between two real PCs.

## The mod off Windows today

Your mod is Windows-only by design (it patches retail Windows EE). The port to OpenEE64 had to give every Windows
call a Linux/macOS branch, and those branches are ours (commit 5ee7d16, "the mod builds for Linux and macOS through a
base/os.h of its own"): where there was no quick equivalent we left the feature out. So these are gaps in our port,
in your files. The AI itself, the personalities, the language and the random maps are one code path on every system.

What a player on Linux or macOS misses:

- **Error boxes.** A missing ageofai.ini or personalities folder, and strict parsing's mistakes, go to stderr, which a
  player who starts the game from the desktop never sees: `dll/eeaimod.c:727`, `dll/voice/persona.c:1959` and `:1977`.
- **Shift and Ctrl in the scenario editor's orders** (queued, attack): always off, `dll/engine/editor_orders.c:200`.
  The editor's undo strokes end on a pause alone (`dll/engine/editor_undo.c:234`), the arrow-key camera hold on the
  key's age alone (`dll/engine/camera.c:167`).
- **The language model over https**: off, `dll/voice/llm.c:2040` (plain http, such as a local server, works).
- **The language of the AI's texts**: `lang_detect` reads Language.dll beside the exe (`dll/voice/persona.c:330`);
  OpenEE64 has no Language.dll on any system, so on OpenEE64 Windows too only `[general] language` decides.
- **Your map-options and terrain-colour dialogs** (Win32): not there.
- **The mod's crash log**: Windows only (`dll/eeaimod.c:1135`).

## Fixed in our fork while setting up the CI build

The first CI runs on Linux and macOS found the module did not build there at all. All fixed on our fork's `openee64`
branch, one commit each, nothing changed on Windows:

- `aee85ef` **gen_openee64.py ran on Windows only** (ours): it decoded names with Windows' dbghelp and read the
  Windows build's list alone. It now uses OpenEE64's own decoder and, on a Linux or macOS machine, that build's list.
- `7772541` **Two Windows calls from your 12-06 commits**: `lstrcmpiA` in settings.c (now `os_strcmpi`, as the rest
  of the file) and the shot command's wait on `g_present_frames` (Windows' renderer only; now under `_WIN32`).
- `8606a12` **`player_stock_at` came back in founding.c and priority.c** (9b07845). OpenEE64 keeps the stock as
  `long`, 8 bytes off Windows, so the pointer is NULL there: `found_own_ok` would have decided differently on Linux
  (a desync) and `prio_refuses` would have crashed. Both read `player_get_stock(pl, r)` now, as the rest of the AI
  has since a75bc6d. The generator's layout check is what stopped it; please keep to get/set for OpenEE64's arrays.
- `340915c` **Nine hand-named symbols with a std type** (ours): macOS's libc++ spells `std::vector` differently from
  Linux's libstdc++. layer.h's `AOI_DECORATED(Microsoft, Linux, macOS)` carries the third name, and the generator
  now checks every hand-written name against each build's list before anything compiles.
- `db26386` **`rd_lean_end`** (071fd1d) is defined in render.c's Windows part only but called by control.c on every
  system: a stub beside render.c's other Linux/macOS stubs. CI now also checks that every name the Linux module
  needs is defined (a Linux link lets a missing one through until the game loads the mod).

## Fixed in our fork after a player's report

- `f8f5888` **No wall preview with wall_build_preview on** (ours, from the port): `wall_line`, `wall_extend`,
  `wall_layout` and `vector_free` had no body on OpenEE64, so hook_wall_ghosts laid the preview over empty vectors and
  the game made no ghosts, in the scenario editor and in a game alike. They call the game's EEGetWallLineXY,
  EEExtendWallLine and EEPickWallPieces now; `wall_preview` (your pipe's `wallghost`) works too, which is how it was
  checked. Nothing changed in your files.

## Two things that could put a mixed Windows/Linux game out of step

These matter more than the gaps above: in a multiplayer game every AI runs on every PC, so a decision that differs by
system ends the game.

1. **`rtti_name` off Windows** (`dll/game/world.c:107`). It turns the Itanium class name into MSVC's form in a fixed
   table of 512. When the table is full it returns the raw name ("10EEUGGather"), so a comparison against
   "EEUGGather@@" fails on Linux and macOS only. A nested class comes out as "Outer::Inner@@" where MSVC writes
   "Inner@Outer@@", and a name is cut at 77 characters. No decision compares a nested name today as far as we found,
   and 512 is probably more classes than reach it, but neither is checked.
2. **`long` is 4 bytes on Windows and 8 on Linux and macOS.** About 170 plain `long`s in ai/, game_script/ and
   script/, mostly squared tile distances and coordinate sums (e.g. ai/armies.c, ai/airstrike.c). At tile scale they
   fit in 32 bits, so the result is the same; not every one is checked. One that can pass 2^31 wraps on Windows only.

## Suggested changes, smallest first

All are in your files, so they are yours to take or change; if you would rather we make them, say so and we will.

1. **Error boxes through the game.** `PlatMessageShow(title, text, flags)` (OpenEE64's `include/platform/PlatMessage.h`,
   C, exported to modules) shows a message box on every system; it can replace both the MessageBoxA and the stderr
   branch under `EE_MOD_NATIVE`.
2. **Keys and mouse buttons through the game.** `PlatKeyIsDown(VK_*)` and `PlatMouseGetState(window, &x, &y)`
   (`include/platform/PlatWindow.h`, C, exported) answer on every system with the same VK codes, so editor_orders.c,
   editor_undo.c and camera.c can drop their `#ifdef _WIN32` under `EE_MOD_NATIVE`.
3. **`rtti_name` the same on every system.** A table that grows (or fails loudly) instead of handing back the raw name,
   and nested names spelt MSVC's way; and the `long`s in what decides either checked or made `int32_t` / `int64_t`.
4. **The game's language.** OpenEE64 knows the language it plays in, but only inside the game for now
   (`EEModGameLanguage`, not part of the module API). We would like to add a call for it to `EEModHost` (a new
   module call: the OpenEE64 owner's yes first) and will tell you; then `lang_detect` can ask the game on every
   system, which also fixes OpenEE64 Windows.
5. **Libraries the OpenEE64 build no longer needs.** Your renderer is off on OpenEE64 (`dll/engine/display.c:1695`),
   so present_d3d's code and `dxguid` could stay out under `EE_MOD_NATIVE`, and `timeBeginPeriod`
   (`display.c:1930`, `:2152`) with `winmm`. Fewer Windows-only pieces, nothing a player would notice.

## On our side

- **HTTPS for modules.** A cross-platform HTTP call in OpenEE64's platform layer (WinHTTP on Windows, a TLS library on
  Linux and macOS) that any mod may use; your llm.c would then make one call on every system. Not started: it is a new
  part of the module API and needs the OpenEE64 owner's yes first.
- **Your two dialogs in the game's own UI.** The larger job (a picture control and a modal form for modules); it starts
  with a conversation about the layout, not code.
- **A CI build on Linux and macOS** (`.github/workflows/openee64.yml` in our fork, beside this file): OpenEE64's develop
  built for the system, then `scripts/build/openee64.sh` with `OPENEE64_TARGET`. It proves the module compiles and links
  there and, on Linux, that every name it needs is defined; it plays no game (no game data in CI). The built mod is the
  run's download. Take it or leave it: your repo had no CI, and it runs on your account's minutes if you merge it (free
  on a public repository). It would have caught every item of the section above the day it was pushed.
- **Testing:** the module has never been loaded in a Linux or macOS game yet. The plan is one game alone on each,
  then a mixed Windows/Linux and Windows/macOS game, after points 1 to 3 above.
