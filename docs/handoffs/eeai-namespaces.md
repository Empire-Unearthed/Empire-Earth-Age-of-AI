# Design: the .eeai language's namespaces and classes (2026-11-28)

For the session that picks this up. Started from language.eeai's first shared word (`map_forest_size = word.size`,
a2e6c996..): the player asked why a word of the file needs `word.` inside its own file, then "having propper
namespaces and not dumping evrething in the same scope sound needed in general". His sketch, "a ver yrough sketch":

```
namespace personalites; //doubles as using personalites
class hedda : computer;

many_towers => me.towers >= 10
override lines = { }
```

and "i think the language should have no concept of files and folders, evrething eeai file gets loaded. but we
introduce namespace ns; (filescoped) and using like in c#". Nothing of it is built yet.

## Decided (the player, 2026-11-28)

- **Names are case-sensitive** (`Army` is not `army`).
- **No files and folders in the language:** every .eeai is loaded (point 1 below). A file declares `namespace ns;`
  (file-scoped, as in C#; it doubles as `using ns;`) and `using other;`; a file that declares none has a private
  namespace of its own (test scripts, setup.eeai).
- **Classes, file-scoped for now:** `class hedda : computer;` - its file's names are the class's members.
  `class name { }` blocks later ("should be easy from there").
- **One base only** for now (`hedda : knights`, `knights : computer`), no multiple bases.
- **`override` must be written** for a member a base has, and is a mistake where no base has the name - so a typo
  doesn't quietly add a new name.
- **Entry points in private namespaces:** the host calls `on_game()` (and the others) in every namespace that has
  one - setup.eeai's first, then a test's script, as today.
- **Saves:** fields saved by their name; that the names change with namespaces needs no compatibility (nothing is
  released).
- Loaded from: `<game>\ageofai\` with everything under it (personalities, mod, language.eeai, setup.eeai), plus a
  test's script for its run ("1. yes").

## Open: records a class adds to (the player: "maybe `merge lines { line =>""}` with merge as a new conditional
keyword? really unsure yet how to handle this best")

Today `lines` (and `decide`, `prompt`, `personality`, `style`) merge by key across the layers: the personality's own
entry first, a key it doesn't write from the first layer that has it - and a line with nothing to say now (its
conditions all fail, `[]`) falls through to the layers at run time. A whole-record `override lines = { }` would lose
the base's lines that must not go unsaid. The candidates:

1. **`merge lines = { greeting => ... }`** - a contextual keyword (a keyword only in that place, `merge` stays a name
   elsewhere): this record's entries replace the base's by key, the rest stay the base's; an entry that has nothing
   to say now falls through to the base's (the `=>` entries; a `=` entry simply replaces). `override lines = { }`
   then means what it says: the whole record replaced. Explicit in the file, the player's idea.
2. **Each entry a member of its own:** `override lines.greeting => ...` - no new keyword, but every entry needs one.
3. **The record's kind decides** (`lines` always merges) - nothing written, which the strict language avoids.

Leaning: 1. To settle with the player before step 3.

## Today (read off the code 2026-11-28; all in dll/)

- **Check time is one global pool:** script/expr.c x_fn_scan, run over every .eeai of the personalities folder and
  mod\ (voice/persona.c x_fn_scan_dir), fills `g_xvn[256]` names, `g_xfn[96]` functions with their parameter count,
  `g_xfld[64]` fields - full tables take no more names without a word (x_var_add, x_field_add), so a later file's
  names become "unknown". x_name_known accepts any file's name in any file: a name only fuchs.eeai declares passes
  in ritter.eeai and fails at run time (x_fail: the line falls to the next layer). Only a dotted name's head is
  checked (`colors.anything`, `word.anything` pass). Test scripts and setup.eeai check against that pool too.
- **Case-insensitive everywhere:** x_ieq, xkey_is (`_strnicmp`), the hash of xvars.
- **Kinds by scan order:** whether a name is data (`=`) or worked out (`=>`) and a function's parameter count come
  from the first file scanned that has it (x_var_data, x_fn_known).
- **A data name and a function are one entry** (xkey_is compares up to the `(`): the later replaces the earlier.
- **Nothing stops a file's name from hiding the host's** (`them`, `game`, a constant): a file's names come first at
  run time (expr.c xe_ident). A `let` field hides a name of another file.
- **Run time is layered** (persona.c): a personality's own names with its layers' copied in where it has none
  (persona_layers), `g_vars_sys` (mod/system.eeai, language.eeai's `word.x`) after them; an included file's line
  with its own names first, then the speaker's; a function body with its caller's names (late binding - what lets
  a personality's name replace a layer's: virtual members, in effect). System lines see only `g_vars_sys`.
- **Includes:** `include(...)` at most 8, 4 deep, `g_libs[16]`, mod/computer.eeai and mod/prompt.eeai added to every
  personality; `register_personality()` marks a personality.
- **The language server** (check/lsp_know.c lsp_names_load) has a list of its own: the file, mod\computer, prompt,
  system and the includes one deep (not mod\units.eeai) - other than the check's.
- language.eeai: its own names known only as `word.` (persona.c `x_var_add("word", ...)`), the alias
  `map_forest_size = word.size` (voice/texts.c words_alias).

## The design

- **A namespace** holds names (data, worked out, functions, fields, records, structs, interfaces, classes). A file
  adds to the namespace it declares - several files may declare the same one (mod\'s files all
  `namespace personalities;`, say). Names of one namespace are known in any order: the loader reads every file's
  declarations first (the scan, per namespace now, its tables growing - no silent limits), then checks each.
- **Lookup of a name** (one function for check time, run time and the language server):
  1. parameters and locals;
  2. the class's members - its own, then its base's, the speaker's class's override winning (late binding as a
     rule: a base's line asks for `many_towers` and gets the personality's);
  3. its namespace;
  4. its `using`s - a name two of them have is a mistake where it is used (C#'s ambiguity);
  5. the host's names (me, them, game, kind., unit., resource.) - which nothing may declare.
  A dotted name is checked whole: `colors.dark` a member colors has, `word.size` a name of namespace `word`.
- **The host's parts by name, not by file:** a class of namespace `personalities` deriving from `computer` that
  isn't `abstract` is a personality an AI may get (`register_personality()` goes); `include()` goes - the base class
  and `using` say it; the words are namespace `word` (language.eeai: bare names inside, `word.size` outside); the
  system lines namespace `system`; the prompt's pieces their own (mod/prompt.eeai: a base class of computer, or a
  namespace computer uses - to settle when it's built).
- **Mistakes, each with both places:** two names of one namespace or class (a data name and a function too); a name
  that hides the host's; a member with a base's name without `override`, `override` without one; a class whose base
  isn't a class; a circle of bases; an abstract class an AI is to get.

## Steps (a commit each; each one: `texts corpus` before and after in the same game - identical lines; every
shipped file and test script checks; tests/lang .expect; a tests/lang file for each new mistake)

1. **Case-sensitive names.** DONE 71151aa2 (2026-11-28): x_name_eq for every name, texts still case-blind (x_ieq);
   an unknown name in another case is told with the one there is; tests/mistakes/ (mistakes on purpose, the build
   compares the checker's words). No shipped file mixed case.
2a. **What a file sees (views).** DONE (2026-11-28, the commit after 71151aa2): the scan per file (expr.c THE FILES'
   NAMES: struct xsfile - names, functions, fields, includes, register_personality(); tables that grow, no limit),
   the view of the file being checked (x_view_begin / x_view_add; persona.c persona_view: own, includes, a
   personality's computer + prompt, system, the words; mod/system.eeai: own + words; language.eeai: own - its words
   bare, `map_forest_size = size`; a script, texfix.eeai: none). No view (run time): every file, as before. Checked:
   a personality using another's name, computer.eeai using a personality's, a library's name in a file that doesn't
   include it - each "an unknown name"; the corpus row for row the same (both outcomes of its game).
2b. **Namespaces.** DONE (2026-11-29). The player's answers: a using brings names only ("1. yes, only names");
   qualified names yes; scripts too, now ("everything inside config thats eeai is available at runtime and can be
   accesed by namespace"); the mod's root aoai, mod/units.eeai `aoai.unitkinds` ("make it aoai.unitkinds" - game.
   is the game's value), language.eeai `aoai.word`, mod/system.eeai `aoai.system`. Rules set on the way: `namespace
   a.b;` / `using a.b;` with the ;, before anything else of the file; a using is the file's own (a personality's
   own `using aoai.unitkinds;` - computer.eeai's doesn't count in it); a qualified name from the file's namespace
   outwards, then within each using, then from the top; a namespace's name worked out with its own file's namespace
   and usings (expr.c x_ns_find, xvars own[]); using and namespace words of the language. Built: the scan reads
   them (xsfile ns, use), the view adds a file's namespace and usings (x_view_file), the run has a table a namespace
   (x_ns_put from tfile_parse_at, x_ns_find in xe_ident and calls), a script carries its namespace and usings
   (xcode nsr), --bench reads the config above the script. Not yet: a namespace's record whole, a qualified
   function call, ambiguity between two usings (the first wins), the language server's completion (step 4).
3. **File-scoped classes.** DONE (2026-11-29, the player: "go with merge, start step 3"): `[abstract] class name :
   base;` (expr.c CLASSES: the scan's class, base and records with their modifiers; tl_class_line, tl_member_why),
   `override` for a base's name or function, `merge` / `override` for a base's record, a base's field a mistake;
   a personality a class not abstract that reaches computer (persona.c: the base the one layer, the records it
   overrides cut the chain - stop, ST_*); include() and register_personality() gone; the personalities in namespace
   aoai.personalities (a class file's names are members), computer.eeai abstract class computer : prompt,
   prompt.eeai abstract class prompt, _template.eeai abstract class _template : computer. Was:
   **File-scoped classes** (after the merge question): `class x : base;`, `abstract`, `override` (and `merge`?),
   personalities as classes, `include()` and `register_personality()` gone; the shipped personalities and mod\
   rewritten; saves keyed by the new names.
4. **The language server on the same lookup.** DONE (2026-11-29): check/lsp_know.c lsp_reach scans the personality
   folder, mod\ and language.eeai (a script: the config\personalities above it) as the editor has them and takes the
   file's view as the check does (x_view_file, mod\system.eeai for a folder's file) - completion offers those names
   only; after a namespace and a dot its names and inner namespaces (lsp_ns_members), the namespaces a qualified name
   may start with among the values, the namespaces after using / namespace, the classes after class x :, the bases'
   records (merge) and names, functions and records (override) after those words; namespace, using, class, abstract,
   override, merge at the top instead of include / register_personality. Hover and go-to of a qualified name by its
   namespace (lsp_ns_def); go-to falls back to the word at the cursor where the check's record has no use (a script's
   {placeholder}). The server installs the host now (the program's records - lines, personality - were listed as
   data names before).
5. **Docs and tools.** DONE (2026-11-29): README.md and docs/scripts.md through steps 1-4, the rest now - README's
   "layers" are the bases, docs/diplomacy.md's register_personality() a class of computer, _template.eeai's head
   (gen_persona.py) the class line to change; the VS Code grammar (gen_vscode_grammar.py) colours merge / override
   before a record, a name or a function (the records' keys inside merge lines = { were left uncoloured), namespace /
   using lines and class lines, include / register_personality gone; gen_eeai_readme.py leaves the README as it is.
   Was: **Docs and tools:** config/personalities/README.md, docs/scripts.md, gen_persona.py (_template.eeai),
   gen_eeai_readme.py, the VS Code grammar (gen_vscode_grammar.py: namespace, using, class, abstract, override).
6. **Two usings with one name; qualified calls.** DONE (2026-11-30, the player: "two using containing the same name
   should be handled like c# i think, demanding fully qualified use of that name"): expr.c x_ambiguous - a name or
   function the file's own side (itself, its bases, its namespace, what the host gives it) doesn't have but two
   usings' files do is a mistake where it is used, naming both written whole; at run time x_ns_find gives neither. A
   namespace's function written whole (`aoai.test.left.twice(2)`): the check (x_ns_fn_known) and the run (xe's call,
   before a relation). tests/mistakes/ns_ambiguous, ns_ambiguous_call with their namespaces in ns_ambiguous.files/
   (build.sh: a copy of the shipped personality folder with them in it). Corpus the same (7966 lines at 5 and 15 min).
   Seen on the way: the run reads only mod\'s named files (computer, prompt, units, system) while the check scans
   every file of mod\ - a file of one's own there checks but isn't there at run time (the personality folder's own
   files are). Still open: a namespace's record as a whole, `class name { }` blocks.
