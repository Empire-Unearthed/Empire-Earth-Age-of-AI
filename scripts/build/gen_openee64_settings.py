"""The mod's settings on OpenEE64's Mods page (run by scripts/build/openee64.sh, never by build.sh): dll_cs/settings/*.cs
(settings_read.py) -> openee64/config.ini, the mod's settings as the game shows them, and the mod's ageofai.ini without
them.

On the page: every key a game must share - of [general], [display], [editor], [ai_base], [ai_easy], [ai_hard],
[random_map] and [patches] - that a toggle (FLAG), a slider (INT, LIMIT, NUM, SHARE, FACTOR) or a choice (CHOICE) shows, in ageofai_config.exe's
tree: each section a heading (Level 1), each group a heading in it (Level 2, its own title), a place's advanced keys
under an "Advanced" heading one deeper (none where all its keys are advanced) - every heading shut at the start
(Open = 0), as the tool starts, and folded open on the page. A difficulty's own value is a key of the page named after
its section (ai_easy_pop_follow_human), as the page knows a key by its name alone; it shows as its [ai_base] key does.
Every one is Startup = 1: the module reads its settings once, as it starts (dll/settings/settings.c settings_read), and
a startup setting counts in the mods' checksum, so the players of a game play the same ones.
Left in ageofai.ini: the word lists (FLAGS) and texts (no type of the page's), a key whose code is off on OpenEE64
(OFF_HERE), and this PC's own keys ([local]: the picture, the camera, the sound, the interface, the editor's tools, the
language, the paths, the LLM) - most of them his hooks of the game's drawing, camera and interface, left out on
OpenEE64 (docs/openee64.md "Left out"). Five keys are [local] on retail and shared here (SHARED_HERE): on retail
they keep one PC apart from players without the mod or light only its own screen, here they set what every PC of the
game simulates. And the [local] keys the mod's Lua reads are on the page as Cosmetic = 1 (COSMETIC_HERE): ee.setting
reads the page alone; each player keeps his own value in a game with others, and none counts in the mods' checksum.

A share or factor is a slider in percent (settings.c adds the %). A number without a [range] (NUM) gets the slider's
bounds here: 0 (or its default, when below) to four times its default rounded up to a round number, at least 10; a
default of 9999 or more (an off marker: 65535) is its own top.

openee64/config.ini is git-ignored (made of dll_cs/settings/, like api/gen/); OpenEE64's native module step copies it
beside mod.ini. The ageofai.ini goes where --ini says (openee64.sh: the built mod's ageofai\\ageofai.ini).
usage: gen_openee64_settings.py [--ini PATH]"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import settings_read   # noqa: E402
import gen_settings   # noqa: E402

ROOT = settings_read.ROOT
CONFIG = os.path.join(ROOT, 'openee64', 'config.ini')
# the sections whose keys go on the page ([editor]'s terrain_palette decides the cliff pass of the mod's maps, which
# every PC makes itself: dll/engine/mapgen.c)
PAGE = ('general', 'display', 'editor', 'ai_base', 'ai_easy', 'ai_hard', 'random_map', 'patches')
# [local] on retail (each PC its own) but the simulation's here: the mod's switch and its vanilla play are a retail PC's
# way to play beside players without the mod, while here every PC of a game runs the module and plays what they say;
# the skirmish's day and night are EEPhysics' clock of the day, which every PC of a game runs; the goal markers are
# effects every PC of a game makes (main.lua's command_marker)
SHARED_HERE = ('enabled', 'vanilla_compatible', 'skirmish_day_night', 'skirmish_start_hour', 'goal_markers')
# [local] keys the mod's Lua reads (openee64/interface.lua, editor.lua, diplomacy.lua): the picture, the camera, the
# interface and the editor of this PC, on the page as Cosmetic
COSMETIC_HERE = ('selection_cards_by_kind', 'queue_numbers', 'editor_unit_search', 'camera_focus_stays',
                 'camera_epic_angle', 'camera_fov', 'camera_view_distance', 'fog_start', 'frame_watch', 'sound_log',
                 'diplomacy_screen')
# the page's help where OpenEE64 does a key's work otherwise than retail (main.lua, interface.lua, editor.lua): the
# file's lines tell retail's log, profile, renderer and dialogs, none of which is here (docs/openee64.md "The Lua side")
HELP_HERE = {
    'population_limit_max': "Population limit: the most the game's setup offers for its population limit (all players "
        "together; the game's own data: 1200 - 150 each with 8 players), its list in steps of 50 to 200, 100 to 1500, "
        "then 500 (the game's: 50 all the way), the multiplayer lobby's list too. A higher limit in the game's data is "
        "kept; 0 = the game's own, its steps too",
    'frame_watch': "Frame watch: a line in Mods\\mods.log every minute of frames, with the frame rate, the worst "
        "second's and the seconds under this many frames per second, and a line for each frame of 2 s or more (a "
        "stall). The menus and a paused game count too. A diagnostic: 0 = off (default), e.g. 35",
    'sound_log': "Sound diagnostics into Mods\\mods.log: a line every minute of frames with the sound channels, those "
        "in use and, for each sound, the plays it lost (dropped, replaced, paused) since the line before. all logs as "
        "drops does: no line for each play here",
    'fog_start': "Where the distance's haze starts, as a share of how far the camera sees at that zoom (the haze's "
        "end). 0% = the game's own. Lower starts the haze nearer, over more of the way",
    'terrain_palette': "The scenario editor's terrain panel gets fields that limit a stroke: min and max height, min "
        "and max slope (in the editor's height numbers, a cliff is a slope of 3 and more; empty: no limit), and a "
        "list: anything, no cliffs, only cliffs. It also decides the cliff pass of the mod's own maps, which every PC "
        "makes itself: every player of a game has the host's value. The map's own colours and the cliff and water "
        "boxes are not on OpenEE64",
    'diplomacy_screen': "The diplomacy screen: 1 = the mod's own (opinions, the talk with each player, treaties: "
        "tributes, an alliance, war on someone, vassalage; peace waits for the neutral stance, not on OpenEE64 yet), "
        "opened by the top bar's Diplomacy button; 0 = the game's (default)",
}
# keys whose code does not run on OpenEE64: the data order is the game's own there, Art of Conquest being a mod whose
# data the game searches first (dll/eeaimod.c install)
OFF_HERE = ('aoc_data_order',)
TYPES = {'FLAG': 'toggle', 'CHOICE': 'choice', 'INT': 'slider', 'LIMIT': 'slider', 'NUM': 'slider', 'SHARE': 'slider',
         'FACTOR': 'slider'}
HEAD = '; GENERATED by scripts/build/gen_openee64_settings.py from dll_cs/settings/*.cs - not to be edited'


def on_page(sec, k, base):   # base: [ai_base], whose key a difficulty's value is
    if k.name in COSMETIC_HERE:
        return settings_read.kind_of(sec, k) in TYPES
    if sec.name not in PAGE or k.name in OFF_HERE:
        return False
    if k.has('local') and k.name not in SHARED_HERE:
        return False
    if sec.kind == 'DIFF':
        sec, k = base, base_row(base, k)
    return settings_read.kind_of(sec, k) in TYPES


def base_row(base, k):   # a difficulty's key's row of [ai_base]
    return next(b for b in base.keys if b.name == k.name)


def nice_top(v):   # a slider's top for a number without a range: 4x, rounded up to 1, 2 or 5 of its power of ten
    top = max(10, v * 4)
    p = 1
    while p * 10 <= top:
        p *= 10
    for m in (1, 2, 5, 10):
        if m * p >= top:
            return m * p
    return top


def bounds(sec, k, kind):   # (min, max, step) of a slider, as the page reads them
    arg = settings_read.arg_text
    rng = k.attrs.get('range', [])[:2]
    if kind in ('SHARE', 'FACTOR'):
        lo, hi = (settings_read.percent(arg(x), k.where) for x in rng) if rng else ('0', '1000')
        return lo, hi, '1'
    if rng:
        return arg(rng[0]), arg(rng[1]), '1'
    d = int(k.default or 0)
    if d >= 9999:
        return str(min(0, d)), str(d), '1'
    return str(min(0, d)), str(nice_top(d)), '1'


def one_line(lines):
    return ' '.join(x.strip() for x in lines if x.strip()).replace('\n', ' ')


def label_of(k):
    return settings_read.arg_text(k.attrs['title'][0]) if 'title' in k.attrs else settings_read.title_of(k.name)


def config_ini(secs):
    out = [HEAD, '; Age of AI\'s settings on the Mods page: the keys of ageofai.ini that a game shares',
           '; (docs/openee64.md "Settings"). Each takes effect when the game starts again.', '']
    base = next(s for s in secs if s.kind == 'ALL')
    used = set()

    def header(name, label, level):   # a heading that folds (Level, Open): shut at the start, as ageofai_config.exe's
        key = 'h_' + name
        n = 2
        while key in used:
            key, n = 'h_%s_%d' % (name, n), n + 1
        if len(key) > 64:
            raise SystemExit("a heading's key is at most 64 characters: %s" % key)
        used.add(key)
        out.extend(['[%s]' % key, 'Type = header', 'Label = %s' % label, 'Level = %d' % level, 'Open = 0', ''])

    def setting(sec, k, docs):
        name, help_lines = k.name, docs[k.name]
        if sec.kind == 'DIFF':   # its own name and value, its [ai_base] key's type, bounds and label
            name, default = '%s_%s' % (sec.name, k.name), gen_settings.diff_value(base, k)
            sec, k = base, base_row(base, k)
        else:
            _, default = gen_settings.default_of(sec, k)
        kind = settings_read.kind_of(sec, k)
        if len(name) > 64 or name.lower() in used:
            raise SystemExit('%s: %s: a key of the page is unique and at most 64 characters' % (k.where, name))
        used.add(name.lower())
        out.extend(['[%s]' % name, 'Type = %s' % TYPES[kind], 'Label = %s' % label_of(k)])
        help_text = HELP_HERE.get(k.name) or one_line(help_lines)
        if help_text:
            out.append('Help = %s' % help_text)
        if kind == 'CHOICE':
            names = list(sec.enums[k.type].values())
            if any(',' in n for n in names):
                raise SystemExit('%s: %s: a choice\'s name with a comma' % (k.where, k.name))
            out.append('Choices = %s' % ', '.join(names))
        elif kind != 'FLAG':
            lo, hi, step = bounds(sec, k, kind)
            out.extend(['Min = %s' % lo, 'Max = %s' % hi, 'Step = %s' % step])
            default = default.rstrip('%')
        out.extend(['Default = %s' % default, 'Startup = 1'] + (['Cosmetic = 1'] if name in COSMETIC_HERE else []) + [''])

    def part(sec, keys, docs, name, level):   # keys of one place: the others, then the advanced under a heading of
        # their own one deeper (keys all advanced: as they are, their place's heading says enough)
        basic = [k for k in keys if not k.has('advanced')]
        advanced = [k for k in keys if k.has('advanced')]
        for k in basic:
            setting(sec, k, docs)
        if advanced and basic:
            header(name + '_advanced', 'Advanced', level)
        for k in advanced:
            setting(sec, k, docs)

    # ageofai_config.exe's tree: a section a heading, in it its keys outside any group, then each group (its class) a
    # heading one deeper with its own title; a place's advanced keys (the tool's Advanced box) a heading below its
    # others. A key after a group's } comes before the groups here: a heading holds every row up to the next of its
    # depth, so a key after a group would land in it
    for sec in secs:
        keys = [k for k in sec.keys if on_page(sec, k, base)]
        if not keys:
            continue
        docs, last = {}, []   # a key under another's comment (several keys, one comment): that comment
        for k in sec.keys:
            last = k.doc or last
            docs[k.name] = last
        titles = dict((k.grp, k.attrs['group'][0]) for k in sec.keys if k.grp and 'group' in k.attrs)
        groups = []
        for k in keys:
            if k.grp and k.grp not in groups:
                groups.append(k.grp)
        header(sec.name, sec.title, 1)
        part(sec, [k for k in keys if not k.grp], docs, sec.name, 2)
        for g in groups:
            name = '%s_%s' % (sec.name, g)
            header(name, titles.get(g, settings_read.title_of(g)), 2)
            part(sec, [k for k in keys if k.grp == g], docs, name, 3)
    return '\n'.join(out).rstrip('\n') + '\n'


def mod_ini(secs):   # ageofai.ini without the page's keys (a section left with none: left out) - gen_settings.ini's text
    # with that filter: its difficulties' values are read against the whole [ai_base]
    base = next(s for s in secs if s.kind == 'ALL')
    out = ["; Age of AI on OpenEE64: the keys a game shares are set on the game's Mods page (Mods, Age of AI), not here;",
           "; this file keeps the rest: this PC's own, the word lists and texts. A key the page has is read from the",
           "; page, whatever this file says.", '']

    def text(lines):
        return ['; ' + x if x else '' for x in lines]
    for sec in secs:
        keys = [k for k in sec.keys if not on_page(sec, k, base)]
        if sec.kind == 'TEST' or (sec.keys and not keys):
            continue
        out += text(sec.before) + ['[%s]' % sec.name]
        for k in keys:
            out += text(k.doc + gen_settings.values_doc(sec, k))
            if sec.kind == 'DIFF':
                out.append('%s=%s' % (k.name, gen_settings.diff_value(base, k)))
                continue
            _, v = gen_settings.default_of(sec, k)
            c = k.attrs.get('commented')
            if c is None and k.master:
                c = []
            if c is None:
                out.append('%s=%s' % (k.name, v))
            else:
                out.append(';%s=%s' % (settings_read.arg_text(c[1]) if len(c) > 1 else k.name,
                                       settings_read.arg_text(c[0]) if c and c[0] else v))
        out += text(sec.trailer)
    return '\n'.join(out) + '\n'


def write(path, text):
    try:
        cur = open(path, encoding='utf-8', newline='').read()
    except FileNotFoundError:
        cur = None
    if cur != text:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, 'w', encoding='utf-8', newline='\r\n').write(text)


def main():
    secs = settings_read.read_all()
    text = config_ini(secs)
    write(CONFIG, text)
    n = sum(1 for line in text.split('\n') if line.startswith('Type = ') and line != 'Type = header')
    if '--ini' in sys.argv:
        write(sys.argv[sys.argv.index('--ini') + 1], mod_ini(secs))
    print('gen_openee64_settings.py: %d settings on the Mods page -> openee64/config.ini' % n)


if __name__ == '__main__':
    main()
