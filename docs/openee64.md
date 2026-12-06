# The mod on OpenEE64

OpenEE64 is Empire Earth rebuilt from source as a 64-bit program, with mods as folders that a player switches on and
off. On it the mod is such a folder, `Age of AI`. Its native module, `ageofai.dll`, is the mod's C code as the retail
DLL has it. Under it lies a layer that gives his game API the same names over OpenEE64's classes, where retail has
addresses. Switched off, the folder changes nothing: OpenEE64 loads no module of a mod that is off.

This is a first test build. What works and what does not is found by playing it (below, "Without a body").

## Layout

- `openee64/`: the mod folder's source. OpenEE64's native module step builds every .c/.cpp below it into one module,
  and copies the other files into the built mod.
  - `mod.ini`: the mod's name and kind, and `Native = ageofai`.
  - `module.build`: how the module is built. It has these keys:
    - `Access = all`: the layer reaches the classes' private members.
    - `Include = ../dll`: his headers and sources.
    - `CFlags`: his compiler's leniencies, for the C unit only.
    - `Libs.windows`: the Windows libraries his build links besides the game's.
  - `ageofai.c`: the one C translation unit, as `dll/eeaimod.c` is retail's (it includes that file whole). Before it come
    the x64 names of the registers and window slots his diagnostics use. After it comes `api/gen/missing.h`.
  - `api/main.cpp`: the module's entry, `EEModMain`, which hands the mod's folder to `ageofai_start` (eeaimod.c).
  - `api/layer.h`: the layer's helpers (an object's class, a value's type), and his C types for the C++ side.
  - `api/<file>.cpp`: the layer's names that are written by hand, grouped by his API file (`unit.cpp` for
    `dll/game/api/unit.c` ...). Each is one of these:
    - an adapter: a function of his API, as OpenEE64's code does it;
    - an override: one of OpenEE64's functions that are open for override, which calls his hook where retail
      patched the call;
    - `hooks_render.cpp`: FillUnit's override, in a unit of its own for the renderer's headers.
  - `api/gen/`: what `scripts/build/gen_openee64.py` makes, never edited by hand (git-ignored, as `dll/game/api/gen/` is
    not: it depends on OpenEE64's tree).
- `scripts/build/gen_openee64.py`: the generator. Its tables are in `scripts/build/openee64/`:
  - `names.tsv`: his class.member against OpenEE64's member or function.
  - `fields.tsv`: more fields, by path.
  - `marks.tsv`: OpenEE64's overridable functions, and the installer each one serves.
  - `dropped.tsv`: names not made, with the reason.
  - `keep.txt`: his API's plain C, which keeps its bodies.
  - `apart.tsv`: headers that cannot share a unit.
- `scripts/build/openee64.sh`: the build. See the next section.

## Building

```
sh scripts/build/openee64.sh
```

The script finds OpenEE64's tree from env `OPENEE64`, else from the line in `local/openee64_dir.txt`. Its build folder
is env `OPENEE64_BUILD`, default `build/clang-ee`, and needs an exe built in it first: the module links against the
exe's exports. The script:

1. runs the generators (the layer's names, the Mods page's settings);
2. runs OpenEE64's `tools/build.py --native-mod openee64`;
3. moves the built folder to `mods\Age of AI`, then lays out `ageofai\` there as a release does: ageofai.ini without
   the page's keys (below, "Settings"), the .eeai files and the personalities.

For Linux, `OPENEE64_TARGET=linux-x86_64 sh scripts/build/openee64.sh` builds `ageofai.so` against OpenEE64's
cross-built game (`build/xbuild/linux-x86_64/game`, from `tools/xbuild.py game --game ee --target linux-x86_64`):
`scripts/build/openee64_posix.py` calls OpenEE64's xbuild for the module. macOS goes the same way on a Mac
(`macos-arm64`), not tried yet.

The mod finds its `ageofai\` in its own folder, as the retail DLL finds `<game>\ageofai\` (eeaimod.c install). The
settings, the log and the dumps are there too.

The retail build (`sh build.sh`) knows none of this. On retail `EE_MOD_NATIVE` is not defined, and every change below
is the retail code as before.

## Settings

OpenEE64 shows a mod's settings on its Mods page from a `config.ini` beside `mod.ini`, keeps the player's values in
`Mods\Age of AI.ini`, and sends the host's to the players of a multiplayer game. `scripts/build/gen_openee64_settings.py`
splits ageofai.ini's keys between that page and the ini:

- On the page (`openee64/config.ini`, git-ignored): the keys of [ai_base], [random_map] and [patches] that a toggle, a
  slider or a choice can show, each section and group under a heading, the advanced keys after the others. Shares and
  factors are sliders in percent. A number without a range gets bounds made from its default (the generator's
  docstring).
- Every one is `Startup = 1`: the module reads its settings once, as it starts, so a change takes effect at the
  game's next start. A startup setting counts in the mods' checksum, so a player whose values differ from the host's
  cannot join: the players of a game play the same AI and fixes.
- In the mod's `ageofai\ageofai.ini`: everything else. That is [ai_base]'s word lists (FLAGS), Art of Conquest's keys,
  this PC's sections (display, camera, sound, general, editor, llm), and [ai_easy] / [ai_hard]. A key there for one
  difficulty still wins over the page's value.

`dll/settings/settings.c` asks the page first, through `g_set_mod` (set by eeaimod.c ageofai_start, answered by
`api/main.cpp` from the host's `mGetSetting`), and the log names "the Mods page" as the value's source.

## His code on OpenEE64

The changes to `dll/` are kept to the places where retail and OpenEE64 must differ, each under
`#ifdef EE_MOD_NATIVE`.

- `dll/game/api/api.c` includes `api/gen/game_api.h` in place of its files. That header is the same files in the same
  order, with every function's body taken away, so the declarations stay and the layer defines the functions. The
  functions of `keep.txt` keep their bodies, as plain definitions: one copy in the C unit, which the C++ side may call
  too (C99's `inline` alone gives none to call where it is not inlined). A variable that the C++ side defines becomes
  `extern`.
- `dll/eeaimod.c` starts through `ageofai_start(mod folder)` (from `EEModMain`), in place of DllMain's start (early_start,
  mod_start, game_build). It sets `g_exe_build = 0` (the 2017 update's names) and calls `install`, which takes the mod's
  folder where retail takes the exe's.
- `X86_THUNK(...)` (`dll/base/lang.h`): his 15 asm thunks (a hook with no C type) are the asm on retail and a trap
  (`ud2`, ARM's `brk`) on OpenEE64. Their installers are left out (below), so none is reached.
- The game's containers and strings, where his code reads them itself, are the native exe's on OpenEE64
  (`EE_MOD_NATIVE`). Retail's code stays as it was (`scripts/build/code_same.py`).
  - `game/world.c`:
    - the deque helpers read the Microsoft STL's layout on Windows; on Linux and macOS (libstdc++ and libc++ differ)
      the layer counts and indexes the deque in C++ (`deque_count`, `deque_slot`: `api/world.cpp`);
    - `deque_slot` gives an element of any size;
    - `VECTOR_FIRST` and `VECTOR_LAST` are a vector's fields;
    - `string_text` gives a UString's or UWideString's characters, which follow the virtual table's pointer;
    - `um_request` reads a unit manager request (four longs: 16 bytes on Windows, 32 on Linux and macOS);
    - `STAT_POINT_BYTES`: a statistics series record, two longs.
  - The places that walked a deque's blocks themselves take `deque_slot`: army.c's request lists, attack.c's route and
    build queue.
  - `struct ustring` and `struct wstring` are 32 bytes on Windows, 40 on Linux and macOS (`long` is 8 bytes there);
    `GAME_STRING_ROOM` is the room for one (`game/api/types.h`).
  - `rtti_name` reads the 64-bit locator (offsets from the image's start) on Windows, the Itanium type_info's name
    on Linux and macOS, both given as retail's `Name@@`.
  - `OBJ_DELETE(p)` (`base/os.h`): an object's deleting destructor, slot 0 with a flag on Microsoft's ABI, slot 1 on
    Itanium's.
- On OpenEE64 only (`EE_MOD_NATIVE`):
  - the display's windowing is off (the game owns its window);
  - build.c and econ.c call the type's slot 29 by its name, `unit_type_goal_assigned`;
  - `wstring_format` is a function the layer defines.

## Left out

An installer that neither the generator nor a hand file serves installs nothing and returns 0
(`api/gen/left_out.cpp`). His code already handles a failed patch: on retail an installer returns 0 when the code
differs from what it expects. Most of these are hooks that OpenEE64 has not opened for override yet: a function it would
have to split first. The user's decision (2026-12-05) was to list them and see what breaks in the first test.

Adapters left out by hand, which get a body from missing.h:

- `energy_wall_*` (5): Art of Conquest's energy walls. Its classes are the AoC mod's, not the exe's.
- `map_types_add`: needs `EERandomMap::sRandomMapGenerators`, which the exe does not export.
- `unit_reload_wait`, `unit_attack_anim` (dropped.tsv): call `EEComplexUnit::Fn1FEA22` and `EEGetAttackFrameSet`,
  which the exe does not export.

## Without a body

Every function of his API that no unit defines gets a body from `api/gen/missing.h`. That body writes one line to his
log the first time it is called, then returns zeros:

```
# openee64: <name> has no body on OpenEE64 (zeros returned)
```

The first test's log lists which of these are reached. Those are the next to write, in `api/<file>.cpp` or as a name
for the generator.

## Not yet

- `ag_launch` (ai/attack.c: a group of the game's own, army.c's sortie of outdated units) builds the game's task,
  strategy and id list in C in the 32-bit layout. On OpenEE64 it launches no group and says so once in the log.
- defence.c's `rb_find` walks a std::map in the 32-bit layout. Its hook (damage points) is not installed here.
- The test pipe's commands (`dll/test/`, the control pipe off by default) still read some containers in the 32-bit
  layout (scen.c, trace.c).
- econ.c's census of who asks for a building (`g_on_build_ask`, test games only) is not told of the build manager's
  asks: the variable is internal to the C unit, and the layer's `build_mgr_request_one` / `build_mgr_queue_add` cannot
  reach it.
- Reached in a skirmish and still without a body: the attack subgroups' queue pop (`game_asg_queue_pop`), the
  move-goal and epoch-end statistics hooks, the game's operator delete, the attack alert, and the camera, display
  and selection-UI hooks (their installers report FAILED in the log). None crashed a test game.
- The pipe's `plan` (econ.c cmd_plan) walks the whole plan in type order; retail's walk followed the tree's left links
  and left it after the first entry.

- Linux and macOS (below, "Linux and macOS"): built for Linux, not yet run; not built for macOS.
- The engine's events (game started, loaded, saving, the tick's end), the safe-point tick, the saved state, the game's
  seed for his random numbers, the speed cap, and Art of Conquest running beside it (`g_exe_build = 1`) are not wired
  yet.

## Linux and macOS

His code reaches the operating system through `dll/base/os.h`. On Windows every `os_` name is a macro for the Win32
call it replaced, so retail's machine code is the same (`code_same.py`). On Linux and macOS each is a function over
POSIX: locks, atomics, time, threads, events, text, files, folder listings (sorted as NTFS lists them, so the load order
and the persona hash match Windows), ini files, the environment.

What is Windows only, with a stand-in on Linux and macOS:

- the own renderer (Direct3D 11), its water, the display diagnostics, the D3D probe, the music guard;
- the crash box, the watchpoints, the hold profile, the code patchers (OpenEE64 hooks through its overrides instead);
- his dialogs (game settings, terrain, the map generator, the colour picker): the map generator's opens as "go on";
- the control pipe: the chat console is the only way in;
- the LLM's WinHTTP transport (a socket one instead).

What plays differently there:

- the research manager's pools and the epoch's list (`research_mgr_get_pool_*`, `_epoch_*` in `api/ai_managers.cpp`)
  are empty: their std::list layout is Microsoft's;
- an accessor to a number where his type and the exe's differ in size (`long`, 8 bytes) that his code does not use is
  NULL; one it uses reads the low half (`layer::fits`), and the build stops where that cannot be right;
- `mps_dll_hash`, the module's hash in the multiplayer check, hashes the platform's file: a Windows and a Linux player
  of the same version do not match.
