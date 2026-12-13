-- Age of AI: THE DIPLOMACY SCREEN OF THE MOD'S OWN on OpenEE64 - his dll/screens/diplomacy.c, the same screen on
-- ee.ui ([general] diplomacy_screen: the top bar's Diplomacy button opens it in place of the game's; off by default,
-- the game's then, as his key has it). His is a form made in code on the UI's thread, which OpenEE64 has no way to
-- make; here a form of the database's, a copy of the game's diplomacy screen, its controls copies of the game's own
-- (its title, its buttons, the chat's edit box) and art controls for what his screen placed anew as it changed (the
-- players' rows, the timeline, the card, the offer's lines, the frames). Three columns as his: the players, the
-- conversation with the one selected (its talk, a proposal of its to you, your offer), the items to put into the
-- offer. His layout's numbers in the design's pixels (1024 x 768, his DS_* and his place functions'), where his
-- columns are at a 4:3 window.
--
-- WHAT IS GAME STATE AND WHAT IS NOT (lockstep): the treaties - a proposal, "what would it take", an answer, a war
-- declared - go out as the command ds_treaty (ee.ui.send), which every PC runs in a tick for the player who sent it;
-- its handler (below, the simulation's) writes them into the player's mailbox, saved properties the native module
-- declared, and the module hands them to his treaty.c at the tick's end (openee64/diplomacy_glue.h), as his own
-- message did. Everything else here is this PC's alone and never reaches a simulation handler: the texts the module
-- gives (ee.ui.on_text: the state, the talk, the answers - his words and the players' names as this PC shows them),
-- the offers written, the widths measured. A chat line goes out as the game's own (ee.ui.chat).
--
-- PEACE: his peace is the neutral stance (game/neutral.c), whose hooks of the game are not on OpenEE64 yet - its item
-- stays grey with that reason, never sent: an offer or a proposal holding it is not proposed or accepted (Counter
-- leaves it out), and the command drops one that would be (his relation_set would drop the stance and carry out the
-- rest of the treaty).

local SCREEN = ee.setting("diplomacy_screen")

-- ---- the mailbox's command (every PC, the simulation's): a treaty of the sending player's into its first free
-- slot - op (his TR_*), to, n and its items packed "kind,by,res,third,amount;..." (diplomacy_glue.h reads them at
-- the tick's end). Always made, whatever this PC's key: a command is the game's. More than its slots in one tick:
-- dropped, logged
local SLOTS, ITEMS = 4, 8
ee.command("ds_treaty", function(player, op, to, items)
    if math.type(op) ~= "integer" or op < 0 or op > 6 or math.type(to) ~= "integer" or to < 1 or to > 15
        or type(items) ~= "string" or player < 1 or player > 15 then
        return
    end
    local list = {}
    for kind, by, res, third, amount in items:gmatch("(%d+),(%d+),(%d+),(%d+),(%d+);?") do
        kind, by, res, third, amount = tonumber(kind), tonumber(by), tonumber(res), tonumber(third), tonumber(amount)
        if #list >= ITEMS or kind > 6 or by > 15 or res > 6 or third > 15 or amount > 1000000 then return end
        list[#list + 1] = { kind, by, res, third, amount }
        -- (peace, the neutral stance OpenEE64 lacks, is never proposed, asked or accepted; a reject is harmless)
        if kind == 3 and op <= 2 then return end
    end
    local box = ee.properties.player[player]
    for k = 1, SLOTS do
        local slot = "ds_m" .. k .. "_"
        if box[slot .. "op"] == 0 then
            box[slot .. "op"], box[slot .. "to"], box[slot .. "n"] = op + 1, to, #list
            for i, it in ipairs(list) do
                box[slot .. "i" .. i] = it[1] | it[2] << 8 | it[3] << 16 | it[4] << 24
                box[slot .. "a" .. i] = it[5]
            end
            return
        end
    end
    ee.log(("diplomacy: player %d's treaty dropped, %d waiting this tick"):format(player, SLOTS))
end)

-- the form is made whatever the key (the database is every PC's; nothing of it counts in a game's checks), shown only
-- through the button the key takes over
local WINDOW = "AoAI Diplomacy"
local DESIGN_W, DESIGN_H = 1024, 768

-- his constants (diplomacy.c), design pixels
local DS_LEFT, DS_RIGHT, DS_TOP, DS_BOTTOM = 0.1, 0.9, 0.08, 0.92
local MARGIN, GAP, BTN_H = 24, 16, 29.33
local BTN_STEP, ROW_H, SEND_W = BTN_H + 4, BTN_H + 2, 130
local CHAT_LH, BAR_W, PAD, LEGEND = 24, 20, 6, 4
local BEVEL = 2
local GREY, BACKDROP, ARM_MS = 0.6, 0.72, 4000
local TI_TRIBUTE, TI_TRIBUTE_MIN, TI_PEACE, TI_ALLIANCE, TI_WAR, TI_VASSAL = 1, 2, 3, 4, 5, 6
local TR_PROPOSE, TR_ASK, TR_ACCEPT, TR_REJECT, TR_OFFER_ACCEPT, TR_OFFER_REJECT, TR_WAR = 0, 1, 2, 3, 4, 5, 6
local REL_ALLIED, REL_ENEMY, REL_NEUTRAL = 0, 1, 2
local RES_KEY = { [2] = "ds_res_food", [3] = "ds_res_wood", [4] = "ds_res_stone", [5] = "ds_res_gold", [6] = "ds_res_iron" }

-- his columns (ds_columns at a 1024 x 768 window)
local L0 = DS_LEFT * DESIGN_W + MARGIN
local R1 = DS_RIGHT * DESIGN_W - MARGIN
local INNER = R1 - L0
local LW = math.max(180, math.min(250, INNER * 0.24))
local RW = math.max(170, math.min(230, INNER * 0.22))
local L1, R0 = L0 + LW, R1 - RW
local M0, M1 = L1 + GAP, R0 - GAP
local TOP, BOTTOM = DS_TOP * DESIGN_H + MARGIN, DS_BOTTOM * DESIGN_H - MARGIN

-- the game's fonts nearest his sizes at 768 (the table's sizes are points; his pixels x 0.75 + 1): Tahoma 14 his body
-- and items (18, 17), Tahoma 12 his small (16), Tahoma 16 his buttons (20), Times New Roman 16 bold his heads (18),
-- Times New Roman 24 bold his names (26) and the title (34: the game's diplomacy title's own font)
local F_BODY, F_SMALL, F_BTN, F_HEAD, F_NAME, F_TITLE = 27, 26, 28, 46, 18, 18

local function with(block, more)
    for k, v in pairs(more or {}) do block[k] = v end
    return block
end
-- a control's place: left, top, right, bottom in the design's pixels, as fractions
local function box(x0, y0, x1, y1)
    return { left_offset = x0 / DESIGN_W, right_offset = x1 / DESIGN_W, top_offset = y0 / DESIGN_H,
             bottom_offset = y1 / DESIGN_H }
end
local function rgb255(c) return { text_foreground_red = math.floor(c[1] * 255 + 0.5),
                                  text_foreground_green = math.floor(c[2] * 255 + 0.5),
                                  text_foreground_blue = math.floor(c[3] * 255 + 0.5) } end
-- his k_ds_focus: a button's text under the mouse
local FOCUS = { focused_line_red = 255, focused_line_green = 217, focused_line_blue = 115 }

-- ---- THE FORM: the game's diplomacy screen's, at his place (DS_LEFT .. DS_BOTTOM), two groups - the art (0) under
-- the controls that take clicks (1: the mouse looks through the last group first)
ee.ui.form(WINDOW, { based_on = "Diplomacy Screen", designed_width = DESIGN_W, designed_height = DESIGN_H,
                     left_offset = DS_LEFT, right_offset = DS_RIGHT, top_offset = DS_TOP, bottom_offset = DS_BOTTOM,
                     control_group_count = 2 })
-- its backdrop: the game's, his opacity (DS_BACKDROP: the game behind it stays in view)
background (WINDOW .. ": Diplomacy Background") {
    left_offset = DS_LEFT, right_offset = DS_RIGHT, top_offset = DS_TOP, bottom_offset = DS_BOTTOM, opacity = BACKDROP,
}

-- the art: copies of an empty picture control in a font; layers in the design's pixels from its top left
local ROWS_TOP, ROWS_BOTTOM = TOP + 52, BOTTOM - 22 * LEGEND - 8
local ITEMS_BOTTOM = BOTTOM - (BTN_H + 10 + BTN_H + 8)
local function art(name, font, x0, y0, x1, y1, wheel)
    ee.ui.control(name, with({ based_on = "SRMPlayerLag Bitmap 01", form = WINDOW, is_visible = 1, group = 0,
                               string_table_id = 0, font_table_index = font, art = { wheel = wheel } },
                             box(x0, y0, x1, y1)))
end
-- (made first: the first shown control under the mouse in a group takes its click - the rows' and the
-- timeline's bars before the texts over them)
art("DS Rows", F_BODY, L0, ROWS_TOP, L1, ROWS_BOTTOM, "DS Rows Wheel")
art("DS Mid", F_BODY, M0, TOP, M1, BOTTOM, "DS Chat Wheel")
art("DS Mid Head", F_HEAD, M0, TOP, M1, BOTTOM)
art("DS Name", F_NAME, M0, TOP, M1, TOP + 34)
art("DS Legend", F_SMALL, L0, BOTTOM - 22 * LEGEND, L1, BOTTOM)
art("DS Items", F_BODY, R0, TOP, R1, ITEMS_BOTTOM)
art("DS Items Head", F_HEAD, R0, TOP, R1, ITEMS_BOTTOM)
ee.ui.control("DS Title", with({ based_on = "D Diplomacy Title label", form = WINDOW, group = 0, font_table_index = F_TITLE,
                                 scale_to_control = 0, text_alignment = 0, string_table_begin = "ds_diplomacy" },
                               box(L0, TOP, L1, TOP + 44)))
-- the wheel's sliders: never shown, the art's wheel moves them (ee.ui.control's art wheel), their value the scroll
for _, name in ipairs({ "DS Rows Wheel", "DS Chat Wheel" }) do
    ee.ui.control(name, with({ based_on = "GS Music Volume Slider", form = WINDOW, group = 1, string_table_id = 0,
                               is_visible = 0 }, box(L0, BOTTOM - 2, L0 + 2, BOTTOM)))
end

-- the controls: copies of the game's diplomacy screen's buttons (his ds_button: a bevel, white text, the focus
-- colour), group 1
local function button(name, key, font, x0, y0, x1, y1, color)
    ee.ui.control(name, with(with(with({ based_on = "D OK Button", form = WINDOW, group = 1, font_table_index = font,
                                         scale_to_control = 0, string_table_begin = key or 0,
                                         string_table_id = 0, border_thickness = BEVEL }, FOCUS),
                                   color and rgb255(color) or {}),
                              box(x0, y0, x1, y1)))
end
-- an edit box: a copy of the civilization builder's name field (his ds_edit: its background 0.4)
local function edit(name, chars, x0, y0, x1, y1)
    ee.ui.control(name, with({ based_on = "CB New Civ: Name Text Field", form = WINDOW, group = 1, font_table_index = F_BODY,
                               scale_to_control = 0, max_chars = chars, background_opacity = 0.4,
                               string_table_begin = 0, string_table_id = 0 }, box(x0, y0, x1, y1)))
end

button("DS Close", "ds_close", F_BTN, R0, BOTTOM - BTN_H, R1, BOTTOM)

-- the conversation's controls from the bottom up (his ds_mid_layout): the line to write in and Send; Propose, What
-- would it take?, Clear; the status line; your offer's lines (slot s the s-th from the bottom); the card's buttons,
-- one row of them for each count of your offer's lines (the card sits over them)
local MW = M1 - M0
local Y_SEND = BOTTOM - BTN_H
edit("DS Input", 255, M0, Y_SEND, M1 - (SEND_W + 10), BOTTOM)
button("DS Send", "ds_send", F_BTN, M1 - SEND_W, Y_SEND, M1, BOTTOM)
local Y_BUTTONS = Y_SEND - 10
button("DS Propose", "ds_propose", F_BTN, M0, Y_BUTTONS - BTN_H, M0 + MW * 0.30 - 8, Y_BUTTONS)
button("DS Ask", "ds_ask", F_BTN, M0 + MW * 0.30, Y_BUTTONS - BTN_H, M0 + MW * 0.76 - 8, Y_BUTTONS)
button("DS Clear", "ds_clear", F_BTN, M0 + MW * 0.76, Y_BUTTONS - BTN_H, M1, Y_BUTTONS)
local Y_STATUS = Y_BUTTONS - BTN_H - 4          -- the status line's bottom
local Y_LINES = Y_STATUS - 24 - 2               -- under the offer's last line
-- a slot's place: its top
local function slot_top(s) return Y_LINES - BTN_STEP * s end
local DL = M1 - 30
local ML = DL - (6 + 74)
local AL = ML - (6 + 70)
local RL = AL - (6 + 84)
for s = 1, ITEMS do
    local t = slot_top(s)
    button("DS Del " .. s, nil, F_BODY, DL, t, M1, t + BTN_H)
    button("DS Mode " .. s, nil, F_SMALL, ML, t, DL - 6, t + BTN_H)
    edit("DS Amount " .. s, 7, AL, t, ML - 6, t + BTN_H)
    button("DS Res " .. s, nil, F_SMALL, RL, t, AL - 6, t + BTN_H)
end
-- the card over your offer's n lines: its head's top at (offer's) - its height; its buttons 8 over its bottom
local function offer_top(n) return Y_LINES - BTN_STEP * n end                 -- his oy
local function card_bottom(n) return offer_top(n) - (28 + 8) end             -- his y under the card
local CARD_BW = (MW - 20 - 2 * 8) / 3
for n = 0, ITEMS do
    local bt = card_bottom(n) - 8 - BTN_H
    for k, name in ipairs({ "Accept", "Reject", "Counter" }) do
        local x = M0 + 10 + (CARD_BW + 8) * (k - 1)
        button("DS " .. name .. " " .. n, "ds_" .. name:lower(), F_BTN, x, bt, x + CARD_BW, bt + BTN_H)
    end
end

-- the items (his ds_place_items at its rows: no column of them is longer than the column, so no bar): resources given
-- and asked for, the whole width; peace and an alliance side by side; vassalage; over the wars who declares them and
-- "War on:"; the wars two a row. Each a white button and a grey one (an item that can't be given now), the one shown
-- as it is; Declare war in red over Close
local IX0, IX1 = R0 + PAD, R1 - PAD
local HALF = (IX1 - IX0 - 6) / 2
local PAL = 18   -- 5 and a war on each of up to 13 others
local SLOT = {}  -- the items' places: {x0, y, x1}
do
    local y, col, wars = TOP + PAD, 0, 0
    local full = { true, true, false, false, true }
    for i = 1, PAL do
        local whole = full[i] or false
        if i == 6 then
            if col == 1 then y, col = y + BTN_STEP, 0 end
            y = y + 8
            SLOT.who = y
            y = y + 28 + BTN_STEP + 4 + 28
        end
        if whole and col == 1 then y, col = y + BTN_STEP, 0 end
        local x0 = IX0 + (HALF + 6) * col
        SLOT[i] = { x0, y, whole and IX1 or x0 + HALF }
        if whole then y = y + BTN_STEP
        else
            col = 1 - col
            if col == 0 then y = y + BTN_STEP end
        end
    end
    SLOT.givers = SLOT.who + 28
    SLOT.war = SLOT.givers + BTN_STEP + 4
end
for i = 1, PAL do
    local p = SLOT[i]
    button("DS Item " .. i, nil, F_BODY, p[1], p[2], p[3], p[2] + BTN_H)
    button("DS Item Grey " .. i, nil, F_BODY, p[1], p[2], p[3], p[2] + BTN_H, { 0.45, 0.45, 0.45 })
end
for k = 1, 2 do
    local x0 = IX0 + (HALF + 6) * (k - 1)
    button("DS Giver On " .. k, nil, F_HEAD, x0, SLOT.givers, x0 + HALF, SLOT.givers + BTN_H)
    button("DS Giver Off " .. k, nil, F_BODY, x0, SLOT.givers, x0 + HALF, SLOT.givers + BTN_H, { GREY, GREY, GREY })
end
button("DS Declare", "ds_declare_war", F_BTN, R0, BOTTOM - (BTN_H + 10 + BTN_H), R1, BOTTOM - (BTN_H + 10),
       { 1, 0.4, 0.35 })

-- ---- the Diplomacy button: with the key on, its event (the game's screen) taken out and this screen's in its place
if SCREEN then
    control_event "SRM Main Game Diplomacy":remove()
    ee.ui.on("SRMDiplomacy(alliances)*", "click", function()
        if ee.ui.player() then ee.ui.open(WINDOW) end
    end)
end

-- ---- THE SCREEN'S STATE, this PC's alone
local S = { me = 0, teams = false, sim = true, players = {}, order = {}, rel = {}, op = {}, head = {}, self = {},
            card = {}, why = {}, declare = {} }
local talk = {}                   -- [j]: the talk with j, {sys, text} oldest first (64 at most, his TALK_LINES)
local draft, status = {}, {}      -- [j]: the treaty written for j ({kind, by, res, third, amount} ...), its status line
local shown_amount = {}           -- [slot]: the amount last written into its box (nil: to be written)
local UI = { open = false, sel = 0, giver_them = false, armed = nil, clock = 0, rows_pos = 0, chat_pos = 0,
             chat_room = 0, chat_back = true, lh = {}, rows_shown = 1, chat_shown = 1 }

local function K(key, ...) return ee.ui.format(key, ...) end
local function tribute(kind) return kind == TI_TRIBUTE or kind == TI_TRIBUTE_MIN end
local function name_of(j) local p = S.players[j] return p and p.name or "?" end
local function is_ai(j) local p = S.players[j] return p and p.ai or false end
local function self_view() return UI.sel == 0 or UI.sel == S.me end

-- a text cut to width with "..." in an art control's font (his ds_fit)
local function fit(control, text, width)
    local w = ee.ui.measure(control, text)
    if not w or w <= width then return text end
    local lines = ee.ui.wrap(control, text, width, 1)
    return lines and lines[1] or text
end

-- ---- THE TEXTS of the native module (diplomacy_glue.h)
local function split(line)
    local f = {}
    for field in (line .. "\t"):gmatch("([^\t]*)\t") do f[#f + 1] = field end
    return f
end
local function read_state(text)
    local s = { me = 0, teams = false, sim = true, players = {}, order = {}, rel = {}, op = {}, head = {}, self = {},
                card = {}, why = {}, declare = {} }
    for line in text:gmatch("[^\n]+") do
        local f = split(line)
        local kind, j = f[1], tonumber(f[2])
        if kind == "g" then
            s.me, s.teams, s.sim = j, f[3] == "1", f[4] == "1"
        elseif kind == "p" then
            s.players[j] = { out = f[3] == "1", color = { tonumber(f[4]), tonumber(f[5]), tonumber(f[6]) },
                             ai = f[7] == "1", vassal = f[8] == "1", lord = tonumber(f[9]),
                             incoming = tonumber(f[10]), name = f[11] or "", civ = f[12] or "" }
            s.order[#s.order + 1] = j
        elseif kind == "r" then
            local r = {}
            for k = 0, 15 do r[k] = tonumber(f[3]:sub(k + 1, k + 1)) end
            s.rel[j] = r
        elseif kind == "o" then
            local o, k = {}, 0
            for v in f[3]:gmatch("[^,]+") do o[k], k = tonumber(v), k + 1 end
            s.op[j] = o
        elseif kind == "h" then
            s.head[j] = f[3]
        elseif kind == "s" then
            s.self[#s.self + 1] = f[2]
        elseif kind == "c" then
            s.card[j] = { kind = tonumber(f[3]), head = f[4], items = {}, lines = {} }
        elseif kind == "ci" and s.card[j] then
            local it = {}
            for v in f[3]:gmatch("[^,]+") do it[#it + 1] = tonumber(v) end
            s.card[j].items[#s.card[j].items + 1] = it
            s.card[j].lines[#s.card[j].lines + 1] = f[4]
        elseif kind == "w" then
            s.why[j] = s.why[j] or {}
            s.why[j][f[3]] = f[4]
        elseif kind == "d" then
            s.declare[j] = true
        end
    end
    return s
end

-- ---- YOUR OFFER (his ds_tr_*): an item added to the treaty with j - a tribute of the same giver grows, peace and an
-- alliance once whoever gives them -> a key why not, nil done
local function tr_add(j, by, kind, res, third, amount)
    if j < 1 or j > 15 then return "ds_tr_r_player" end
    local d = draft[j]
    if tribute(kind) and (amount <= 0 or amount > 1000000) then return "ds_tr_r_amount" end
    if kind == TI_VASSAL and not is_ai(by) then return "ds_tr_r_vassal" end
    if not tribute(kind) then amount = 0 end
    if (tribute(kind) and (res < 2 or res > 6)) or (not tribute(kind) and res ~= 0) then return "ds_tr_r_amount" end
    for _, it in ipairs(d) do
        if it[1] == kind and it[3] == res and it[4] == third then
            if kind == TI_PEACE or kind == TI_ALLIANCE then return nil end
            if it[2] == by then
                if tribute(kind) then it[5] = it[5] + amount end
                return nil
            end
        end
    end
    if #d >= ITEMS then return "ds_tr_full" end
    d[#d + 1] = { kind, by, res, third, amount }
    return nil
end
-- the amounts typed into the tributes' boxes taken in (one not a number: as it was)
local function amounts_read(j)
    local d = draft[j]
    if not d then return end
    for i, it in ipairs(d) do
        local s = #d - i + 1
        if tribute(it[1]) then
            local v = math.tointeger(tonumber(ee.ui.value("DS Amount " .. s) or ""))
            -- (a box not written since the lines moved holds another line's amount: not read)
            if v and v > 0 and shown_amount[s] ~= nil and v ~= shown_amount[s] then
                it[5] = math.min(v, 1000000)
                shown_amount[s] = v
            end
        end
    end
end
local function res_used(d, by, res, skip)
    for k, it in ipairs(d) do
        if k ~= skip and tribute(it[1]) and it[2] == by and it[3] == res then return true end
    end
    return false
end
local function pack(items)
    local t = {}
    for _, it in ipairs(items) do t[#t + 1] = ("%d,%d,%d,%d,%d"):format(it[1], it[2], it[3], it[4], it[5]) end
    return table.concat(t, ";")
end
-- a treaty to the game (the command): false when it could not go (his treaties off, the game dropped it)
local function send(op, j, items)
    return S.sim and ee.ui.send("ds_treaty", op, j, pack(items)) or false
end

-- ---- THE ITEMS for j: the five, then a war on each other player in the game (his ds_pal_items)
local function pal_items(j)
    local list = { { TI_TRIBUTE, 0, "give", "ds_give_res" }, { TI_TRIBUTE, 1, "ask", "ds_ask_res" },
                   { TI_PEACE, 0, "peace", "ds_ti_peace" }, { TI_ALLIANCE, 0, "alliance", "ds_ti_alliance" },
                   { TI_VASSAL, 1, "vassal", "ds_ti_vassal" } }
    for _, k in ipairs(S.order) do
        local p = S.players[k]
        if not p.out and k ~= S.me and k ~= j and #list < PAL then list[#list + 1] = { TI_WAR, 2, k } end
    end
    return list
end
local function pal_by(j, item)
    return item[2] == 0 and S.me or item[2] == 1 and j or (UI.giver_them and j or S.me)
end
-- why item can't be given now (his ds_pal_why: the module's treaty_check of it alone), nil it can. Peace: not here
local function pal_why(j, item)
    if item[1] == TI_PEACE then return K("ds_tr_r_no_neutral") end
    local why = S.why[j] or {}
    if item[1] == TI_WAR then return why[("war%d_%s"):format(item[3], UI.giver_them and "t" or "m")] end
    return why[item[3]]
end

-- ---- DRAWING. A frame (his ds_frame's look): a dark field, the game's light border
local WHITE = "ds_white"
local LIGHT = { 0.75, 0.75, 0.75 }
local function rect(L, x0, y0, x1, y1, color, opacity)
    L[#L + 1] = { texture = WHITE, rect = { 0, 0, 4, 4 }, at = { x0, y0 }, size = { x1 - x0, y1 - y0 }, color = color,
                  opacity = opacity }
end
local function frame(L, x0, y0, x1, y1, fill, border)
    if fill and fill > 0 then rect(L, x0, y0, x1, y1, { 0, 0, 0 }, fill) end
    if border then
        rect(L, x0, y0, x1, y0 + BEVEL, LIGHT, 1)
        rect(L, x0, y1 - BEVEL, x1, y1, LIGHT, 1)
        rect(L, x0, y0, x0 + BEVEL, y1, LIGHT, 1)
        rect(L, x1 - BEVEL, y0, x1, y1, LIGHT, 1)
    end
end
local function text(L, s, x, y, color) L[#L + 1] = { text = s, at = { x, y }, color = color or { 1, 1, 1 } } end
-- a text in a box's height, as his labels have it, in the line height of the art control's font (none: DS Mid's)
local function text_in(L, s, x, y0, y1, color, control)
    text(L, s, x, y0 + (y1 - y0 - (UI.lh[control or "DS Mid"] or 18)) / 2, color)
end
-- a scroll bar (his ds_pane_bar: the game's pictures - the arrows, the ball - on a dark track) at x, top .. bottom,
-- first of room; its areas name "<pane> up", "<pane> down", "<pane> before", "<pane> after"
local function bar(L, pane, x, top, bottom, first, room)
    local b, tt, tb = BAR_W, top + BAR_W, bottom - BAR_W
    if room <= 0 or tb - tt < b then return end
    local ball = tt + (tb - tt - b) * first / room
    rect(L, x, tt, x + b, tb, { 0, 0, 0 }, 0.6)
    L[#L + 1] = { texture = "textures\\UIControls", rect = { 40, 20, 60, 40 }, at = { x, top }, size = { b, b } }
    L[#L + 1] = { texture = "textures\\UIControls", rect = { 100, 20, 120, 40 }, at = { x, tb }, size = { b, b } }
    L[#L + 1] = { texture = "textures\\UIControls", rect = { 80, 40, 100, 60 }, at = { x, ball }, size = { b, b } }
    L[#L + 1] = { area = pane .. " up", at = { x, top }, size = { b, b } }
    L[#L + 1] = { area = pane .. " down", at = { x, tb }, size = { b, b } }
    L[#L + 1] = { area = pane .. " before", at = { x, tt }, size = { b, ball - tt } }
    L[#L + 1] = { area = pane .. " after", at = { x, ball + b }, size = { b, tb - ball - b } }
end
local function rel_rgb(rel)
    return rel == REL_ENEMY and { 1, 0.3, 0.3 } or rel == REL_ALLIED and { 0.3, 0.85, 0.3 } or { 0.65, 0.65, 0.65 }
end

-- THE PLAYERS (his ds_place_rows, ds_rows_fill): a row each, you too - the dot the selected player's relation towards
-- it, the name in its colour, the selected AI's opinion of it (you selected: each AI's of you); scrolled when they
-- don't fit
local function draw_rows()
    local W, H = L1 - L0, ROWS_BOTTOM - ROWS_TOP
    local L = {}
    frame(L, 0, 0, W, H, 0.35, true)
    local n, x0, x1 = #S.order, PAD, W - PAD
    local shown = math.floor((H - 2 * PAD + 2) / ROW_H)
    UI.rows_shown = shown
    local room = n - shown
    if room > 0 then x1 = x1 - (BAR_W + 4) end
    UI.rows_pos = math.max(0, math.min(UI.rows_pos, math.max(room, 0)))
    ee.ui.range("DS Rows Wheel", 0, math.max(room, 0), UI.rows_pos, 2)
    local s = UI.sel
    for i, j in ipairs(S.order) do
        local row = i - 1 - UI.rows_pos
        if row >= 0 and row < shown then
            local p, y = S.players[j], PAD + ROW_H * row
            frame(L, x0, y, x1, y + ROW_H - 2, 0.4, j == s)
            local rel = s ~= 0 and j ~= s and not p.out and S.rel[s] and S.rel[s][j]
            if rel then text_in(L, "\u{2022}", x0 + 4, y + 2, y + ROW_H - 2, rel_rgb(rel), "DS Rows") end
            local label = p.name .. (j == S.me and " (" .. K("ds_you") .. ")" or "")
                          .. (p.vassal and " (" .. K("ds_mark_vassal") .. ")" or "") .. (p.incoming > 0 and " *" or "")
            text_in(L, fit("DS Rows", label, (x1 - 46) - (x0 + 22)), x0 + 22, y + 2, y + ROW_H - 2, p.color, "DS Rows")
            local o
            if not p.out and s == S.me and j ~= S.me and p.ai and S.op[j] then o = S.op[j][S.me]
            elseif not p.out and s ~= S.me and j ~= s and is_ai(s) and S.op[s] then o = S.op[s][j] end
            if o then
                local t = ("%+d"):format(o)
                text_in(L, t, x1 - 2 - (ee.ui.measure("DS Rows", t) or 0), y + 2, y + ROW_H - 2, nil, "DS Rows")
            end
            L[#L + 1] = { area = "p" .. j, at = { x0, y }, size = { x1 - x0, ROW_H - 2 } }
        end
    end
    bar(L, "rows", x1 + 4, PAD, H - PAD, UI.rows_pos, room)
    ee.ui.art("DS Rows", L)
end
local function draw_legend()
    local L = {}
    local rels = { { "ds_allied", REL_ALLIED }, { "ds_neutral", REL_NEUTRAL }, { "ds_at_war", REL_ENEMY } }
    for i, r in ipairs(rels) do text(L, "\u{2022} " .. K(r[1]), 4, 22 * (i - 1), rel_rgb(r[2])) end
    text(L, "(" .. K("ds_mark_vassal") .. ") " .. K("ds_vassal"), 4, 22 * 3)
    ee.ui.art("DS Legend", L)
end

-- THE CONVERSATION (his ds_mid_layout, ds_tr_fill, ds_in_fill, ds_chat_fill, ds_self_fill), placed from the bottom
-- up: what it holds decides where the card, your offer's title and the timeline's frame go
local function card_of(j) return not self_view() and S.card[j] or nil end
local function timeline_lines(j, width)
    local all = {}   -- bottom up: {text, grey}
    if j == 0 then return all, true end
    if j == S.me then
        local top = {}
        for _, line in ipairs(S.self) do
            for _, part in ipairs(ee.ui.wrap("DS Mid", line, width, 4) or { line }) do top[#top + 1] = part end
        end
        return top, false
    end
    local log = talk[j] or {}
    for e = #log, 1, -1 do
        local parts = ee.ui.wrap("DS Mid", log[e][2], width, 8) or { log[e][2] }
        for k = #parts, 1, -1 do all[#all + 1] = { parts[k], log[e][1] } end
    end
    if #log == 0 then all[1] = { K("ds_talk_empty"), true } end
    return all, true
end
local function draw_mid()
    local j, me = UI.sel, S.me
    local self = self_view()
    local d = draft[j] or {}
    local n = self and 0 or #d
    local card = card_of(j)
    local L, H = {}, {}
    local x1 = MW
    local function y(v) return v - TOP end     -- the design's y in the art's
    -- the header's line
    text_in(L, fit("DS Mid", S.head[j] or "", MW), 0, 36, 60)
    local bottom = BOTTOM
    if not self then
        -- your offer's lines (slot s the s-th from the bottom), its title, the status line
        for i, it in ipairs(d) do
            local s = n - i + 1
            local t = slot_top(s)
            local by = it[2] == me and K("ds_you") or name_of(it[2])
            local line, right
            if tribute(it[1]) then line, right = by .. ":", RL - 6
            elseif it[1] == TI_PEACE then line, right = K("ds_ti_peace"), DL - 6
            elseif it[1] == TI_ALLIANCE then line, right = K("ds_ti_alliance"), DL - 6
            elseif it[1] == TI_WAR then line, right = by .. ": " .. K("ds_ti_war_on") .. " " .. name_of(it[4]), DL - 6
            else line, right = by .. ": " .. K("ds_ti_vassal"), DL - 6 end
            text_in(L, fit("DS Mid", line, right - (M0 + 12)), 12, y(t), y(t + BTN_H))
        end
        local st = status[j] and status[j] ~= "" and status[j] or n == 0 and K("ds_tr_hint") or ""
        text_in(L, fit("DS Mid", st, MW - 12), 12, y(Y_STATUS - 24), y(Y_STATUS), { GREY, GREY, GREY })
        local oy = offer_top(n)
        text_in(H, K("ds_your_offer"), 0, y(oy - 28), y(oy - 2), nil, "DS Mid Head")
        bottom = card_bottom(n)
        if card then
            local c = #card.lines
            local ch = 8 + 26 + 6 + 8 + BTN_H + 24 * c
            local ct = bottom - ch
            frame(L, 0, y(ct), x1, y(bottom), 0.4, true)
            text_in(H, fit("DS Mid Head", card.head, MW - 20), 10, y(ct + 8), y(ct + 34), nil, "DS Mid Head")
            for i, line in ipairs(card.lines) do
                local t = ct + 34 + 24 * (i - 1)
                text_in(L, fit("DS Mid", line, MW - 34), 24, y(t), y(t + 24))
            end
            bottom = ct - 6
        end
    end
    -- the timeline in its frame, the newest line at the bottom (you: your relations from the top)
    local ft = TOP + 64
    frame(L, 0, y(ft), x1, y(bottom), 0.35, true)
    local tt, lb = ft + PAD, bottom - PAD
    local width = MW - 2 * PAD - (BAR_W + 4)
    local count = math.max(0, math.floor((lb - tt) / CHAT_LH))
    UI.chat_shown = count
    local lines, back = timeline_lines(j, width)
    local total = #lines
    local room = total - count
    UI.chat_pos = math.max(0, math.min(UI.chat_pos, math.max(room, 0)))
    UI.chat_room, UI.chat_back = math.max(room, 0), back
    for i = 1, count do                      -- line i from the top
        local line, grey
        if back then
            local v = UI.chat_pos + count - i + 1   -- bottom up
            if lines[v] then line, grey = lines[v][1], lines[v][2] end
        else
            line = lines[UI.chat_pos + i]
        end
        if line then
            local t = lb - CHAT_LH * (count - i + 1)
            text_in(L, line, PAD, y(t), y(t + CHAT_LH), grey and { GREY, GREY, GREY } or nil)
        end
    end
    local first = back and math.max(room, 0) - UI.chat_pos or UI.chat_pos
    bar(L, "chat", MW - PAD - BAR_W, y(lb - CHAT_LH * count), y(lb), first, room)
    ee.ui.range("DS Chat Wheel", 0, math.max(room, 0), first, 3)
    ee.ui.art("DS Mid", L)
    ee.ui.art("DS Mid Head", H)
    local N = {}
    local p = S.players[j]
    if p then text_in(N, fit("DS Name", p.name, MW), 0, 0, 34, nil, "DS Name") end
    ee.ui.art("DS Name", N)
    -- the controls of the layout: yours and the card's shown as it holds them
    for _, c in ipairs({ "DS Input", "DS Send", "DS Propose", "DS Ask", "DS Clear" }) do ee.ui.show(c, not self) end
    for s = 1, ITEMS do
        local it = d[n - s + 1]
        local on = not self and it ~= nil
        local trib = on and tribute(it[1])
        ee.ui.show("DS Del " .. s, on)
        ee.ui.show("DS Mode " .. s, trib)
        ee.ui.show("DS Res " .. s, trib)
        ee.ui.show("DS Amount " .. s, trib)
        if on then
            ee.ui.text("DS Del " .. s, "ds_text", "x")
            if trib then
                ee.ui.text("DS Res " .. s, RES_KEY[it[3]] or "ds_res_gold")
                ee.ui.text("DS Mode " .. s, it[1] == TI_TRIBUTE and "ds_once" or "ds_per_minute")
                if shown_amount[s] ~= it[5] then
                    ee.ui.text("DS Amount " .. s, "ds_text", tostring(it[5]))
                    shown_amount[s] = it[5]
                end
            end
        end
    end
    for k = 0, ITEMS do
        local on = card ~= nil and k == n
        for _, name in ipairs({ "Accept", "Reject", "Counter" }) do ee.ui.show("DS " .. name .. " " .. k, on) end
    end
end

-- THE ITEMS (his ds_pal_fill): their texts, grey while they can't be given, who declares the wars, Declare war
local function draw_items()
    local j = UI.sel
    local self = self_view()
    local L, H = {}, {}
    local list = self and {} or pal_items(j)
    if not self then frame(L, 0, 0, R1 - R0, ITEMS_BOTTOM - TOP, 0.35, true) end
    for i = 1, PAL do
        local item = list[i]
        local grey = item and pal_why(j, item) ~= nil
        ee.ui.show("DS Item " .. i, item ~= nil and not grey)
        ee.ui.show("DS Item Grey " .. i, item ~= nil and grey)
        if item then
            local t = item[1] == TI_WAR and name_of(item[3]) or K(item[4])
            t = fit("DS Mid", t, SLOT[i][3] - SLOT[i][1] - 10)
            ee.ui.text(grey and "DS Item Grey " .. i or "DS Item " .. i, "ds_text", t)
        end
    end
    local wars = #list > 5
    for k = 1, 2 do
        local chosen = (k == 2) == UI.giver_them
        ee.ui.show("DS Giver On " .. k, wars and chosen)
        ee.ui.show("DS Giver Off " .. k, wars and not chosen)
        local t = k == 1 and K("ds_you") or fit(chosen and "DS Mid Head" or "DS Mid", name_of(j), HALF - 10)
        ee.ui.text(chosen and "DS Giver On " .. k or "DS Giver Off " .. k, "ds_text", t)
    end
    if wars then
        text_in(H, K("ds_war_who"), PAD, SLOT.who - TOP, SLOT.who - TOP + 24, nil, "DS Items Head")
        text_in(H, K("ds_ti_war_on") .. ":", PAD, SLOT.war - TOP, SLOT.war - TOP + 24, nil, "DS Items Head")
    end
    ee.ui.art("DS Items", L)
    ee.ui.art("DS Items Head", H)
    if UI.armed and UI.clock - UI.armed > ARM_MS then UI.armed = nil end
    local can = not self and S.declare[j] or false
    ee.ui.show("DS Declare", can)
    ee.ui.text("DS Declare", UI.armed and "ds_war_sure" or "ds_declare_war")
end

-- the screen from the state as it is (his ds_refresh): the selection kept while its player is in the game, else the
-- first other player
local function refresh()
    if not UI.open then return end
    if UI.sel ~= 0 and not S.players[UI.sel] then UI.sel = 0 end
    if UI.sel == 0 then
        for _, j in ipairs(S.order) do if j ~= S.me then UI.sel = j break end end
        if UI.sel == 0 and S.order[1] then UI.sel = S.order[1] end
    end
    if UI.sel ~= 0 then draft[UI.sel] = draft[UI.sel] or {} end
    for _, c in ipairs({ "DS Rows", "DS Mid", "DS Mid Head", "DS Name", "DS Items Head" }) do
        local _, h = ee.ui.measure(c, "Ag")
        UI.lh[c] = h or UI.lh[c]
    end
    amounts_read(UI.sel)
    draw_rows()
    draw_mid()
    draw_items()
end

-- ---- THE ACTIONS (his ds_on_button's)
local function set_status(j, s) if j >= 1 and j <= 15 then status[j] = s end end
-- a slot's item (the s-th line from the bottom of your offer)
local function slot_item(s)
    local d = draft[UI.sel]
    return d and d[#d - s + 1], d and #d - s + 1
end
local function relayout() shown_amount = {} end   -- (the lines moved: every box written anew)

local function on_del(s)
    local j = UI.sel
    amounts_read(j)
    local _, i = slot_item(s)
    if not i or i < 1 then return end
    table.remove(draft[j], i)
    status[j] = ""
    relayout()
    refresh()
end
local function on_mode(s)
    local it = slot_item(s)
    if not it or not tribute(it[1]) then return end
    amounts_read(UI.sel)
    it[1] = it[1] == TI_TRIBUTE and TI_TRIBUTE_MIN or TI_TRIBUTE
    refresh()
end
local function on_res(s)
    local it, i = slot_item(s)
    if not it or not tribute(it[1]) then return end
    amounts_read(UI.sel)
    for step = 1, 4 do
        local r = 2 + (it[3] - 2 + step) % 5
        if not res_used(draft[UI.sel], it[2], r, i) then it[3] = r break end
    end
    refresh()
end
-- whether items hold peace (the neutral stance OpenEE64 lacks: never proposed or accepted, see PEACE above)
local function has_peace(items)
    for _, it in ipairs(items) do if it[1] == TI_PEACE then return true end end
    return false
end
local function on_send_treaty(op)
    local j = UI.sel
    if j < 1 or j > 15 or j == S.me or S.me < 1 then return end
    amounts_read(j)
    local d = draft[j]
    if #d == 0 then status[j] = K("ds_tr_r_empty") refresh() return end
    if has_peace(d) then status[j] = K("ds_tr_r_no_neutral") refresh() return end
    local sent = send(op, j, d)
    status[j] = K(not sent and "ds_tr_not_sent" or op == TR_ASK and "ds_tr_asked" or "ds_tr_proposed")
    refresh()
end
local function on_answer(yes)
    local j = UI.sel
    local card = card_of(j)
    if not card or S.me < 1 then return end
    if yes and has_peace(card.items) then status[j] = K("ds_tr_r_no_neutral") refresh() return end
    local op, items
    if card.kind == 2 then op, items = yes and TR_OFFER_ACCEPT or TR_OFFER_REJECT, {}
    else op, items = yes and TR_ACCEPT or TR_REJECT, card.items end
    local sent = send(op, j, items)
    status[j] = K(not sent and "ds_tr_not_sent" or yes and "ds_tr_accepted" or "ds_tr_rejected")
    refresh()
end
local function on_counter()
    local j = UI.sel
    local card = card_of(j)
    if not card then return end
    draft[j] = {}
    local peace = false
    for _, it in ipairs(card.items) do
        if it[1] == TI_PEACE then peace = true
        elseif #draft[j] < ITEMS then draft[j][#draft[j] + 1] = { it[1], it[2], it[3], it[4], it[5] } end
    end
    status[j] = peace and K("ds_tr_r_no_neutral") or ""
    relayout()
    refresh()
end
local function on_item(i)
    local j = UI.sel
    if j < 1 or j > 15 or j == S.me then return end
    amounts_read(j)
    local item = pal_items(j)[i]
    if not item then return end
    local by, res = pal_by(j, item), 0
    if tribute(item[1]) then
        for _, r in ipairs({ 5, 2, 3, 4, 6 }) do
            if not res_used(draft[j], by, r) then res = r break end
        end
        if res == 0 then res = 5 end
    end
    local why = pal_why(j, item)
    if not why then
        local key = tr_add(j, by, item[1], res, item[1] == TI_WAR and item[3] or 0, tribute(item[1]) and 100 or 0)
        why = key and K(key)
    end
    status[j] = why or ""
    relayout()
    refresh()
end
local function on_declare()
    local j = UI.sel
    if not S.declare[j] then return end
    if not UI.armed or UI.clock - UI.armed > ARM_MS then
        UI.armed = UI.clock
        refresh()
        return
    end
    UI.armed = nil
    if not send(TR_WAR, j, {}) then status[j] = K("ds_tr_not_sent") end
    refresh()
end
-- the line written to the player selected alone (his ds_send_text), the box emptied
local function on_chat()
    local j = UI.sel
    local line = (ee.ui.value("DS Input") or ""):match("^%s*(.-)%s*$")
    ee.ui.text("DS Input", "ds_text", "")
    local p = S.players[j]
    if line == "" or not p or p.out or j == S.me then return end
    ee.ui.chat(j, line)
end
-- another player selected (his ds_on_row): the typed amounts kept, Declare war disarmed, the timeline at its newest
local function select_player(j)
    if j == UI.sel or not S.players[j] then return end
    amounts_read(UI.sel)
    UI.sel, UI.armed, UI.chat_pos = j, nil, 0
    relayout()
    refresh()
end
local function scroll(pane, steps)
    if pane == "rows" then UI.rows_pos = UI.rows_pos + steps
    elseif UI.chat_back then UI.chat_pos = UI.chat_pos - steps
    else UI.chat_pos = UI.chat_pos + steps end
    refresh()
end
local function bar_click(area)
    local pane, part = (area or ""):match("^(%a+) (%a+)$")
    if not pane then return false end
    local page = math.max(1, (pane == "rows" and UI.rows_shown or UI.chat_shown) - 1)   -- (his: the shown less one)
    scroll(pane, part == "up" and -1 or part == "down" and 1 or part == "before" and -page or page)
    return true
end

-- ---- the answers and the talk as they come (his ds_tr_answers, the talk's lines), the state twice a second
ee.ui.on_text(function(key, body)
    if key == "ds_state" then
        S = read_state(body)
        refresh()
    elseif key == "ds_game" then   -- a new game: the treaties written are gone
        draft, status, talk, shown_amount = {}, {}, {}, {}
        UI.sel, UI.armed, UI.chat_pos, UI.rows_pos = 0, nil, 0, 0
    elseif key == "ds_talk_reset" then
        talk[tonumber(body)] = {}
    elseif key == "ds_talk" then
        local j, grey, line = body:match("^(%d+)\t(%d)\t(.*)$")
        j = tonumber(j)
        if not j then return end
        talk[j] = talk[j] or {}
        table.insert(talk[j], { grey == "1", line })
        if #talk[j] > 64 then table.remove(talk[j], 1) end
        -- (a line comes while you read older ones: your place moves up with it)
        if UI.open and j == UI.sel and UI.chat_pos > 0 then
            UI.chat_pos = UI.chat_pos + #(ee.ui.wrap("DS Mid", line, MW - 2 * PAD - (BAR_W + 4), 8) or { line })
        end
        if UI.open and j == UI.sel then refresh() end
    elseif key == "ds_answer" then
        local f = split(body)
        local j, ask, accepted, price, res, line = tonumber(f[1]), f[2] == "1", f[3] == "1", tonumber(f[4]),
                                                  tonumber(f[5]), f[6] or ""
        if not j or j < 1 or j > 15 then return end
        draft[j] = draft[j] or {}
        if not ask then
            status[j] = line
            if accepted then draft[j] = {} relayout() end
        elseif price and price > 0 and not tr_add(j, S.me, TI_TRIBUTE, res, 0, price) then
            status[j] = line .. " " .. K("ds_tr_added")
            relayout()
        else
            status[j] = line
        end
        refresh()
    end
end)

ee.ui.on(WINDOW, "open", function()
    ee.ui.group(WINDOW, 1, true)
    UI.open = true
    relayout()
    draw_legend()
    refresh()
end)
ee.ui.on(WINDOW, "close", function() UI.open = false end)
ee.ui.on(WINDOW, "escape", function() ee.ui.close(WINDOW) end)
ee.ui.on(WINDOW, "timer", function(_, _, ms)
    UI.clock = UI.clock + (ms or 0)
    if UI.armed and UI.clock - UI.armed > ARM_MS then refresh() end
end)
ee.ui.on("DS Close", "click", function() ee.ui.close(WINDOW) end)
ee.ui.on("DS Rows", "click", function(_, _, area)
    if bar_click(area) then return end
    local j = tonumber((area or ""):match("^p(%d+)$"))
    if j then select_player(j) end
end)
ee.ui.on("DS Mid", "click", function(_, _, area) bar_click(area) end)
ee.ui.on("DS Rows Wheel", "changed", function(_, _, value) UI.rows_pos = value refresh() end)
ee.ui.on("DS Chat Wheel", "changed", function(_, _, value)
    UI.chat_pos = UI.chat_back and UI.chat_room - value or value
    refresh()
end)
ee.ui.on("DS Send", "click", on_chat)
ee.ui.on("DS Input", "enter", on_chat)
ee.ui.on("DS Propose", "click", function() on_send_treaty(TR_PROPOSE) end)
ee.ui.on("DS Ask", "click", function() on_send_treaty(TR_ASK) end)
ee.ui.on("DS Clear", "click", function()
    if UI.sel >= 1 and UI.sel <= 15 then draft[UI.sel], status[UI.sel] = {}, "" relayout() refresh() end
end)
ee.ui.on("DS Declare", "click", on_declare)
for s = 1, ITEMS do
    ee.ui.on("DS Del " .. s, "click", function() on_del(s) end)
    ee.ui.on("DS Mode " .. s, "click", function() on_mode(s) end)
    ee.ui.on("DS Res " .. s, "click", function() on_res(s) end)
end
for n = 0, ITEMS do
    ee.ui.on("DS Accept " .. n, "click", function() on_answer(true) end)
    ee.ui.on("DS Reject " .. n, "click", function() on_answer(false) end)
    ee.ui.on("DS Counter " .. n, "click", on_counter)
end
for i = 1, PAL do
    ee.ui.on("DS Item " .. i, "click", function() on_item(i) end)
    ee.ui.on("DS Item Grey " .. i, "click", function() on_item(i) end)
end
for k = 1, 2 do
    local function choose() UI.giver_them = k == 2 refresh() end
    ee.ui.on("DS Giver On " .. k, "click", choose)
    ee.ui.on("DS Giver Off " .. k, "click", choose)
end
