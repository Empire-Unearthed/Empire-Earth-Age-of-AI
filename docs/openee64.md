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
  - `main.lua`: what retail's C puts right in Art of Conquest's data, written into the game's tables as they load
    (below, "Art of Conquest"), and the mod's answers to the engine's events that every PC must give alike; it runs
    `interface.lua` (this PC's unit bar, camera and logs) and `editor.lua` (the scenario editor's tools) with
    `ee.include` (below, "The Lua side").
  - `Data/Random Map Scripts/Age of AI.rmv`: the mod's map type in the game's list (below, "The map type").
  - `Strings/<language>.txt`: the mod's texts in the game's eight languages, from his words in `config/language.eeai`
    (the map type's name in 0409 only, as the game's own map types).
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

**Which OpenEE64.** Its `develop` from 2c0c792 (2026-12-06) on: the first public one with what the module needs - the
84 functions opened for override and their `$next` slots, synced files (`ee/EEModSync.h`), C units and
`module.build`'s `Access`, `Include`, `CFlags` and `Libs.windows`. The game's `LobbyCheckStart` is declared in its own
unit only, so `api/layer.h` declares it. LLVM (clang-cl, lld-link) is named by env `EE_LLVM`; on the player's PC the
OpenEE64 tree is `local/openee64`, a worktree of their OpenEE64 repository, and LLVM is in `local/tools/llvm-msvc`.

To play it: OpenEE64's `tools/make_play_dir.py OUT --exe "build/clang-ee/exe/Empire Earth.exe"` (the game data
converted from the installs; docs/PLAY_FROM_SOURCE.md there), the built `mods\Age of AI` copied into `OUT\Mods`, and
the mod turned on in the Mods page.

The mod finds its `ageofai\` in its own folder, as the retail DLL finds `<game>\ageofai\` (eeaimod.c install). The
settings, the log and the dumps are there too.

The retail build (`sh build.sh`) knows none of this. On retail `EE_MOD_NATIVE` is not defined, and every change below
is the retail code as before.

## Settings

OpenEE64 shows a mod's settings on its Mods page from a `config.ini` beside `mod.ini`, keeps the player's values in
`Mods\Age of AI.ini`, and sends the host's to the players of a multiplayer game. `scripts/build/gen_openee64_settings.py`
splits ageofai.ini's keys between that page and the ini:

- On the page (`openee64/config.ini`, git-ignored): every key a game must share - of [general], [display], [editor],
  [ai_base], [ai_easy], [ai_hard], [random_map] and [patches] - that a toggle, a slider or a choice can show, in ageofai_config.exe's tree: each section a heading, each group a heading inside it
  with its own title, a place's advanced keys under an "Advanced" heading one deeper (a place whose keys are all
  advanced: none, its own heading says enough). The page folds a heading open and shut (config.ini's `Level` and
  `Open`), and every one starts shut, as the tool's tree does. A key after a group's end
  comes before the groups (a heading holds the rows up to the next of its depth). Shares and factors are sliders in
  percent. A number without a range gets bounds made from its default (the generator's
  docstring). A [master] key (improved_unit_movement) is a choice of its words, over its keys on the page.
- A difficulty's own value is a key of its own, named after its section (`ai_easy_pop_follow_human`): the page knows a
  key by its name alone. It shows as its [ai_base] key does, under the difficulty's heading.
- Five keys are this PC's on retail and shared here. [general] enabled and vanilla_compatible let a retail PC play
  beside players without the mod; here every PC of a game runs the module and plays what they say. The skirmish's day
  and night ([display] skirmish_day_night, skirmish_start_hour) set EEPhysics' clock of the day, which every PC runs.
  [general] goal_markers answers `command_marker`, whose markers are effects every PC makes.
- The [local] keys the mod's Lua reads are on the page as `Cosmetic = 1` (the generator's `COSMETIC_HERE`):
  selection_cards_by_kind, queue_numbers, editor_unit_search, camera_focus_stays, camera_epic_angle, camera_fov,
  camera_view_distance, fog_start, frame_watch and sound_log. `ee.setting` reads only the page's startup keys; a
  cosmetic key stays each player's own in a game with others and counts in no checksum.
- A key's help on the page is its lines in `dll_cs/settings/`, but where OpenEE64 does its work otherwise (the
  generator's `HELP_HERE`: population_limit_max, frame_watch, sound_log, fog_start, terrain_palette): there it says
  what the key does here, not retail's log file, profile, renderer or dialogs.
- [editor] terrain_palette is shared on retail too: it decides the cliff pass of the mod's maps (`mapgen.c`), which
  every PC makes itself.
- Every one is `Startup = 1`: the module reads its settings once, as it starts, so a change takes effect at the
  game's next start. A startup setting counts in the mods' checksum, so a player whose values differ from the host's
  cannot join: the players of a game play the same AI and fixes.
- In the mod's `ageofai\ageofai.ini`: everything else. That is the word lists (FLAGS) and texts, a key whose code is
  off here (aoc_data_order: the game searches the AoC mod's data first itself), and this PC's own keys ([local]: the
  picture, the camera, the sound, the selection's and the cards' looks, the intro, the editor's tools, the language,
  the paths, the LLM) but the cosmetic ones above. Most of those are his hooks of the game's drawing, camera and
  interface, left out on OpenEE64 (below).

`dll/settings/settings.c` asks the page first (a difficulty's key, then the key), through `g_set_mod` (set by eeaimod.c
ageofai_start, answered by `api/main.cpp` from the host's `mGetSetting`), and the log names "the Mods page" as the
value's source. The file comes after the page: a key the page has is never this PC's own, so an [ai_easy] / [ai_hard]
line of the file counts only for a key the page lacks (a word list). A difficulty's own value of a key on the page is
the page's difficulty key, those [ai_easy] and [ai_hard] declare.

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
  (`EE_MOD_NATIVE`), read one way on Windows, Linux and macOS alike: the layer indexes them in C++, so the Microsoft
  STL, libstdc++ and libc++ give the same entries.
  - `game/world.c`:
    - `deque_count_sized` and `deque_slot` count and index a deque in C++ (`api/world.cpp`); `deque_count` is a deque
      of pointers;
    - the deques of records are read by entry, copied into ints: `build_queue_entry` (type, x, y), `um_request`
      (class, count, town, continent), `route_point` (x, y) - on retail the same functions read the 32-bit layout;
    - `VECTOR_FIRST` and `VECTOR_LAST` are a vector's fields;
    - `string_text` gives a UString's or UWideString's characters, which follow the virtual table's pointer;
    - `STAT_POINT_BYTES`: a statistics series record, two longs.
  - The research manager's pools and the epochs' lists by index (`research_mgr_pool_count` / `_at` / `_remove`,
    `research_mgr_epoch_count` / `_id`), a material's levels of detail by index (`material_lod_first` / `_count`), on
    both builds.
  - OpenEE64's `long` arrays (a player's stock, the resource manager's targets and demand, the civilization manager's
    timers) through their get and set by index, on both builds: a `long` is 8 bytes on Linux and macOS, so a pointer to
    them as ints would read the wrong numbers. The generator stops the build where his code uses an `_at` pointer
    whose numbers are not his type's.
  - `struct ustring` and `struct wstring` are 32 bytes on Windows, 40 on Linux and macOS (`long` is 8 bytes there);
    `GAME_STRING_ROOM` is the room for one (`game/api/types.h`).
  - `rtti_name` reads the 64-bit locator (offsets from the image's start) on Windows, the Itanium type_info's name
    on Linux and macOS, both given as retail's `Name@@`.
  - `OBJ_DELETE(p)` (`base/os.h`): an object's deleting destructor, slot 0 with a flag on Microsoft's ABI, slot 1 on
    Itanium's.
- On OpenEE64 only (`EE_MOD_NATIVE`):
  - the display's windowing is off (the game owns its window);
  - the data order (`data_order_install`) is off: Art of Conquest is a mod there, whose data the game searches first
    itself;
  - the build menu's and the type data's fixes (`build_menu_step`, `type_fixes_step`) are off: `main.lua` does them as
    the tables load;
  - build.c and econ.c call the type's slot 29 by its name, `unit_type_goal_assigned`;
  - `wstring_format` is a function the layer defines;
  - `reload.c`: `reload = aoc` in Empire Earth's game draws AoC's wait in a hook of `unit.reload_wait` and hands it on
    to the function underneath (below, "Overrides of the game's functions"); `ee` under Art of Conquest is the game's
    own;
  - `editor_undo.c`: one handler of the editor's actions in place of the 15 action patches (below, "The scenario
    editor's undo").

## Left out

An installer that neither the generator nor a hand file serves installs nothing and returns 0
(`api/gen/left_out.cpp`). His code already handles a failed patch: on retail an installer returns 0 when the code
differs from what it expects. Most of these are hooks that OpenEE64 has not opened for override yet: a function it would
have to split first. The user's decision (2026-12-05) was to list them and see what breaks in the first test.

Adapters left out by hand, which get a body from missing.h:

- `energy_wall_*` (the energy field's points, links and gate ends): Art of Conquest's energy field (EEE3DEnergyWall)
  is a class of the AoC mod's module, not the exe's, and `patch_energy_wall_link` has no body: the fields end beside
  the posts. The space walls' missing fields are still given (`energy_walls_step`, `api/tech.cpp`).
- `unit_board` (dropped.tsv) and his `unit_take_in` / `unit_take_in_aoc` under it: nothing takes a unit aboard for
  his code yet, so Landfall's and Planetfall's citizens do not start aboard their transport (`mapgen.c`).
- `map_types_add`: needs `EERandomMap::sRandomMapGenerators`, which the exe does not export.
- `unit_attack_anim` (dropped.tsv): calls `EEGetAttackFrameSet`, which the exe does not export.

## Art of Conquest

`build_is("aoc")` (`api/exe.cpp`) is true while the Art of Conquest mod (`unearthed.aoc`) runs, wherever it stands in
the load order: AoC's own texts of the game's functions (YawMode, EECPResourceManager ...) come through that mod's
module's overrides, and the running mods are fixed before any module starts, so the answer is asked once.
`g_exe_build` stays 0: the 2017 update's names are the layer's, whichever mod runs.

What his C puts right in the game's data (type_fixes.c, build_menu.c, pop_limit.c) is `main.lua` here, each under
the same condition as his C. They change the data's tables, one for every player and game. The two for Art of
Conquest need AoC to load before this mod (`ee.mods.active`), or its data sets them over again; with AoC after it,
`build_is("aoc")` is true but they are not made:

- the Robotic Farm (`unit "b  Robotic Farm"`) loses the flag that spares it the slope rule;
- the Space Dock, the Space Turret and the Orbital Space Station move two rows up, the Meteor Storm one, each only
  from the data's own slot (another slot is another mod's choice and is logged).

In both games the world table's row 26 (the setup's most population) is raised to the page's `population_limit_max`
when the data's is lower, and the setup's list steps as pl_next does (`unit_limit_step`: 50 below 200, 100 below 1500,
then 500, the most last when it falls between two steps). The lobby's list takes the same steps, which retail left at
the game's 50s.

`skirmish_civ_powers = 0`: `can_buy_civ_attribute` refuses AoC's "Special Powers" category in a random map
(`ee.game.kind`), so no player of a skirmish has a power; scenarios and campaigns keep theirs. The event gives the
upgrade's category, not its level, and AoC's module adds that category after its data file's. The game numbers only
the table's rows with an index (`mIndex` above 0: the shipped file's 27 rows are 25 categories, AoC's data adds two),
so its number is the count of those, taken at the handler's first call when every mod's rows are in; it needs AoC to
load before this mod, as the data fixes do. His installer (`civ_powers.c`)
gets 0 and logs FAILED: the apply half's override in `api/hooks.cpp` is gone, so only the purchase is refused.

## The Lua side

Each of these is his C's work done through an event or a declaration of the engine, its key read with `ee.setting`.
`main.lua` has what every PC must answer alike (the page's shared keys and the game alone); `interface.lua` and
`editor.lua` have what is this PC's (cosmetic keys, but the editor's brush limits: `terrain_palette` is a shared key,
which retail shares too).

- `main.lua`:
  - population steps (`unit_limit_step`) and civilization powers (`can_buy_civ_attribute`): above, "Art of Conquest";
  - goal markers (`command_marker`, goal_markers): every unit of a group order shows its goal's circle. The unload
    order keeps the engine's cap of 10 markers, which retail lifted;
  - map sizes (`ee.map_size`, map_sizes): Enormous, Colossal and Titanic, 300, 400 and 500 tiles a side, in every
    list of sizes. His script scaling stays native (`EERandomMap::Generate`).
- `interface.lua`:
  - cards by kind (`selection_card`, selection_cards_by_kind): a card per unit class. The count has the game's font and
    place, not his shadowed one;
  - queue numbers (`production_number`, queue_numbers): a 0 on the button of the unit being made when none is queued;
  - the follow (`camera_follow_ends`, camera_focus_stays) and the epic view's angle (`camera_pitch`,
    camera_epic_angle: the game's curve on 0.95 of the zoom);
  - the camera's shape (`ee.camera_shape`: camera_fov, camera_view_distance x 0.99, fog_start), each 0 the game's.
    fog_start shapes the game's own fog here; retail's worked only with his renderer;
  - the frame log (`frame_shown`, frame_watch) and the sound log (`ee.sound.statistics`, sound_log): a line in
    `Mods\mods.log` every minute of frames, and each stall of 2 s or more. The script sees no game clock, so paused
    and menu time count too. Not ported: the frame log's GDI and USER counts and its profile, and sound_log's `all`
    (no event for each play; it logs as `drops`).
- `editor.lua`:
  - the unit search (editor_unit_search): a box over the unit list, every word typed in the shown or the internal name,
    case and Latin-1 accents folded; the list is filled again as the text changes (`editor_units_update`,
    `editor_unit_listed`);
  - the sanity check (`editor_can_place`): a box "Place anywhere", shown while placing. An editor check box starts
    unticked, so it says the other way round from retail's "Sanity check", which started ticked;
  - the right drag's formations (`editor_right_drag`, `ee.ui.editor_place`): a list of Rotate and the eight
    formations, laid out as groupmove.c's rows and rings. A unit's rank comes from its type's attack and range alone
    (retail also put citizens and priests at the back, siege behind the ranged, tanks, mechs and military heroes in
    front). A spot off the map fails that move's placing whole, where retail kept only that unit where it stood, and the
    ground under a spot is not checked. A list with nothing chosen is Rotate (retail's started on the short line);
  - the brush limits (`editor_paint_tile`, with terrain_palette): least and most height and slope in the editor's height
    steps (0.204 tiles) and the cliffs' choice. The engine asks per tile (its middle's height, its corners' slope), retail
    per grid point; steep is the slope alone. "Water at" is the terrain colours' work, not ported;
  - the arrow keys scroll the editor's camera (`ee.ui.editor_key`).

## The diplomacy screen

His screen (`dll/screens/diplomacy.c`, `[general] diplomacy_screen`, off by default as his key is) is a form made in
code on the UI's thread, which OpenEE64 has no way to make (`dropped.tsv`: `eeuiemg_display_diplomacy_execute`,
`dialog_back_init`, `ui_dialog_init`). Here it is `diplomacy.lua` on `ee.ui`, with his layout, columns, colours, items,
chat, card, offer and texts; the key is on the Mods page as Cosmetic, read as the game starts.

- The form: a copy of the game's diplomacy screen at his place (0.1 .. 0.9 of the width, 0.08 .. 0.92 of the height),
  its backdrop the game's at his 0.72. Its buttons are copies of the game's OK button, the edit boxes of the
  civilization builder's name field, the title the game's diplomacy title. What his screen placed anew as it changed
  (the players' rows, the header, the timeline, the card, the offer's lines, the column frames, the legend, the scroll
  bars with the game's arrows and ball) is drawn by art controls; a frame's field and border use the mod's
  `Data\Textures\ds_white.png`. His one grid (`ds_columns`): a head 112 high across the columns (the title; the name,
  its line, its opinion of you and why, how it sees you and why), the three frames from one top to one bottom, two rows
  of a button's height under them (the legend two by two; Propose, What would it take?, Clear over the line to write
  and Send; Close). His timeline holds the card and your offer as its last rows and scrolls by pixels: here the whole
  timeline is the art of one control the size of its frame's inside, which cuts what it draws at its edges, and the
  offer's who, resource, on whom, percent and x, and the card's Accept, Reject and Counter, are framed areas drawn in it
  in their colours (a control's text colour can't change at runtime, nor can it move with a scroll). A tribute's amount
  is an edit box: one for each line that shows at the timeline's end, where it is unless you scrolled back (the
  answer's row is always kept under them, so their places are fixed); scrolled back, the amount is drawn as text. The
  players' column scrolls by pixels the same way. His design is 768 high; the items always fit their column there, so
  that column has no scroll bar. Propose is three buttons, white, red and orange, the right one shown with its text by
  what the offer is (Propose, Give, Declare war / Sure?, Threaten, Leave alliance).
- The Diplomacy button: with the key on, `diplomacy.lua` takes the top bar button's event row out
  (`control_event "SRM Main Game Diplomacy"`) and opens its form from the button's click. Escape and Close shut it. It
  does not pause the game, as his did not.
- What it shows comes from `openee64/diplomacy_glue.h`, compiled with his C (`ageofai.c` includes it after
  `eeaimod.c`): at each frame shown (`frame_shown`, the graphics thread, paused or not) it posts texts to the Lua
  screen (`EEModHost::mPostText`, `ee.ui.on_text`), made from what his screen read: the state twice a second and at once
  when a proposal or an answer changed (the players, their colours, relations and opinions, the header's line, your
  relations, a proposal to you with its items, a threat of yours refused with its time left, and for each player what
  an item alone cannot be by you or by it and why - a tribute, peace, an alliance, its vassalage, a share of each
  percent, war on and an alliance left with each player: the answers to his screen's `treaty_check` of an item or a
  line, from which the Lua screen ports his `ds_pal_why`, `ds_third_next`, `ds_share_next`, `ds_res_next`, the who
  switch and `treaty_kind`), the talk with
  each player line by line, and the answers to your proposals and asks. Names and his words are the game's code page;
  `api/main.cpp` turns the texts into UTF-8 for the script. None of this reaches the simulation.
- What goes into the game: Propose (a gift, a declaration, a threat as well), What would it take?, Accept and Reject
  send the command `ds_treaty` (`ee.ui.send`) with the treaty's items in two texts of up to 20 (a text is 255 bytes at
  most), each 9 hex digits: kind, by, res and third one digit each, the amount five. Every PC runs it in a tick for the
  sending player and writes the treaty into that player's mailbox (saved player properties the module declares in
  `EEModMain`: four slots, each op, to, n and his `TREATY_ITEMS`, 40, items of two properties). The
  module's `tick_end` handler hands each waiting treaty to his `treaty_msg_seen`, as his own message (`MOD_MSG_TREATY`)
  did, with the sender's message slot so his check that a PC speaks for its own player passes. With
  `vanilla_compatible` the mailbox is emptied and nothing is carried out; the screen says "Could not be sent". A chat
  line goes out as the game's own (`ee.ui.chat`) to the selected player alone; his talk log sees it through
  `EEMInGameChat` as before.
- His screen of 7e6164b is all here: one Tribute item (who gives it switched in its line, its resource stepped to one
  that giver doesn't give yet), War as one item ([who] War on [whom], each stepped), Leave alliance the same, an
  income share ([who] Income share [percent]), a gift or a declaration carried out when it arrives, a declaration armed
  by the first click and sent by a second within 4 s, a threat refused leaving its war alone in the offer and the time
  left in the answer's line, an AI's standing demand of vassalage as a card, the players, resources and items in his
  colours, every button in the body's font.
- Peace and leaving an alliance are his neutral stance, whose hooks are stubs here (`g_nt_ok` stays 0): their items
  are grey with the reason `ds_tr_r_no_neutral` and never sent. An AI's standing peace offer, or a proposal holding
  peace or an alliance left by you (an AI's ultimatum), still shows on the card as his does, but Accept only says that
  reason (Reject and Counter work; Counter leaves those items out), and an offer holding them is not proposed. The
  module's `tick_end` drops such a proposal, ask or acceptance (`dg_needs_neutral`; an acceptance's leaving of the
  other side by a threat is not carried out, so it passes), on every PC alike: his `relation_set` would drop the
  stance and carry out the rest of the treaty. The AIs' own leaving (`leave_due` after an ultimatum refused) does the
  same nothing here, alike on every PC: that needs the neutral stance, not the screen.
- The Alliance item showed nothing until 0.5.0: an art layer with an empty text (the answer's line, empty once an item
  went in) is an error to `ee.ui.art`, so the conversation stopped drawing at the first item added, and every refresh
  after it failed the same way. A text layer is now made only for a text.
- Not like his yet: the fonts are the game's table's nearest rows to his pixel sizes (body and buttons Tahoma 14, small Tahoma 12,
  heads Times New Roman 16 bold, names and title Times New Roman 24 bold); a scroll bar's ball can't
  be dragged and a held arrow does not repeat (an art control reports a click only, no press held or pointer moved):
  its arrows step, its track pages by what shows less a step as his; the wheel, an arrow and a page jump where his
  glide there in 40 ms (the form's timer is 100 ms); an art button has no focus colour; an edit box's text is not
  centred in its height; his screen grew wider with the window, this one keeps the 4:3 design, so the offer's who,
  on whom and percent buttons are narrower than his (110, 110 and 60 against his 140 and 170) and a long label is cut;
  a long name is cut at a word, not at a letter.

## The map type

The game lists a random map type by its `.rmv` file in a running mod's `Data\Random Map Scripts\`. The mod ships
`Age of AI.rmv`, whose title is the string `map_age_of_ai` (`Strings\0409.txt`); retail put its entry into the list
from its code (`mapgen.c mapgen_types_add`, whose `map_types_add` has no body here). The map itself is made whole by
his hook of `EERandomMap::CreateRandomMap` (`api/random_map.cpp`): the script's generator is never run for it.

## The step's end

Retail hooks EEPhysics::Tick's last call, FlushWorld, for his step end (`patch_step_end`: the walls' joins and fits,
leaning start buildings, wall builders moving on, the AI's quick steps). Here it is a handler of `tick_end`
(`api/world.cpp`), registered before his safe point's, so it runs before it, as retail's step end comes before the
safe point between the loop's passes. The world is flushed already by then, so his hook's call of the original does
nothing there.

## Overrides of the game's functions

Besides those the generator makes (`marks.tsv`), these are written by hand:

- `EEUnit::TakeHit` (`api/player.cpp`, his `patch_kill_stat`: who killed whose units). Retail hooks the hitting
  player's statistics call as a hit kills, through an x86 thunk. Here the hit under way is remembered while TakeHit
  runs, and the game's `unit_killed` (which the unit's Kill announces as it starts) tells his hook of a unit that hit
  killed, by retail's rules: not nobody's (player 0), not hit by its own player; the building kinds series 2, the
  others 3. A death by anything but a hit is not counted, as in retail. The game has counted the kill: his hook's own
  add (`player_stats_add`) is skipped there.
- `EECPPersonnel::UnloadTransport` (`api/goal.cpp`, his `patch_shore_to_unload`): his hook is asked before the
  function, and an answer of nowhere leaves a landing's or an outpost ferry's transport loaded.
- `EECPResourceManager::FerryGatherers` (`api/goal.cpp`, his `patch_unload_ctor`): retail hooks the unload goal's
  construction at eight calls and refuses goals at this function's alone (`unload_from_rm`). Here his hook is asked
  first, and a refusal leaves the ferry unmade. The other seven fed only his diagnostic list and stay the game's.
- `EEPhysicsModel::AfterStep` also carries his spaceships' collisions (`api/movement.cpp`, `patch_spaceship`).
- `EEActiveGroup::MakeSlotGoal` (`api/formation.cpp`, his `patch_slot_goal`: the formations' own spots). Retail hooks
  LayOutFormation's construction of a unit's slot goal: his hook gets the goal's memory, moves the point and facing to
  the unit's planned spot and builds the goal (`goal_move_at`). Here the goal is the function underneath's to make, so
  another mod's MakeSlotGoal beneath stays in the chain: his hook is given a tag for the memory, which his code keeps
  only as a flag of the march (never read or compared), and `goal_move_at` on the tag asks the function underneath
  with his point and facing (`api/goal.cpp`). With it `patch_formation_slots` (EEFormation::Arrange) is taken too, and
  his install switches the formations on: the queued moves, the march, follow a leader, the stop and halt. Both games'
  LayOutFormation texts call MakeSlotGoal, and Art of Conquest's text of EEMPathTo::Execute calls the one beneath it,
  so his override of that (`api/messages.cpp`) stacks with AoC in either load order.
- `EEFindDropLocation` (`api/unit_type.cpp`, his `patch_aim` and `patch_missile_aim`: leading targets, homing
  missiles' intercept, `spread_missiles`' other target). Retail hooks two calls of it, FireShot's and a homing
  missile's each step (EEPMMissile::Home); the function has more callers (the range tests EECanBallisticHit and
  EEGetHitDistanceSquared, the aircraft's runs, the unit AI), which stay unled. FireShot's override marks the shot
  underneath, whose first call is its aim; a missile is told by its class's physics model, EEPMMissile (a class with
  none, a building's, is none). His point is copied through a `float[3]`. Under Art of Conquest the shots its module
  fires itself (its attack goals, its missiles' and projectiles' own calls) call its own FireShot text, which reaches
  no override, as its reload starts below: those shots are not led and `patch_fire` does not see them, where retail
  hooked AoC's call too. A shot that comes through the exe's FireShot to AoC's text does; a missile base's there takes
  its stored missile's aim (LaunchStoredMissile's call) as the shot's. The homing missiles' intercept is led in both
  games.
- `EEUUTargetSearch::IsCandidate` (`api/unit.cpp`, his `patch_target_ok`: attack-moves past buildings that can't
  shoot, a resigned player's roaming soldiers): one override for the test's four call sites, in both games (one text,
  out of line). His `target_ok` is the function underneath, never the exe's export, which is the override itself.
- `EEComplexUnit::StartReloadTimer` (`api/unit.cpp`, his `patch_reload_wait`: `[patches] reload`), the reload's four
  starts. Empire Earth's text is the plain store his `reload = aoc` replaced at four stores (an x86 thunk on retail):
  here his hook draws AoC's wait and hands it to the function underneath (`unit_reload_wait`), so a mod's own timing
  beneath stays. Under Art of Conquest its four callers are its module's own texts, which call its own function
  there: no override is reached, and `reload = ee` there is the game's own.
- `EEMiniMap::RedrawRect` (generated, `marks.tsv`: his `patch_minimap_redraw`): the box of ground the editor's paint
  tools changed, for his undo (next section).

## The scenario editor's undo

Retail patches the editor's 15 actions (place, delete, move, turn, paint, new maps, undo and redo) and the quick read
back from a test, and adds Ctrl+Z and Ctrl+Y to the editor's form. Here the editor tells every action it runs, before
and after it, by its kind (OpenEE64's `editor_action`): `editor_undo.c editor_undo_action` takes each kind as its
hook does - a step opened before (the units listed, the ground watched), the game's own run, the step left open after
- and is registered by `api/ui.cpp`. A paint stroke or a move is told by its kind's key, as retail's by the action's
class; a turn and a drag's units put at their places (`place_units_at`) share the turn's, so a drag is one step. Undo
and redo come before the game's own, which find nothing (no editor action is undoable). A new map clears the steps
before it, a quick load and a test of the scenario too. The paint tools' boxes come through `EEMiniMap::RedrawRect`.
The keys are given as the editor is made (`editor_made`, `AddModHotKey`), each posting the Undo or Redo button's
action; the buttons work as they are. What the undo calls (the mesh's heights, normals, shores and colours, a unit
deleted as the editor's Delete does, the ground told) has hand bodies in `api/map.cpp` and `api/ui.cpp`.

## Income shares

His income share (`dll/ai/treaty.c` INCOME SHARES, `TI_SHARE`) gives a taker a percentage of what the giver
gathers. Retail takes it off each load in the stock add's hooks, telling a load gathered by the call's return address
(`game/api/player.c` `stock_add_gathered`: the deposit's call, a mining building's). On OpenEE64 neither caller
(`EEDepositLoad`, `EEUCMiningBuilding::Update`) is open for override and a human's stock add
(`EEPlayer::AddResource`) is inline, so `openee64/shares_glue.h` takes the shares at the tick's end instead:

- What a player gathered is the game's statistics series that `EEDepositLoad` books each load in with the amount it
  adds (`EEPlayerStatistics` series 7 food, 8 wood, 9 gold, 10 stone, 11 iron; `api/player.cpp`
  `ageofai_gathered_of`). What grew since the last tick's end goes to his `share_taken` as one load, with the one
  return address `stock_add_gathered` answers here (`ageofai_gathered_ret`); every other stock add (his
  `hook_add_resource` on the computer players) is no income, so nothing is taken twice. `share_taken` books it in
  his `g_tr_share` (gathered, carried parts, paid: saved with his state) and pays each taker through the stock add;
  the giver's stock then gives up what was taken (the stock add with the amount negative: a computer player's through
  `hook_add_resource`, which passes a negative amount on untouched). His carried parts make a tick's sum the same as
  load by load.
- `patch_human_stock_add` installs no hook: it registers the handler of `tick_end`, as his `econ_install` calls it -
  before the step's end and the safe point, so a share set at a safe point runs from the next tick on. The baseline
  is read as a game starts or a save is loaded (`api/world.cpp`, after his game start): nothing before is income.
- Every PC alike: the statistics are the simulation's, read on its thread at the same tick, in the players' and the
  resources' order.
- Not as on retail: a mining building's yield is booked in no statistic and is not shared; Art of Conquest's robotic
  farm books its food as gathered and is shared; a trigger that raises a gathered statistic is shared (one that lowers
  it is not); the giver holds the whole load until the tick's end (what it spends meanwhile can take its stock below
  0 there), and the AI's own books of the giver's income (`hook_add_resource`: `metal.c`, the budgets, the navy and
  epoch accounts) count the whole load, not what is left. Exact as retail would need `EE_OVERRIDABLE(simulation)` on
  `EEDepositLoad` and `EEUCMiningBuilding::Update` (each then hands its stock add to the mod, as the return address
  told), or a hook of the stock add that names its caller.

## The safe point and saved games

Retail's safe point is a pass of the simulation's loop between two ticks (`dll/test/control.c` `safe_point`: the
queued surrenders, upgrades for walls and towers finished after them, units that answer fire or shoot units before
buildings, citizens sent back to a site, a resigned player's spoils, `setup.eeai`'s triggers, a random map's start at
sea, the notices on the screen, the chat's console). OpenEE64 has no such loop to hook: the mod listens to its
`tick_end` event (`ee/EEModEvents.h`, after each tick's flush, on the simulation's thread), which calls the same
function (`api/main.cpp` `ageofai_on_tick_end`). Only while a game runs: the menus' and the editor's parts of it have
no pass there. The log's `# control: sim loop hook ok` says it is registered.

Retail keeps the mod's memory of a game (the AIs' opinions, armies, plans, the scripts ...: `dll/persist.c`) in a
`.ageofai` file beside the save. On OpenEE64 the same bytes go into the saved game itself, the game's place for a
module's own state (`ee/EEModSavedState.h`, `api/main.cpp` `ageofai_keep_saved_state`): written as the game is saved
(not in the scenario editor), read back as the game loads it, inside the mod's game start after its new-game resets,
as retail reads its file. The log: `# persist: ... the state in the save kept` at the start, `state kept in the save`
at a save, `state of the saved game restored: N blocks, 0 skipped` at a load.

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
  move-goal and epoch-end statistics hooks, the game's operator delete and the attack alert. None crashed a test game.
- His camera, display, card, sound, editor and map-size installers still report FAILED in the log (the map sizes':
  `patch_map_dims` and `patch_map_scales` are left out, the scaling stays native in `EERandomMap::Generate`):
  `main.lua` and its files do their work through the engine's events instead (above, "The Lua side").
- The pipe's `plan` (econ.c cmd_plan) walks the whole plan in type order; retail's walk followed the tree's left links
  and left it after the first entry.

- Linux and macOS (below, "Linux and macOS"): built for Linux, not yet run; not built for macOS.
- The engine's events game_started, game_loaded and game_saving (the mod has its own game start and save hooks) and
  the speed cap are not wired yet.
- His drawing is deferred until OpenEE64's renderer has openings for it: the own renderer, his water but its
  reflections, silhouettes, smooth units, wrecks, the CRT look, the AI-plan overlay and the walls' looks. The water's
  reflections are OpenEE64's own now (its GX renderer, `[Graphics] Water Reflections` in its config.ini, on by
  default), not the mod's: his `water_reflections` and `water_reflection_ripples` keys do not reach them. Two kept bodies (`graphics_acquire`, `graphics_release`) would call
  retail's virtual slots with AoC on; only the collection hooks reach them, and those are left out.
- The engine's internals need OpenEE64 to open a function first: godmode, exit as a win, the editor's orders mode and
  block placing, the terrain colours and cliffs, the camera's zoom and turn, and the notices in the menus.

## Linux and macOS

His code reaches the operating system through `dll/base/os.h`. On Windows every `os_` name is a macro for the Win32
call it replaced, so retail's machine code is the same (`code_same.py`). On Linux and macOS each is a function over
POSIX: locks, atomics, time, threads, events, files, the environment. A path his code gives is the game's form; the
layer turns it into the system's (`os_host_native_path`, OpenEE64's `PlatPathToNative`).

What is Windows only, with a stand-in on Linux and macOS:

- the own renderer (Direct3D 11), its water, the display diagnostics, the D3D probe, the music guard;
- the crash box, the watchpoints, the hold profile, the code patchers (OpenEE64 hooks through its overrides instead);
- his dialogs (game settings, terrain, the map generator, the colour picker): the map generator's opens as "go on";
- the control pipe: the chat console is the only way in;
- the LLM's WinHTTP transport (a socket one instead).

## The same game on every PC

A multiplayer game runs in lockstep: every PC computes every AI's decisions itself, so they must come out the same bit
for bit, whatever system each PC runs. The mod follows the usual rules for that, on every OpenEE64 build (Windows
included: one native path, no `_WIN32` split in what decides):

- Mods are matched by their id and version, and the Mods page's settings are the host's (OpenEE64's mods checksum). The
  mod hashes no file of its own: `mp_settings.c` is retail's check only (`mps_install` returns on OpenEE64).
- Maths: no library sine, cosine, arctangent, power, exponent or logarithm in what decides. `sim_sinf`, `sim_atan2f`,
  `sim_powf` ... (`base/detmath.h`) are the library's on retail and `det_*` on OpenEE64: +, -, *, / and sqrt only, in
  double, rounded once, the same bits on x86-64 and ARM. OpenEE64 builds the module's C with its own float rules
  (`-ffp-contract=off`, double evaluation: docs/BUILD.md there). sqrt, floor, ceil, fabs and fmod are exact everywhere.
  Drawing (render, wrecks, the camera) and the scenario editor keep the library's.
- Sorting: `sim_sort` is a stable merge sort and `sim_bsearch` finds the first equal entry (`base/simsort.h`; qsort and
  bsearch on retail), and every comparator in what decides ends on something unique (a unit's serial).
- No memory address decides anything: tables of units remember their serial (`unit_get_serial`), of attack groups and
  subgroups their id (`attack_group_get_id`, `attack_subgroup_get_id`, per player), and match the address and the id
  both. A heap gives and reuses addresses differently on each system, so a table by address alone took a new unit for
  a dead one on one PC and not on another (and in retail's multiplayer, between two Windows PCs too).
- Text: letters and case by fixed tables (`base/chars.h`: ASCII classes, Windows-1252's case pairs), never the C
  library's locale or Windows's; a personality's text is Windows-1252 on every system.
- Files: a folder is listed sorted, names past ASCII left out (each system spells them in other bytes), and ini files
  are read by the mod's own parser, which follows Windows's rules (`base/os.h`).
- Random numbers: the decisions' generator (`rnd_game`) is seeded from the game's start seed (`game_start_seed`), the
  same on every PC, in single player too; `game_rand` is one series (msvcrt's formula) from that seed on every system.
- A decision (a script's `decide`, priorities, an `on_<situation>()` handler, a field's first value) sees nothing of
  this PC: no local player (`human` is any human's player), no language (`language` is empty, colours and civilizations
  in English), no clock, no LLM key in multiplayer. A line shown on the screen is this PC's alone, so it can't set a
  field; an AI's fields are made at its first step. A number turned into an integer out of range gives x86's result on
  ARM too (`expr.c x_trunc`).

The personalities are the game's synced files (OpenEE64's `ee/EEModSync.h`; `Sync` in `mod.ini`): the host's in
multiplayer, sent to each player as they join, this PC's own otherwise. At every game's start they are mounted where
the mod reads its personalities (`base/os.h` MOUNTED FOLDERS: that folder lists them alone, its disk unread) and read
again, every game (`eeaimod.c game_synced_personalities`, `persona.c persona_reload`: everything made of the old
files goes first, the texts' compiled cache too - `expr.c x_compiled_drop` -, so a PC ends as one that read only
these). `ai_dir` and `folder.link` don't apply there: they are this PC's, and the game's files are the mod's own
folder's. A file left out (`# synced files:` in the log) or a set without the mod's own files is a notice. A
decision can't read `word.*` (this PC's `language.eeai` in its language): a mistake there on every PC alike. A
function called counts as a loop's round towards the limit of rounds without a wait (`expr.c x_step_call`): a
function that calls itself twice at every level ends there instead of holding the game.

A host's files run on every PC, so on OpenEE64 what they can work out is bounded, the same on every PC, a mistake
where a limit is passed (all under `EE_MOD_NATIVE`; the Win32 build is unchanged):

- One count of rounds (1,000,000 without a wait) for everything one evaluation works out: its `{placeholder}`s and
  the functions they call (`struct xctx` `steps`), each item a list is made of, copied or looked at (`x_step_n`,
  `x_step_deep`: `[s, s]`, `contains`, `==` of structs and long texts, a value returned), every unit `units()` looks
  at, a long text filled or looked up.
- 64 MB of values asked for by one evaluation at most (`X_REGION_ASKED`), records inside each other 64 deep at most
  (`X_VALUE_LEVELS`).
- A personality's dict is a field's only (`name = dict<K, V>()` at a class's top; one made in a handler or a function is a
  mistake here, not on the Win32 build - `ageofai_check` doesn't tell it), of 256 entries and texts of 256
  characters at most; a text field holds 4096 characters at most.
- 20000 texts worked out for the game's decisions and handlers (`X_XC_GAME`), counted where first used for them;
  the first 100 handler mistakes of a game are logged.

Still this PC's: the keys of `ageofai\ageofai.ini` that are not on the Mods page ([ai_easy] / [ai_hard], the word
lists, Art of Conquest's keys). The same version ships the same file; a player who edits one plays another AI.
