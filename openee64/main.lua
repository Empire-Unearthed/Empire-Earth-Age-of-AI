-- Age of AI
-- What the retail mod puts right in the game's data from its C code, written here into the game's tables as they
-- load: the tables are one for every player and game, so the change is the data's own, the same on every PC. Each
-- mirrors its C (dll/engine/type_fixes.c, build_menu.c, pop_limit.c), whose path is off on OpenEE64 (dll/eeaimod.c
-- ai_step_end; the population limit's frame hook is not installed here).

-- Art of Conquest's tables are the AoC mod's, set as it loads: it loads before this one, or what is changed here is
-- set over again
local AOC = ee.mods.active("unearthed.aoc")

-- The Robotic Farm on a hill (type_fixes.c): it has the Farm's flag that spares it the placement's slope rule, but
-- unlike the Farm, whose field follows the ground, it levels its footprint to the lowest of its corners as it is
-- laid - the AI's farms and a granary's dug into hills or flattened them. Without the flag it has the slope rule of
-- every building that levels.
if AOC and unit "b  Robotic Farm".builds_on_elevation then
    unit "b  Robotic Farm" { builds_on_elevation = false }
    ee.log("Age of AI: the Robotic Farm gets the placement's slope rule (it levels its ground)")
end

-- The build menus (build_menu.c): the Space Age's buildings have the slots of the Dock, the Navy Yard and the
-- Lighthouse of Alexandria, and the panel shows the later of two in a slot - on a map with sea and space the sea's
-- were gone. Each moves up over its own: the Space Dock and the Space Turret into the third and fourth rows' free
-- column 6, the Orbital Space Station into the fourth's column 12. The prophet's Meteor Storm covered the Hurricane
-- the same way: one row up. A slot that is not the data's own is another mod's choice, and stays.
local ROW = 16   -- a row of the panel's slots
local MOVED_UP = {
    -- button                             its slot   rows up
    { "Space Dock",                       6,         2 },
    { "Space Turret",                     22,        2 },
    { "Wonder-Orbital Space Station",     28,        2 },
    { "Meteor Storm",                     10,        1 },
}
if AOC then
    for _, b in ipairs(MOVED_UP) do
        local name, was, rows = b[1], b[2], b[3]
        local to = was + rows * ROW
        local now = button(name).position
        if now == was then
            button(name) { position = to }
        elseif now ~= to then
            ee.log(("Age of AI: the %s's button in slot %d, not the data's %d - left there"):format(name, now, was))
        end
    end
end

-- The population limit's most (pop_limit.c), in Empire Earth and Art of Conquest alike: the most the game's setup
-- offers (the world table's row 26, the unit limit's least and most: 1200 in the game's data) raised to the setting;
-- a game data with more keeps its own, and 0 is the game's own. The setup's list goes on in the game's steps of 50 (the
-- retail mod's own steps are a hook of the setup's code).
local UNIT_LIMIT = world_value "#26"
local most = ee.setting("population_limit_max")
if most > 0 and UNIT_LIMIT.long_value2 < most then
    UNIT_LIMIT { long_value2 = most }
end
