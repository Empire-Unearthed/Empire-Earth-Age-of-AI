-- Age of AI
-- What the retail mod does from its C code through hooks of the game's code, done here by the mod's script: its fixes
-- of the game's data, written into the tables as they load (the tables are one for every player and game, so the
-- change is the data's own, the same on every PC), and its answers to OpenEE64's events. Each mirrors its C
-- (dll/engine/), whose hook is not installed on OpenEE64. This file has what every PC of a game must do alike: it reads
-- only the settings the host gives every player and the game's own state. interface.lua has what is this PC's own (the
-- unit bar, the camera, the logs), editor.lua the scenario editor's tools.

-- Art of Conquest's tables are the AoC mod's, set as it loads: it loads before this one, or what is changed here is
-- set over again
local AOC = ee.mods.active("unearthed.aoc")

-- The Robotic Farm on a hill (type_fixes.c): it has the Farm's flag that spares it the placement's slope rule, but
-- unlike the Farm, whose field follows the ground, it levels its footprint to the lowest of its corners as it is
-- laid - the AI's farms and a granary's dug into hills or flattened them. Without the flag it has the slope rule of
-- every building that levels.
if AOC and unit "b  Robotic Farm".builds_on_elevation then
    unit "b  Robotic Farm" { builds_on_elevation = false }
    ee.log("the Robotic Farm gets the placement's slope rule (it levels its ground)")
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
            ee.log(("the %s's button in slot %d, not the data's %d - left there"):format(name, now, was))
        end
    end
end

-- The population limit's most (pop_limit.c), in Empire Earth and Art of Conquest alike: the most the game's setup
-- offers (the world table's row 26, the unit limit's least and most: 1200 in the game's data) raised to the setting;
-- a game data with more keeps its own, and 0 is the game's own.
local UNIT_LIMIT = world_value "#26"
local most = ee.setting("population_limit_max")
if most > 0 and UNIT_LIMIT.long_value2 < most then
    UNIT_LIMIT { long_value2 = most }
end

-- The setup's list of limits (pop_limit.c pl_next): steps of 50 below 200, 100 below 1500, then 500, and the most
-- last when it falls between two steps (the game's list ends at the last step below it). 0 keeps the game's 50s. The
-- lobby's list takes these steps too: the most and the setting are the same on every PC.
local LIMIT_STEPS = {
    -- below      step
    { 200,        50 },
    { 1500,       100 },
    { math.huge,  500 },
}
if most > 0 then
    ee.on("unit_limit_step", function(limit)
        local step
        for _, s in ipairs(LIMIT_STEPS) do
            if limit < s[1] then
                step = s[2]
                break
            end
        end
        local left = UNIT_LIMIT.long_value2 - limit
        if left > 0 and left < step then return left end
        return step
    end)
end

-- Goal markers (groupmove.c): a group order's circle at every unit's goal, not only the first 15 units' (20 in a
-- formation). The markers are effects every PC makes, so the setting is one the host gives every player. (The unload
-- order keeps OpenEE64's 10 markers; retail lifted that cap too.)
if ee.setting("goal_markers") then
    ee.on("command_marker", function() return true end)
end

-- Civilization powers off in Art of Conquest's skirmishes (civ_powers.c): the powers are the levels of AoC's "Special
-- Powers" category, which its module adds after the data file's categories. The game numbers only the table's rows
-- with an index (above 0: the shipped data has two rows without one), so AoC's is the count of those - counted at the
-- first ask, when every mod's rows are in. A random map's players are not sold that category, so no power is theirs;
-- scenarios and campaigns (the editor's test among them) keep their powers. The handler is given the upgrade's
-- category, not its level: the category is all powers. AoC adds the category only when it loads before this mod, as
-- AOC says.
if AOC and not ee.setting("skirmish_civ_powers") then
    local powers
    ee.on("can_buy_civ_attribute", function(player, category)
        if not powers then
            powers = 0
            for c in civ_attribute:rows() do
                if c.mIndex > 0 then powers = powers + 1 end
            end
        end
        if category == powers and ee.game.kind == "random_map" then return false end
    end)
end

-- Map sizes past Gigantic (map_sizes.c): after the game's six, in every list of sizes (the setup, the lobby, the
-- editor). His script's numbers are scaled to them by the native module (random_map.cpp's Generate).
local MAP_SIZES = {
    -- name        its text             tiles a side
    { "Enormous",  "map_size_enormous", 300 },
    { "Colossal",  "map_size_colossal", 400 },
    { "Titanic",   "map_size_titanic",  500 },
}
if ee.setting("map_sizes") then
    for _, s in ipairs(MAP_SIZES) do
        ee.map_size(s[1], { text = s[2], width = s[3], height = s[3] })
    end
end

ee.include("interface.lua")
ee.include("editor.lua")
-- the diplomacy screen: its command (the treaties into the game, every PC) and its form (this PC's)
ee.include("diplomacy.lua")
