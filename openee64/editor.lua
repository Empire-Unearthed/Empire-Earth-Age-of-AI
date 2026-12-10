-- Age of AI: the scenario editor's tools - the unit search, the placing's sanity check, the formations of the right
-- drag, the brush limits and the arrow keys. None of it is the simulation's: the editor runs no game.

-- The unit table's rows by unit class (a row's unit_type, the number the editor's events give), made at the first ask:
-- a mod loading after this one may add units
local rows
local function row_of(unit_class)
    if not rows then
        rows = {}
        for u in unit:rows() do rows[u.unit_type] = u end
    end
    return rows[unit_class]
end

-- Letter case folded as editor_search.c's es_lower does, Latin-1's accented capitals too (UTF-8's C3 80 .. C3 9E but
-- the multiplication sign, a capital's small letter 32 on)
local function folded(text)
    return (text:lower():gsub("\xC3([\x80-\x9E])", function(c)
        if c ~= "\x97" then return "\xC3" .. string.char(c:byte() + 32) end
    end))
end

-- The unit search (editor_search.c): a box over the unit list, which then lists only the classes whose shown name or
-- internal name has every word typed, at each key. The box has no event of its own text, so the unit tab's frame
-- looks at it
if ee.setting("editor_unit_search") then
    ee.ui.editor_control("Search", { kind = "edit_box", width = 160, beside = "units.unit_list", side = "top" })

    local typed, words = "", {}   -- the box's text the list was filled for, and its words
    local function search_changed()
        local text = ee.ui.value("Search") or ""
        if text == typed then return false end
        typed, words = text, {}
        for w in folded(text):gmatch("%S+") do words[#words + 1] = w end
        return true
    end

    ee.on("editor_units_update", function()
        if search_changed() then ee.ui.refill("units.unit_list") end
    end)
    ee.on("editor_unit_listed", function(unit_class, palette, owner, listed)
        search_changed()
        if not listed or #words == 0 then return end
        local u = row_of(unit_class)
        local key = u.name_string_id   -- a string's key, or a number no string has
        local names = folded(u:name()) .. "\n" .. (type(key) == "string" and folded(ee.ui.format(key)) or "")
        for _, w in ipairs(words) do
            if not names:find(w, 1, true) then return false end
        end
    end)
end

-- The units tab's row: the right drag's formation and the placing's sanity check
ee.ui.editor_row("Placing", { tab = "units" })

-- The right drag's formations (editor_formation.c, laid out as groupmove.c's fo_rows and fo_rings): with a formation
-- chosen the drag lays the selected units out instead of turning them where they stand - a line's front row or a
-- wedge's tip on the point pressed, facing the drag's way, a circle round it facing out or in. Again at each move of
-- the pointer, from where the units stood when the drag began, so they follow it. Only units that move; the ones
-- that fight up close in front, the ranged behind them, who has no attack at the back (a circle's inside). Rotate,
-- or nothing chosen, is the game's turn
local FORMATIONS = {
    -- pad: a unit's width by its size; aspect: a line's width : depth; wedge: each row this many units wider than
    -- the one before; circle: the way its units face
    { "ageofai_form_short_line",       pad = 1.4,          aspect = 2 },
    { "ageofai_form_long_line",        pad = 1.4,          aspect = 6 },
    { "ageofai_form_loose_line",       pad = 2.0,          aspect = 2 },
    { "ageofai_form_staggered_line",   pad = 2.0,          aspect = 3, staggered = true },
    { "ageofai_form_deep_wedge",       pad = 1.25,         wedge = 1 },
    { "ageofai_form_shallow_wedge",    pad = 1.25,         wedge = 2 },
    { "ageofai_form_inward_circle",    pad = 1.0,          circle = "in" },
    { "ageofai_form_outward_circle",   pad = 1.0,          circle = "out" },
}
local FRONT = 5         -- a line at least the game's short line wide: 5 units
local MIN_SIZE = 0.3    -- a unit's size counted at least this (a citizen's)
local BAND = 0.85       -- units this much of a band's largest or more share its rows
local RANGED = 2        -- a range of this many tiles or more: a ranged soldier (melee 0.5 .. 1.3, a javelin 3)

local items = { "ageofai_form_rotate" }
for i, f in ipairs(FORMATIONS) do items[i + 1] = f[1] end
ee.ui.editor_control("FormationLabel", { kind = "label", text = "ageofai_formation", width = 60, row = "Placing" })
ee.ui.editor_control("Formation", { kind = "combo_box", items = items, width = 120, row = "Placing" })

-- the list ordered by key, largest first, keeping the order of equal keys (table.sort does not)
local function sort_by(list, key)
    for i = 2, #list do
        local v, j = list[i], i
        while j > 1 and key(list[j - 1]) < key(v) do
            list[j] = list[j - 1]
            j = j - 1
        end
        list[j] = v
    end
end

-- the units front first (0) to back (3)
local function rank_of(u)
    if u.attack <= 0 then return 3 end
    if u.range >= RANGED then return 1 end
    return 0
end

-- a row of units left to right at depth y round x 0, shifted by dx
local function place_row(row, y, dx)
    sort_by(row, function(f) return -f.across end)
    local width = 0
    for _, f in ipairs(row) do width = width + f.w end
    local x = dx - width / 2
    for _, f in ipairs(row) do
        f.at = { x + f.w / 2, y }
        x = x + f.w
    end
end

-- lines and wedges: rows front to back from y 0. Units of one rank and like size make a band, in rows of its own (a
-- row is as deep as its largest unit); the ranks front to back, a rank's bands and the units in them by how far ahead
-- they stand now, so no one walks through the others
local function lay_rows(units, form)
    sort_by(units, function(f) return f.along end)
    local by_size = table.move(units, 1, #units, 1, {})
    sort_by(by_size, function(f) return f.w end)
    sort_by(by_size, function(f) return -f.rank end)
    local band
    for _, f in ipairs(by_size) do
        if not band or f.rank ~= band.rank or f.w < band.largest * BAND then
            band = { rank = f.rank, largest = f.w, along = 0, n = 0 }
        end
        band.along, band.n = band.along + f.along, band.n + 1
        f.band = band
    end
    sort_by(units, function(f) return f.band.along / f.band.n end)
    sort_by(units, function(f) return -f.rank end)

    local area, largest, mean = 0, 0, 0
    for _, f in ipairs(units) do
        area, mean, largest = area + f.w * f.w, mean + f.w, math.max(largest, f.w)
    end
    mean = mean / #units
    local width = largest
    if not form.wedge then width = math.max(math.sqrt(area * form.aspect), mean * FRONT, largest) end

    local i, row, y, before = 1, 0, 0, 0
    while i <= #units do
        local first = units[i]
        local fits = form.wedge and first.w * (1 + form.wedge * row) or width
        local line, sum, deep = {}, 0, 0
        repeat
            local f = units[i]
            line[#line + 1], sum, deep, i = f, sum + f.w, math.max(deep, f.w), i + 1
        until i > #units or units[i].band ~= first.band or sum + units[i].w > fits + 0.001
        if row > 0 then y = y - (before + deep) / 2 end
        place_row(line, y, form.staggered and row % 2 == 1 and mean / 2 or 0)
        before, row = deep, row + 1
    end
end

-- circles: one ring of every unit round the point, packed by their widths, each where it stands now round the point
-- (counter-clockwise from the right). Neighbours stand on the chord, shorter than the arc: the radius widened by the
-- arc's share over it
local function lay_ring(units)
    if #units == 1 then
        units[1].at = { 0, 0 }
        return
    end
    local sum, half = 0, math.pi / #units
    for _, f in ipairs(units) do sum = sum + f.w end
    local radius = sum / (2 * math.pi) * half / math.sin(half)
    sort_by(units, function(f) return -(math.atan(f.p[2], f.p[1]) % (2 * math.pi)) end)
    local at = 0
    for _, f in ipairs(units) do
        local angle = 2 * math.pi * (at + f.w / 2) / sum
        f.at = { math.cos(angle) * radius, math.sin(angle) * radius }
        at = at + f.w
    end
end

-- the drag going on: its press point, its selection and its units as they stood when it began. A new drag may press
-- where the last one did (the camera still, the same pixel), so the selection tells it too
local drag = {}

ee.on("editor_right_drag", function(x, y, facing)
    local form = FORMATIONS[ee.ui.value("Formation") or 0]
    if not form then return end
    local selection = ee.ui.editor_selection()
    local selected = table.concat(selection, ",")
    if drag.x ~= x or drag.y ~= y or drag.selected ~= selected then
        drag = { x = x, y = y, selected = selected, units = {} }
        for _, id in ipairs(selection) do
            local e = ee.ui.editor_unit(id)
            local u = row_of(e.unit_class)
            if u.max_velocity > 0 then
                drag.units[#drag.units + 1] = { id = id, x = e.x, y = e.y, w = math.max(e.size, MIN_SIZE) * form.pad,
                                                rank = rank_of(u) }
            end
        end
    end
    local units = drag.units
    if #units == 0 then return end

    -- their places along and across the facing from their middle, and round the press point (right, ahead)
    local ahead, right = { -math.sin(facing), math.cos(facing) }, { math.cos(facing), math.sin(facing) }
    local mx, my = 0, 0
    for _, f in ipairs(units) do mx, my = mx + f.x / #units, my + f.y / #units end
    for _, f in ipairs(units) do
        local dx, dy, px, py = f.x - mx, f.y - my, f.x - x, f.y - y
        f.along, f.across = dx * ahead[1] + dy * ahead[2], dx * right[1] + dy * right[2]
        f.p = { px * right[1] + py * right[2], px * ahead[1] + py * ahead[2] }
    end
    local laid = table.move(units, 1, #units, 1, {})
    if form.circle then lay_ring(laid) else lay_rows(laid, form) end

    local places = {}
    for i, f in ipairs(units) do
        local ox = right[1] * f.at[1] + ahead[1] * f.at[2]
        local oy = right[2] * f.at[1] + ahead[2] * f.at[2]
        local face = facing
        if form.circle and math.abs(ox) + math.abs(oy) > 0.001 then
            face = form.circle == "out" and math.atan(-ox, oy) or math.atan(ox, -oy)
        end
        places[i] = { id = f.id, x = x + ox, y = y + oy, facing = face }
    end
    -- a spot off the map fails the whole placing: the units stay as the game's turn left them for this move
    pcall(ee.ui.editor_place, places)
end)

-- The sanity check (editor_place.c): ticked, a unit is placed anywhere on the map, not only where the game's check
-- lets it. Retail's box says "Sanity check" and starts ticked; an editor's check box starts unticked here, so this
-- one says the other way round. Gates and walls keep their own check. Shown only while placing
ee.ui.editor_control("PlaceAnywhere", { kind = "check_box", text = "ageofai_place_anywhere", width = 130,
                                        row = "Placing" })
ee.on("editor_units_update", function(placing) ee.ui.show("PlaceAnywhere", placing) end)
ee.on("editor_can_place", function()
    if ee.ui.value("PlaceAnywhere") then return true end
end)

-- The brush limits (terrain_filter.c): the terrain brush paints only the tiles within the heights and slopes given and
-- by the cliffs' choice - an empty field no limit. The numbers are the editor's height steps, half of its elevation
-- tool's (0.204 tiles), and a tile 3 of them steep or of a cliff's terrain is a cliff. (Retail's "Water at" is the
-- terrain colours' work, not ported.)
local HEIGHT_STEP = 0.204   -- tiles
local STEEP = 3             -- height steps from a tile's lowest corner to its highest
local SLACK = 0.001
local CLIFFS = { none = 1, only = 2 }   -- the cliffs' list's lines (0, or none chosen: anything)
local LIMIT_ROWS = {
    -- its row        its field     its text
    { "BrushHeights", "MinHeight",  "ageofai_min_height" },
    { "BrushHeights", "MaxHeight",  "ageofai_max_height" },
    { "BrushSlopes",  "MinSlope",   "ageofai_min_slope" },
    { "BrushSlopes",  "MaxSlope",   "ageofai_max_slope" },
}
if ee.setting("terrain_palette") then
    for _, name in ipairs({ "BrushHeights", "BrushSlopes", "BrushCliffs" }) do
        ee.ui.editor_row(name, { tab = "terrain" })
    end
    for _, f in ipairs(LIMIT_ROWS) do
        ee.ui.editor_control(f[2] .. "Label", { kind = "label", text = f[3], width = 60, row = f[1] })
        ee.ui.editor_control(f[2], { kind = "edit_box", width = 36, row = f[1] })
    end
    ee.ui.editor_control("CliffsLabel", { kind = "label", text = "ageofai_cliffs", width = 60, row = "BrushCliffs" })
    ee.ui.editor_control("Cliffs", { kind = "combo_box", width = 100, row = "BrushCliffs",
                                     items = { "ageofai_cliffs_any", "ageofai_cliffs_none", "ageofai_cliffs_only" } })

    -- whether a value is outside the fields' least and most
    local function outside(value, least, most)
        least, most = tonumber(ee.ui.value(least)), tonumber(ee.ui.value(most))
        return least and value < least - SLACK or most and value > most + SLACK
    end

    ee.on("editor_paint_tile", function(x, y, height, slope, cliff, paint)
        if not paint then return end
        local steps = slope / HEIGHT_STEP
        local steep = cliff or steps >= STEEP
        local cliffs = ee.ui.value("Cliffs")
        if cliffs == CLIFFS.none and steep or cliffs == CLIFFS.only and not steep
            or outside(height / HEIGHT_STEP, "MinHeight", "MaxHeight") or outside(steps, "MinSlope", "MaxSlope") then
            return false
        end
    end)
end

-- The arrow keys scroll the editor's camera as they do the game's (display.c: the editor's form never had them)
local ARROWS = {
    -- key      across   ahead
    up    = {   0,       1 },
    down  = {   0,      -1 },
    left  = {  -1,       0 },
    right = {   1,       0 },
}
for key, d in pairs(ARROWS) do
    ee.ui.editor_key(key, "held", function() ee.ui.scroll_camera(d[1], d[2]) end)
end
