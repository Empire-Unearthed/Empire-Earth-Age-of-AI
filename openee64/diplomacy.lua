-- Age of AI: THE DIPLOMACY SCREEN OF THE MOD'S OWN on OpenEE64 - his dll/screens/diplomacy.c, the same screen on
-- ee.ui ([general] diplomacy_screen: the top bar's Diplomacy button opens it in place of the game's; off by default,
-- the game's then, as his key has it). His is a form made in code on the UI's thread, which OpenEE64 has no way to
-- make; here a form of the database's, a copy of the game's diplomacy screen, its controls copies of the game's own
-- (its title, its buttons, the chat's edit box) and art controls for what his screen placed anew as it changed (the
-- players' rows, the timeline with the card and your offer's lines in it, the head, the frames). Three columns on one
-- grid as his: the players, the conversation with the one selected (its talk, a proposal of its to you, your offer),
-- the items to put into the offer; across them a head, the frames from one top to one bottom, under them two rows of
-- a button's height. His layout's numbers in the design's pixels (1024 x 768, his DS_* and his place functions'),
-- where his columns are at a 4:3 window.
--
-- WHAT IS GAME STATE AND WHAT IS NOT (lockstep): the treaties - a proposal (a gift, a declaration, a threat as well),
-- "what would it take", an answer - go out as the command ds_treaty (ee.ui.send), which every PC runs in a tick for
-- the player who sent it; its handler (below, the simulation's) writes them into the player's mailbox, saved
-- properties the native module declared, and the module hands them to his treaty.c at the tick's end
-- (openee64/diplomacy_glue.h), as his own message did. Everything else here is this PC's alone and never reaches a
-- simulation handler: the texts the module gives (ee.ui.on_text: the state, the talk, the answers - his words and the
-- players' names as this PC shows them), the offers written, the widths measured. A chat line goes out as the game's
-- own (ee.ui.chat). What his screen asked treaty_check about an item or a line (grey, the next on whom, the next
-- percent, the giver switched) the module answers in the state's w records: an item alone by you or by the player
-- selected; the whole treaty is checked by treaty_check in the game, whose answer comes back.
--
-- PEACE AND AN ALLIANCE LEFT: both are the neutral stance (game/neutral.c), whose hooks of the game are not on OpenEE64
-- yet (the state's g says so) - their items stay grey with that reason, never sent: an offer or a proposal holding
-- them is not proposed or accepted (Counter leaves them out), and the module drops a treaty that would be (his
-- relation_set would drop the stance and carry out the rest of the treaty).

local SCREEN = ee.setting("diplomacy_screen")

-- ---- the mailbox's command (every PC, the simulation's): a treaty of the sending player's into its first free
-- slot - op (his TR_*), to and its items in two texts (the first 20, the rest: a text is 255 bytes at most), each item
-- 9 hex digits: kind, by, res, third one each, the amount five (diplomacy_glue.h reads them at the tick's end). Always
-- made, whatever this PC's key: a command is the game's. A malformed one dropped whole; more than its slots in one
-- tick: dropped, logged
local SLOTS, ITEMS, HALF_ITEMS = 4, 40, 20
local KINDS = { [1] = true, [3] = true, [4] = true, [5] = true, [6] = true, [7] = true, [8] = true }
local function unpack_items(text, list)
    if type(text) ~= "string" or #text % 9 ~= 0 or #text > 9 * HALF_ITEMS then return false end
    for at = 1, #text, 9 do
        local k, b, r, t, a = text:sub(at, at + 8):match("^(%x)(%x)(%x)(%x)(%x%x%x%x%x)$")
        if not k then return false end
        local kind, amount = tonumber(k, 16), tonumber(a, 16)
        local it = { kind, tonumber(b, 16), tonumber(r, 16), tonumber(t, 16), amount }
        -- (a tribute 1 .. 1000000, a share 0 .. 75 in its steps, the rest none)
        local ok = KINDS[kind] and it[3] <= 6
            and (kind == 1 and amount >= 1 and amount <= 1000000
                 or kind == 8 and amount <= 75 and amount % 25 == 0 or kind ~= 1 and kind ~= 8 and amount == 0)
        if not ok or #list >= ITEMS then return false end
        list[#list + 1] = it
    end
    return true
end
ee.command("ds_treaty", function(player, op, to, first, second)
    if math.type(op) ~= "integer" or op < 0 or op > 5 or math.type(to) ~= "integer" or to < 1 or to > 15
        or player < 1 or player > 15 then
        return
    end
    local list = {}
    if not unpack_items(first, list) or not unpack_items(second, list) then return end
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
local BTN_STEP, ROW_H = BTN_H + 4, BTN_H + 2
local CHAT_LH, BAR_W, PAD = 24, 20, 6
local HEAD_H, VGAP = 112, 10
local BEVEL = 2
local GREY, BACKDROP, ARM_MS = 0.6, 0.72, 4000
local TI_TRIBUTE, TI_PEACE, TI_ALLIANCE, TI_WAR, TI_VASSAL, TI_LEAVE, TI_SHARE = 1, 3, 4, 5, 6, 7, 8
local TK_PROPOSAL, TK_GIFT, TK_DECLARATION, TK_THREAT = 0, 1, 2, 3
local TR_PROPOSE, TR_ASK, TR_ACCEPT, TR_REJECT, TR_OFFER_ACCEPT, TR_OFFER_REJECT = 0, 1, 2, 3, 4, 5
local REL_ALLIED, REL_ENEMY, REL_NEUTRAL = 0, 1, 2
local SHARE_STEP, SHARE_MAX = 25, 75
local RES_KEY = { [2] = "ds_res_food", [3] = "ds_res_wood", [4] = "ds_res_stone", [5] = "ds_res_gold", [6] = "ds_res_iron" }

-- his grid (ds_columns at a 1024 x 768 window): the players l0..l1, the conversation m0..m1, the items r0..r1;
-- top..bottom; the frames ft..fb, the two rows under them from row1 and row2
local L0 = DS_LEFT * DESIGN_W + MARGIN
local R1 = DS_RIGHT * DESIGN_W - MARGIN
local INNER = R1 - L0
local LW = math.max(180, math.min(250, INNER * 0.24))
local RW = math.max(170, math.min(230, INNER * 0.22))
local L1, R0 = L0 + LW, R1 - RW
local M0, M1 = L1 + GAP, R0 - GAP
local MW = M1 - M0
local TOP, BOTTOM = DS_TOP * DESIGN_H + MARGIN, DS_BOTTOM * DESIGN_H - MARGIN
local FT = TOP + HEAD_H
local ROW2 = BOTTOM - BTN_H
local ROW1 = ROW2 - (VGAP + BTN_H)
local FB = ROW1 - VGAP

-- the game's fonts nearest his sizes at 768 (the table's sizes are points; his pixels x 0.75 + 1): Tahoma 14 his body,
-- items and buttons (18: "the butttons use the same font as the text and names"), Tahoma 12 his small (16), Times New
-- Roman 16 bold his heads (18), Times New Roman 24 bold his names (26) and the title (his: the name's font and place)
local F_BODY, F_SMALL, F_HEAD, F_NAME = 27, 26, 46, 18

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
local function scaled(c, k) return { c[1] * k, c[2] * k, c[3] * k } end
-- his k_ds_focus: a button's text under the mouse
local FOCUS = { focused_line_red = 255, focused_line_green = 217, focused_line_blue = 115 }

-- the colours (his ds_rel_rgb, ds_res_rgb, ds_lift): a relation's; a resource's - the minimap's, a too dark one scaled
-- until its strongest part is DS_DARK_MIN, then one the eye still sees dark mixed with white up to DS_LUMA_MIN
local WHITE_RGB, BLACK = { 1, 1, 1 }, { 0, 0, 0 }
local function rel_rgb(rel)
    return rel == REL_ENEMY and { 1, 0.3, 0.3 } or rel == REL_ALLIED and { 0.3, 0.85, 0.3 } or { 0.65, 0.65, 0.65 }
end
local DARK_MIN, LUMA_MIN = 0.6, 0.3
local function readable(c)
    local v = math.max(c[1], c[2], c[3])
    local o = { c[1], c[2], c[3] }
    if v < DARK_MIN then
        for k = 1, 3 do o[k] = v < 0.01 and DARK_MIN or c[k] * DARK_MIN / v end
    end
    local l = 0.299 * o[1] + 0.587 * o[2] + 0.114 * o[3]
    if l < LUMA_MIN then
        local t = (LUMA_MIN - l) / (1 - l)
        for k = 1, 3 do o[k] = o[k] + (1 - o[k]) * t end
    end
    return o
end
local RES_RGB = { [2] = readable({ 0.39, 0.90, 0.04 }), [3] = readable({ 0.12, 0.31, 0.08 }), [4] = readable({ 1, 1, 1 }),
                  [5] = readable({ 1, 0.75, 0 }), [6] = readable({ 1, 0.57, 0.81 }) }
local function res_rgb(res) return RES_RGB[res] or WHITE_RGB end
local ORANGE = { 1, 0.7, 0.35 }     -- an alliance left (between an alliance's and war's)
local THREAT_RED = { 1, 0.4, 0.35 } -- a declaration, a threat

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
local function art(name, font, x0, y0, x1, y1, wheel)
    ee.ui.control(name, with({ based_on = "SRMPlayerLag Bitmap 01", form = WINDOW, is_visible = 1, group = 0,
                               string_table_id = 0, font_table_index = font, art = { wheel = wheel } },
                             box(x0, y0, x1, y1)))
end
-- (made first: the first shown control under the mouse in a group takes its click - the rows' and the timeline's
-- before the frames over them). A column's art is its frame's inside (his THE COLUMNS CUT AT THEIR EDGES: the art cuts
-- what it draws at its rectangle, so a row scrolled half out shows its half, up to the frame's border); the borders
-- one art over them
art("DS Rows", F_BODY, L0 + BEVEL, FT + BEVEL, L1 - BEVEL, FB - BEVEL, "DS Rows Wheel")
art("DS Mid", F_BODY, M0 + BEVEL, FT + BEVEL, M1 - BEVEL, FB - BEVEL, "DS Chat Wheel")
art("DS Mid Head", F_HEAD, M0 + BEVEL, FT + BEVEL, M1 - BEVEL, FB - BEVEL)
art("DS Name", F_NAME, M0, TOP, M1, TOP + 34)
art("DS Head", F_BODY, M0, TOP + 36, M1, TOP + 108)
art("DS Legend", F_SMALL, L0, ROW1, L1, BOTTOM)
art("DS Frames", F_BODY, L0, FT, R1, FB)
ee.ui.control("DS Title", with({ based_on = "D Diplomacy Title label", form = WINDOW, group = 0, font_table_index = F_NAME,
                                 scale_to_control = 0, text_alignment = 0, string_table_begin = "ds_diplomacy" },
                               box(L0, TOP, L1, TOP + 34)))
-- the wheel's sliders: never shown, the art's wheel moves them (ee.ui.control's art wheel), their value the scroll in
-- pixels
for _, name in ipairs({ "DS Rows Wheel", "DS Chat Wheel" }) do
    ee.ui.control(name, with({ based_on = "GS Music Volume Slider", form = WINDOW, group = 1, string_table_id = 0,
                               is_visible = 0 }, box(L0, BOTTOM - 2, L0 + 2, BOTTOM)))
end

-- the controls: copies of the game's diplomacy screen's buttons (his ds_button: a bevel, white text, the focus
-- colour), group 1, in the body's font
local function button(name, key, x0, y0, x1, y1, color)
    ee.ui.control(name, with(with(with({ based_on = "D OK Button", form = WINDOW, group = 1, font_table_index = F_BODY,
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

button("DS Close", "ds_close", R0, ROW2, R1, ROW2 + BTN_H)

-- the conversation's rows under the timeline (his ds_mid_layout): Propose, What would it take?, Clear over the line to
-- write in and Send, Send under Clear as wide. Propose three times, its text's colour by what the offer is (white, red
-- for a declaration or a threat, orange for an alliance left): a button's colour is its table's
local CL, PR = M1 - MW * 0.24, M0 + MW * 0.28
local PROPOSE = { "DS Propose", "DS Propose Red", "DS Propose Orange" }
button(PROPOSE[1], "ds_propose", M0, ROW1, PR, ROW1 + BTN_H)
button(PROPOSE[2], "ds_declare_war", M0, ROW1, PR, ROW1 + BTN_H, THREAT_RED)
button(PROPOSE[3], "ds_ti_leave", M0, ROW1, PR, ROW1 + BTN_H, ORANGE)
button("DS Ask", "ds_ask", PR + 8, ROW1, CL - 8, ROW1 + BTN_H)
button("DS Clear", "ds_clear", CL, ROW1, M1, ROW1 + BTN_H)
edit("DS Input", 255, M0, ROW2, CL - 8, BOTTOM)
button("DS Send", "ds_send", CL, ROW2, M1, BOTTOM)

-- THE TIMELINE (his ds_tl_*): its lines' left and right (the bar's room always kept), top and bottom in its frame; the
-- art's origin and where it cuts (the frame's border). Your offer's lines are its rows, drawn in the art (who gives
-- it, its resource, on whom, the percent, take it out: framed areas in their colours) - a tribute's amount an edit box,
-- which can't follow the art's scroll: a box for each of the lines that show at the timeline's end, where it is
-- unless you scrolled back (the answer's row always kept under them), the amount in the art's text while it is
-- scrolled
local TL_X0, TL_X1 = M0 + PAD, M1 - PAD - (BAR_W + 4)
local TL_TOP, TL_BOTTOM = FT + PAD, FB - PAD
local TL_AX, TL_AY = M0 + BEVEL, FT + BEVEL
local CUT_TOP, CUT_BOTTOM = FT + BEVEL, FB - BEVEL
local DL = TL_X1 - 30                  -- the x's left
local AL = DL - (6 + 70)               -- the amount's
local RL = AL - (6 + 84)               -- a tribute's resource's
local WL = TL_X0 + 12                  -- who's (its right: WL + WHO_W)
local WHO_W, WHOM_W, PCT_W = 110, 110, 60   -- (his 140 and 170: his column is wider than this one's at 4:3)
local AMOUNT_SLOTS = math.floor((TL_BOTTOM - CHAT_LH - CUT_TOP) / BTN_STEP)
local function amount_top(s) return TL_BOTTOM - CHAT_LH - BTN_STEP * s end   -- the s-th line from the end, scrolled 0
for s = 1, AMOUNT_SLOTS do
    edit("DS Amount " .. s, 7, AL, amount_top(s), DL - 6, amount_top(s) + BTN_H)
end

-- THE ITEMS (his ds_pal_items, ds_place_items): tribute, peace and an alliance side by side, vassalage, an income share,
-- war, an alliance left - each in its colour (a resource's gold, a relation's, an alliance left orange), a button of
-- that colour and one at 0.45 of it (an item that can't be now), the one shown as it is; who gives it by (0 you, 1
-- the player selected). All fit: no bar
local PAL = {
    { kind = TI_TRIBUTE, by = 0, key = "ds_ti_tribute", rgb = res_rgb(5) },
    { kind = TI_PEACE, by = 0, key = "ds_ti_peace", rgb = rel_rgb(REL_NEUTRAL) },
    { kind = TI_ALLIANCE, by = 0, key = "ds_ti_alliance", rgb = rel_rgb(REL_ALLIED) },
    { kind = TI_VASSAL, by = 1, key = "ds_ti_vassal", rgb = WHITE_RGB },
    { kind = TI_SHARE, by = 0, key = "ds_ti_share", rgb = res_rgb(5) },
    { kind = TI_WAR, by = 0, key = "ds_ti_war", rgb = rel_rgb(REL_ENEMY) },
    { kind = TI_LEAVE, by = 0, key = "ds_ti_leave", rgb = ORANGE },
}
do
    local x0, x1, y, col = R0 + PAD, R1 - PAD, FT + PAD, 0
    local half = (x1 - x0 - 6) / 2
    for i, item in ipairs(PAL) do
        local full = item.kind ~= TI_PEACE and item.kind ~= TI_ALLIANCE
        if full and col == 1 then y, col = y + BTN_STEP, 0 end
        local l = x0 + (half + 6) * col
        local r = full and x1 or l + half
        button("DS Item " .. i, item.key, l, y, r, y + BTN_H, item.rgb)
        button("DS Item Grey " .. i, item.key, l, y, r, y + BTN_H, scaled(item.rgb, 0.45))
        if full then y = y + BTN_STEP
        else
            col = 1 - col
            if col == 0 then y = y + BTN_STEP end
        end
    end
end

-- ---- the Diplomacy button: with the key on, its event (the game's screen) taken out and this screen's in its place
if SCREEN then
    control_event "SRM Main Game Diplomacy":remove()
    ee.ui.on("SRMDiplomacy(alliances)*", "click", function()
        if ee.ui.player() then ee.ui.open(WINDOW) end
    end)
end

-- ---- THE SCREEN'S STATE, this PC's alone
local function new_state()
    return { me = 0, teams = false, sim = true, neutral = false, players = {}, order = {}, rel = {}, op = {}, head = {},
             head_why = {}, head_role = {}, self = {}, card = {}, why = {}, threat = {} }
end
local S = new_state()
local talk, talk_ver = {}, {}     -- [j]: the talk with j, {sys, text} oldest first (64 at most, his TALK_LINES); raised
local draft, status = {}, {}      -- [j]: the treaty written for j ({kind, by, res, third, amount} ...), its answer line
local shown_amount = {}           -- [s]: the amount last written into amount box s (nil: to be written)
local UI = { open = false, sel = 0, armed = nil, clock = 0, rows_pos = 0, chat_pos = 0, chat_room = 0, chat_back = true,
             chat_player = -1, tl_h = 0, tl_block_h = 0, rows_room = 0, lh = {} }

local function K(key, ...) return ee.ui.format(key, ...) end
local function name_of(j) local p = S.players[j] return p and p.name or "?" end
local function is_ai(j) local p = S.players[j] return p and p.ai or false end
local function player_rgb(j) local p = S.players[j] return p and p.color[1] and p.color or { 0.5, 0.5, 0.5 } end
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
    local s = new_state()
    for line in text:gmatch("[^\n]+") do
        local f = split(line)
        local kind, j = f[1], tonumber(f[2])
        if kind == "g" then
            s.me, s.teams, s.sim, s.neutral = j, f[3] == "1", f[4] == "1", f[5] == "1"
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
        elseif kind == "hw" then
            s.head_why[j] = f[3]
        elseif kind == "hr" then
            s.head_role[j] = f[3]
        elseif kind == "t" then
            s.threat[j] = f[3]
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
        end
    end
    return s
end

-- ---- WHAT AN OFFER IS (his ai/treaty.c, pure on the items): an item naming a third player (war on, an alliance left
-- with); one with a line of its own kind (who, a button that steps it); one against the other side (by one of the two
-- on the other); what the proposer does against the other (TI_WAR, TI_LEAVE, 0); a proposal, a gift, a declaration
-- or a threat (treaty_kind)
local function third(kind) return kind == TI_WAR or kind == TI_LEAVE end
local function stepped(kind) return third(kind) or kind == TI_SHARE end
local function against_other(from, to, it)
    return third(it[1]) and it[4] == (it[2] == from and to or from)
end
local function against_kind(from, to, items)
    for _, it in ipairs(items) do if against_other(from, to, it) then return it[1] end end
    return 0
end
local function treaty_kind(from, to, items)
    local answer, war = false, false
    for _, it in ipairs(items) do
        local k = it[1]
        if against_other(from, to, it) then war = true
        elseif it[2] ~= from or k == TI_PEACE or k == TI_ALLIANCE or k == TI_VASSAL or k == TI_SHARE then answer = true end
    end
    if war then return answer and TK_THREAT or TK_DECLARATION end
    return answer and TK_PROPOSAL or TK_GIFT
end
-- whether an item needs the neutral stance OpenEE64 lacks: peace, an alliance left (an acceptance's carried out: not a
-- threat's leaving of the other side, from to being the proposal's two)
local function needs_neutral(it, from, to)
    if S.neutral then return false end
    return it[1] == TI_PEACE or it[1] == TI_LEAVE and not (from and against_other(from, to, it))
end

-- ---- WHY NOT (the module's w records: an item alone by you (m) or by the player selected (t)), the text; nil: it can
local function why_of(j, code) local w = S.why[j] return w and w[code] end
local function by_code(by) return by == S.me and "m" or "t" end
local function trib_why(j, by) return why_of(j, "trib_" .. by_code(by)) end
local function share_why(j, by, pct) return why_of(j, ("share_%s_%d"):format(by_code(by), pct)) end
local function third_why(j, kind, by, k)
    if kind == TI_LEAVE and not S.neutral then return K("ds_tr_r_no_neutral") end
    return why_of(j, ("%s_%s_%d"):format(kind == TI_WAR and "war" or "leave", by_code(by), k))
end

-- ---- YOUR OFFER (his ds_tr_*). An item added to the treaty with j: a tribute of the same giver grows, a share's
-- percent set, peace and an alliance once whoever gives them, the rest once -> a key why not, nil done
local function tr_add(j, by, kind, res, th, amount)
    if j < 1 or j > 15 then return "ds_tr_r_player" end
    local d = draft[j]
    local trib = kind == TI_TRIBUTE
    if trib and (amount <= 0 or amount > 1000000) then return "ds_tr_r_amount" end
    if kind == TI_VASSAL and not is_ai(by) then return "ds_tr_r_vassal" end
    if kind == TI_SHARE and (amount < 0 or amount > SHARE_MAX or amount % SHARE_STEP ~= 0) then return "ds_tr_r_amount" end
    if not trib and kind ~= TI_SHARE then amount = 0 end
    if (trib and (res < 2 or res > 6)) or (not trib and res ~= 0) then return "ds_tr_r_amount" end
    for _, it in ipairs(d) do
        if it[1] == kind and it[3] == res and it[4] == th then
            if kind == TI_PEACE or kind == TI_ALLIANCE then return nil end
            if it[2] == by then
                -- (his grows without a bound, treaty_check refusing past 1000000: here kept to what the command carries)
                if trib then it[5] = math.min(it[5] + amount, 1000000) end
                if kind == TI_SHARE then it[5] = amount end
                return nil
            end
        end
    end
    if #d >= ITEMS then return "ds_tr_full" end
    d[#d + 1] = { kind, by, res, th, amount }
    return nil
end
-- the amounts typed into the tributes' boxes taken in, their leading digits as his atoi (none or 0: as it was); a box
-- not written since the lines moved holds another line's amount: not read
local function amounts_read(j)
    local d = draft[j]
    if not d then return end
    for s = 1, AMOUNT_SLOTS do
        local it = d[#d - s + 1]
        if it and it[1] == TI_TRIBUTE and shown_amount[s] ~= nil then
            local v = tonumber((ee.ui.value("DS Amount " .. s) or ""):match("^%s*%+?(%d+)"))
            if v and v > 0 and v ~= shown_amount[s] then
                it[5] = math.min(v, 1000000)
                shown_amount[s] = v
            end
        end
    end
end
local function relayout() shown_amount = {} end   -- (the lines moved: every box written anew)
-- whether giver by gives resource res in another line than skip; the resource after res (round to itself) by doesn't
-- give in another line than skip, 0 none (his ds_tr_res_used, ds_res_next)
local function res_used(d, by, res, skip)
    for k, it in ipairs(d) do
        if k ~= skip and it[1] == TI_TRIBUTE and it[2] == by and it[3] == res then return true end
    end
    return false
end
local function res_next(j, by, res, skip)
    for step = 1, 5 do
        local r = 2 + (res - 2 + step) % 5
        if not res_used(draft[j], by, r, skip) then return r end
    end
    return 0
end
-- the next third player of a war, an alliance left by by in the treaty with j after th (0: from the first; round to
-- itself): one that can be, not in another line than skip (-2: in the treaty or not) - 0 none (his ds_third_next)
local function third_next(j, kind, by, th, skip)
    local d = draft[j] or {}
    for step = 1, 15 do
        local k = (th + step - 1) % 15 + 1
        local p = S.players[k]
        if p and not p.out and k ~= S.me and not third_why(j, kind, by, k) then
            local dup = false
            for q, it in ipairs(d) do   -- (either kind: a war and leaving with one player don't go together)
                if skip ~= -2 and q ~= skip and third(it[1]) and it[2] == by and it[4] == k then dup = true break end
            end
            if not dup then return k end
        end
    end
    return 0
end
-- the percent after pct (25, 50, 75, 0: no longer - round to itself) that by can give, -1 none; whether by gives a
-- share in another line than skip (his ds_share_next, ds_share_used)
local function share_next(j, by, pct)
    for step = 1, 4 do
        local p = (pct + SHARE_STEP * step) % (SHARE_MAX + SHARE_STEP)
        if not share_why(j, by, p) then return p end
    end
    return -1
end
local function share_used(j, by, skip)
    for q, it in ipairs(draft[j] or {}) do if q ~= skip and it[1] == TI_SHARE and it[2] == by then return true end end
    return false
end
local function pack(items, first, last)
    local t = {}
    for i = first, math.min(last, #items) do
        local it = items[i]
        t[#t + 1] = ("%x%x%x%x%05x"):format(it[1], it[2], it[3], it[4], it[5])
    end
    return table.concat(t)
end
-- a treaty to the game (the command): false when it could not go (his treaties off, the game dropped it)
local function send(op, j, items)
    return S.sim and ee.ui.send("ds_treaty", op, j, pack(items, 1, HALF_ITEMS), pack(items, HALF_ITEMS + 1, ITEMS)) or false
end

-- why item i of the items can't be in the treaty with j now (his ds_pal_why: a tribute's of 1 gold; a war, an alliance
-- left: none by either can be, in the offer or not - the reason of yours with the first other; a share: neither can
-- give any), nil it can
local function pal_why(j, item)
    local me, kind = S.me, item.kind
    if kind == TI_PEACE and not S.neutral then return K("ds_tr_r_no_neutral") end
    if kind == TI_SHARE then
        if share_next(j, me, 0) >= 0 or share_next(j, j, 0) >= 0 then return nil end
        return K("ds_tr_r_share_max")
    end
    if third(kind) then
        if third_next(j, kind, me, 0, -2) ~= 0 or third_next(j, kind, j, 0, -2) ~= 0 then return nil end
        for _, k in ipairs(S.order) do
            if not S.players[k].out and k ~= me then return third_why(j, kind, me, k) or K("ds_tr_r_player") end
        end
        return K("ds_tr_r_player")
    end
    if kind == TI_TRIBUTE then return trib_why(j, me) end
    if kind == TI_VASSAL then return why_of(j, "vassal") end
    return why_of(j, kind == TI_PEACE and "peace" or "alliance")
end

-- ---- DRAWING on a canvas: an art control's layers, given in the design's pixels, from its origin (ox, oy). A frame
-- (his ds_frame's look): a dark field, the game's light border
local WHITE = "ds_white"
local LIGHT = { 0.75, 0.75, 0.75 }
local function canvas(ox, oy) return { ox = ox, oy = oy, L = {} } end
local function rect(C, x0, y0, x1, y1, color, opacity)
    C.L[#C.L + 1] = { texture = WHITE, rect = { 0, 0, 4, 4 }, at = { x0 - C.ox, y0 - C.oy }, size = { x1 - x0, y1 - y0 },
                      color = color, opacity = opacity }
end
local function frame(C, x0, y0, x1, y1, fill, border)
    if fill and fill > 0 then rect(C, x0, y0, x1, y1, BLACK, fill) end
    if border then
        rect(C, x0, y0, x1, y0 + BEVEL, LIGHT, 1)
        rect(C, x0, y1 - BEVEL, x1, y1, LIGHT, 1)
        rect(C, x0, y0, x0 + BEVEL, y1, LIGHT, 1)
        rect(C, x1 - BEVEL, y0, x1, y1, LIGHT, 1)
    end
end
-- a text (none for nothing: an art layer is a text only with one)
local function text(C, s, x, y, color)
    if not s or s == "" then return end
    C.L[#C.L + 1] = { text = s, at = { x - C.ox, y - C.oy }, color = color or WHITE_RGB }
end
-- a text in a box's height, as his labels have it, in the line height of the art control's font
local function text_in(C, s, x, y0, y1, color, control)
    text(C, s, x, y0 + (y1 - y0 - (UI.lh[control] or 18)) / 2, color)
end
local function area(C, name, x0, y0, x1, y1)
    C.L[#C.L + 1] = { area = name, at = { x0 - C.ox, y0 - C.oy }, size = { x1 - x0, y1 - y0 } }
end
-- a button drawn in the art (one in a scrolled column: a control can't follow it): framed, its text in the middle in
-- its colour, its area
local function art_button(C, control, name, x0, y0, x1, y1, label, color)
    frame(C, x0, y0, x1, y1, 0.55, true)
    local s = fit(control, label, x1 - x0 - 10)
    text_in(C, s, x0 + (x1 - x0 - (ee.ui.measure(control, s) or 0)) / 2, y0, y1, color, control)
    area(C, name, x0, y0, x1, y1)
end
-- a scroll bar (his ds_pane_bar: the game's pictures - the arrows, the ball - on a dark track) at x, top .. bottom,
-- off of room pixels; its areas name "<pane> up", "<pane> down", "<pane> before", "<pane> after"
local function bar(C, pane, x, top, bottom, off, room)
    local b, tt, tb = BAR_W, top + BAR_W, bottom - BAR_W
    if room <= 0.5 or tb - tt < b then return end
    local ball = tt + (tb - tt - b) * off / room
    rect(C, x, tt, x + b, tb, BLACK, 0.6)
    for _, pic in ipairs({ { { 40, 20, 60, 40 }, top }, { { 100, 20, 120, 40 }, tb }, { { 80, 40, 100, 60 }, ball } }) do
        C.L[#C.L + 1] = { texture = "textures\\UIControls", rect = pic[1], at = { x - C.ox, pic[2] - C.oy }, size = { b, b } }
    end
    area(C, pane .. " up", x, top, x + b, top + b)
    area(C, pane .. " down", x, tb, x + b, tb + b)
    area(C, pane .. " before", x, tt, x + b, ball)
    area(C, pane .. " after", x, ball + b, x + b, tb)
end
local function round(v) return math.floor(v + 0.5) end

-- THE PLAYERS (his ds_place_rows, ds_rows_fill): a row each, you too - the dot the selected player's relation towards
-- it, the name in its colour, the selected AI's opinion of it at the right (you selected: each AI's of you); scrolled
-- by pixels when they don't fit
local RW_TOP, RW_BOTTOM = FT + PAD, FB - PAD
local function draw_rows()
    local C = canvas(L0 + BEVEL, FT + BEVEL)
    rect(C, L0, FT, L1, FB, BLACK, 0.35)
    local n = #S.order
    local total = n > 0 and ROW_H * n - 2 or 0   -- (a row's frame 2 short of its step)
    local room = math.max(0, total - (RW_BOTTOM - RW_TOP))
    local x0, x1 = L0 + PAD, L1 - PAD
    if room > 0.5 then x1 = x1 - (BAR_W + 4) end
    UI.rows_pos = math.max(0, math.min(UI.rows_pos, room))
    UI.rows_room = room
    local s = UI.sel
    for i, j in ipairs(S.order) do
        local y = RW_TOP + ROW_H * (i - 1) - UI.rows_pos
        local yb = y + ROW_H - 2
        if yb > CUT_TOP and y < CUT_BOTTOM then
            local p = S.players[j]
            frame(C, x0, y, x1, yb, 0.4, j == s)
            local rel = s ~= 0 and j ~= s and not p.out and S.rel[s] and S.rel[s][j]
            if rel then text_in(C, "\u{2022}", x0 + 4, y + 2, yb, rel_rgb(rel), "DS Rows") end
            local label = p.name .. (j == S.me and " (" .. K("ds_you") .. ")" or "")
                          .. (p.vassal and " (" .. K("ds_mark_vassal") .. ")" or "") .. (p.incoming > 0 and " *" or "")
            text_in(C, fit("DS Rows", label, (x1 - 52) - (x0 + 22)), x0 + 22, y + 2, yb, player_rgb(j), "DS Rows")
            local o
            if not p.out and s == S.me and j ~= S.me and p.ai and S.op[j] then o = S.op[j][S.me]
            elseif not p.out and s ~= S.me and j ~= s and is_ai(s) and S.op[s] then o = S.op[s][j] end
            if o then
                local t = ("%+d"):format(o)
                text_in(C, t, x1 - 8 - (ee.ui.measure("DS Rows", t) or 0), y + 2, yb, nil, "DS Rows")
            end
            area(C, "p" .. j, x0, y, x1, yb)
        end
    end
    bar(C, "rows", x1 + 4, RW_TOP, RW_BOTTOM, UI.rows_pos, room)
    ee.ui.range("DS Rows Wheel", 0, round(room), round(UI.rows_pos), round(2 * ROW_H))
    ee.ui.art("DS Rows", C.L)
end
-- the legend, two by two in the rows under the frames, the dots under the players' dots
local function draw_legend()
    local C = canvas(L0, ROW1)
    local items = { { "\u{2022} " .. K("ds_allied"), rel_rgb(REL_ALLIED) }, { "\u{2022} " .. K("ds_neutral"), rel_rgb(REL_NEUTRAL) },
                    { "\u{2022} " .. K("ds_at_war"), rel_rgb(REL_ENEMY) }, { "(" .. K("ds_mark_vassal") .. ") " .. K("ds_vassal") } }
    for i, it in ipairs(items) do
        local t = i <= 2 and ROW1 or ROW2
        local x = L0 + PAD + 4 + ((i - 1) % 2) * (L1 - L0) / 2
        text_in(C, fit("DS Legend", it[1], (L1 - L0) / 2 - PAD - 4), x, t, t + BTN_H, it[2], "DS Legend")
    end
    ee.ui.art("DS Legend", C.L)
end
-- the columns' borders over their art; the items' frame (none while you are selected: no items)
local function draw_frames()
    local C = canvas(L0, FT)
    frame(C, L0, FT, L1, FB, nil, true)
    frame(C, M0, FT, M1, FB, nil, true)
    if not self_view() then frame(C, R0, FT, R1, FB, 0.35, true) end
    ee.ui.art("DS Frames", C.L)
end

-- THE HEAD (his ds_header_fill): the name selected; its civilization, the relation, a lord or vassal, the shares; its
-- opinion of you and why; how it sees you and why
local function draw_head()
    local j = UI.sel
    local N = canvas(M0, TOP)
    local p = S.players[j]
    if p then text_in(N, fit("DS Name", p.name, MW), M0, TOP, TOP + 34, nil, "DS Name") end
    ee.ui.art("DS Name", N.L)
    local H = canvas(M0, TOP + 36)
    local lines = { S.head[j], S.head_why[j], S.head_role[j] }
    for k = 1, 3 do
        local t = TOP + 36 + 24 * (k - 1)
        if lines[k] then text_in(H, fit("DS Head", lines[k], MW), M0, t, t + 24, nil, "DS Head") end
    end
    ee.ui.art("DS Head", H.L)
end

-- THE TIMELINE'S ROWS (his ds_tl_rows), bottom up: with another player selected your offer's answer (or a hint, or a
-- threat's time left - its row always there), its items, its title, over them the card of its proposal to you -
-- Accept, Reject and Counter, its lines, who proposes -, over them the talk's lines; you selected your relations from
-- the top. A row's height by its kind
local T_LINE, T_GREY, T_HEAD, T_CARD_HEAD, T_CARD, T_BUTTONS, T_ITEM, T_ANSWER = 1, 2, 3, 4, 5, 6, 7, 8
local function trow_h(kind)
    return (kind == T_HEAD or kind == T_CARD_HEAD) and 34 or kind == T_BUTTONS and BTN_H + 14
           or kind == T_ITEM and BTN_STEP or CHAT_LH
end
local function card_of(j) return not self_view() and S.card[j] or nil end
-- the talk with j wrapped to the timeline's width, bottom up {text, grey}; you: your relations, top down (kept until
-- the talk or the lines change)
local wrapped = { key = nil, lines = {} }
local function talk_lines(j)
    local self = j == S.me
    local key = self and "s\0" .. table.concat(S.self, "\n") or "t\0" .. j .. "\0" .. (talk_ver[j] or 0)
    if j == 0 then return {} end
    if wrapped.key == key then return wrapped.lines end
    local width, lines = TL_X1 - TL_X0, {}
    if self then
        for _, line in ipairs(S.self) do
            for _, part in ipairs(ee.ui.wrap("DS Mid", line, width, 4) or { line }) do lines[#lines + 1] = { part, false } end
        end
    else
        local log = talk[j] or {}
        for e = #log, 1, -1 do
            local parts = ee.ui.wrap("DS Mid", log[e][2], width, 8) or { log[e][2] }
            for k = #parts, 1, -1 do lines[#lines + 1] = { parts[k], log[e][1] } end
        end
        if #log == 0 then lines[1] = { K("ds_talk_empty"), true } end
    end
    wrapped.key, wrapped.lines = key, lines
    return lines
end
-- an offer's line (his ds_tr_put) for item i at top t: a tribute's who gives it, its resource, its amount (box: its
-- edit box shows it); a war's, an alliance left's who, "War on", on whom; an income share's who, "Income share", the
-- percent; another's text - who in its player's colour, the resource in its; take it out
local function offer_line(C, j, i, t, box)
    local it = draft[j][i]
    local kind, b = it[1], t + BTN_H
    art_button(C, "DS Mid", "del " .. i, DL, t, TL_X1, b, "x")
    local by = it[2] == S.me and K("ds_you") or name_of(it[2])
    if kind == TI_TRIBUTE then
        art_button(C, "DS Mid", "who " .. i, WL, t, WL + WHO_W, b, by, player_rgb(it[2]))
        art_button(C, "DS Mid", "res " .. i, RL, t, AL - 6, b, K(RES_KEY[it[3]] or "ds_res_gold"), res_rgb(it[3]))
        if not box then
            frame(C, AL, t, DL - 6, b, 0.4, true)
            text_in(C, tostring(it[5]), AL + 5, t, b, nil, "DS Mid")
        end
    elseif stepped(kind) then
        local tl = DL - 6 - (kind == TI_SHARE and PCT_W or WHOM_W)
        art_button(C, "DS Mid", "who " .. i, WL, t, WL + WHO_W, b, by, player_rgb(it[2]))
        local label = K(kind == TI_SHARE and "ds_ti_share" or kind == TI_WAR and "ds_ti_war_on" or "ds_ti_leave_with")
        text_in(C, fit("DS Mid", label, tl - 6 - (WL + WHO_W + 10)), WL + WHO_W + 10, t, b, nil, "DS Mid")
        if kind == TI_SHARE then art_button(C, "DS Mid", "res " .. i, tl, t, DL - 6, b, it[5] .. "%", res_rgb(5))
        else art_button(C, "DS Mid", "res " .. i, tl, t, DL - 6, b, name_of(it[4]), player_rgb(it[4])) end
    else
        local what = K(kind == TI_PEACE and "ds_ti_peace" or kind == TI_ALLIANCE and "ds_ti_alliance" or "ds_ti_vassal")
        if kind ~= TI_PEACE and kind ~= TI_ALLIANCE then what = by .. ": " .. what end
        text_in(C, fit("DS Mid", what, DL - 6 - WL), WL, t, b, nil, "DS Mid")
    end
end
-- THE CONVERSATION (his ds_mid_layout, ds_tl_place): the rows placed where the timeline is scrolled to - up from its
-- foot (another player: back from the newest), down from its top (you) - cut at its edges; the card's frame round what
-- shows of it; the bar; the amount boxes where their lines are; the controls of the layout
local function draw_mid()
    local j = UI.sel
    local self = self_view()
    local d = draft[j] or {}
    local n = self and 0 or #d
    local card = card_of(j)
    local rows = {}
    if not self then
        local st = S.threat[j] or status[j] ~= nil and status[j] ~= "" and status[j] or n == 0 and K("ds_tr_hint") or ""
        rows[#rows + 1] = { T_ANSWER, fit("DS Mid", st, TL_X1 - TL_X0 - 12) }
        for i = n, 1, -1 do rows[#rows + 1] = { T_ITEM, i } end
        rows[#rows + 1] = { T_HEAD, K("ds_your_offer") }
        if card then
            rows[#rows + 1] = { T_BUTTONS }
            for i = #card.lines, 1, -1 do rows[#rows + 1] = { T_CARD, fit("DS Mid", card.lines[i], TL_X1 - TL_X0 - 34) } end
            rows[#rows + 1] = { T_CARD_HEAD, card.head }
        end
    end
    local block = #rows
    local lines = talk_lines(j)
    for k = 1, #lines do
        local line = lines[self and #lines - k + 1 or k]
        rows[#rows + 1] = { line[2] and T_GREY or T_LINE, line[1] }
    end
    -- its height, the offer's and the card's under the talk; scrolled back into the talk, what grew under it keeps the
    -- talk where it is; another player: its newest (you: the top)
    local h, bh = 0, 0
    for k, r in ipairs(rows) do
        h = h + trow_h(r[1])
        if k == block then bh = h end
    end
    local back = not self
    if UI.chat_player ~= j or UI.chat_back ~= back then UI.chat_pos = 0
    elseif back and UI.chat_pos > 0 and UI.chat_pos >= UI.tl_block_h then UI.chat_pos = UI.chat_pos + (h - UI.tl_h) end
    UI.chat_player, UI.chat_back, UI.tl_h, UI.tl_block_h = j, back, h, bh
    local room = math.max(0, h - (TL_BOTTOM - TL_TOP))
    UI.chat_pos = math.max(0, math.min(UI.chat_pos, room))
    UI.chat_room = room
    -- the rows' tops
    local y = back and TL_BOTTOM + UI.chat_pos or TL_TOP - UI.chat_pos
    for k = 1, #rows do
        local r = rows[back and k or #rows - k + 1]
        local rh = trow_h(r[1])
        if back then y = y - rh r.t = y else r.t = y y = y + rh end
    end
    local C, CH = canvas(TL_AX, TL_AY), canvas(TL_AX, TL_AY)
    rect(C, M0, FT, M1, FB, BLACK, 0.35)
    if card then   -- (its head's top + 4 to its buttons' foot - 2, cut to what shows)
        local ct, cb
        for _, r in ipairs(rows) do
            if r[1] == T_CARD_HEAD then ct = r.t + 4 elseif r[1] == T_BUTTONS then cb = r.t + trow_h(T_BUTTONS) - 2 end
        end
        ct, cb = math.max(ct, CUT_TOP - BEVEL), math.min(cb, CUT_BOTTOM + BEVEL)
        if cb > ct then frame(C, TL_X0, ct, TL_X1, cb, 0.4, true) end
    end
    local box_on = not self and UI.chat_pos == 0
    for _, r in ipairs(rows) do
        local kind, t = r[1], r.t
        local rh = trow_h(kind)
        if t < CUT_BOTTOM and t + rh > CUT_TOP then
            if kind == T_LINE or kind == T_GREY then
                text_in(C, r[2], TL_X0, t, t + rh, kind == T_GREY and { GREY, GREY, GREY } or nil, "DS Mid")
            elseif kind == T_ANSWER then
                text_in(C, r[2], TL_X0 + 12, t, t + rh, { GREY, GREY, GREY }, "DS Mid")
            elseif kind == T_HEAD or kind == T_CARD_HEAD then   -- (at the row's foot in the title font)
                local x = TL_X0 + (kind == T_CARD_HEAD and 10 or 0)
                text_in(CH, fit("DS Mid Head", r[2], TL_X1 - x), x, t + rh - 28, t + rh, nil, "DS Mid Head")
            elseif kind == T_CARD then
                text_in(C, r[2], TL_X0 + 24, t, t + rh, nil, "DS Mid")
            elseif kind == T_BUTTONS then
                local bw = (TL_X1 - TL_X0 - 20 - 2 * 8) / 3
                for q, name in ipairs({ "accept", "reject", "counter" }) do
                    local x = TL_X0 + 10 + (bw + 8) * (q - 1)
                    art_button(C, "DS Mid", name, x, t + 6, x + bw, t + 6 + BTN_H, K("ds_" .. name))
                end
            elseif kind == T_ITEM then
                offer_line(C, j, r[2], t, box_on and n - r[2] + 1 <= AMOUNT_SLOTS)
            end
        end
    end
    local off = back and room - UI.chat_pos or UI.chat_pos
    bar(C, "chat", TL_X1 + 4, TL_TOP, TL_BOTTOM, off, room)
    ee.ui.range("DS Chat Wheel", 0, round(room), round(off), 3 * CHAT_LH)
    ee.ui.art("DS Mid", C.L)
    ee.ui.art("DS Mid Head", CH.L)
    -- the amount boxes: a tribute's line at the end, scrolled 0
    for s = 1, AMOUNT_SLOTS do
        local it = d[n - s + 1]
        local on = box_on and it ~= nil and it[1] == TI_TRIBUTE
        ee.ui.show("DS Amount " .. s, on)
        if not on then shown_amount[s] = nil
        elseif shown_amount[s] ~= it[5] then
            ee.ui.text("DS Amount " .. s, "ds_text", tostring(it[5]))
            shown_amount[s] = it[5]
        end
    end
    for _, c in ipairs({ "DS Input", "DS Send", "DS Ask", "DS Clear" }) do ee.ui.show(c, not self) end
end

-- Propose's text and colour by what your offer to j is (his ds_send_fill): Propose, Give, Declare war or Leave
-- alliance (armed: Sure?), Threaten - the last three red, leaving orange. Armed for a declaration only
local function draw_propose()
    local j, me = UI.sel, S.me
    local d = draft[j] or {}
    local kind = #d > 0 and treaty_kind(me, j, d) or TK_PROPOSAL
    if kind ~= TK_DECLARATION or (UI.armed and UI.clock - UI.armed > ARM_MS) then UI.armed = nil end
    local leave = kind == TK_DECLARATION and against_kind(me, j, d) == TI_LEAVE
    local key = kind == TK_GIFT and "ds_give" or kind == TK_THREAT and "ds_threaten" or kind == TK_PROPOSAL and "ds_propose"
                or UI.armed and "ds_war_sure" or leave and "ds_ti_leave" or "ds_declare_war"
    local which = leave and PROPOSE[3] or (kind == TK_DECLARATION or kind == TK_THREAT) and PROPOSE[2] or PROPOSE[1]
    for _, c in ipairs(PROPOSE) do ee.ui.show(c, not self_view() and c == which) end
    ee.ui.text(which, "ds_text", fit("DS Mid", K(key), PR - M0 - 10))   -- (the button's font is the art's)
end

-- THE ITEMS (his ds_pal_fill): grey while they can't be
local function draw_items()
    local j = UI.sel
    local self = self_view()
    for i, item in ipairs(PAL) do
        local grey = not self and pal_why(j, item) ~= nil
        ee.ui.show("DS Item " .. i, not self and not grey)
        ee.ui.show("DS Item Grey " .. i, grey)
    end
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
    for _, c in ipairs({ "DS Rows", "DS Mid", "DS Mid Head", "DS Name", "DS Head", "DS Legend" }) do
        local _, h = ee.ui.measure(c, "Ag")
        UI.lh[c] = h or UI.lh[c]
    end
    amounts_read(UI.sel)
    draw_rows()
    draw_legend()
    draw_head()
    draw_mid()
    draw_frames()
    draw_items()
    draw_propose()
end

-- ---- THE ACTIONS (his ds_on_button's)
local function item_of(i)
    local j = UI.sel
    local d = j >= 1 and j <= 15 and draft[j]
    return d and d[i]
end
local function on_del(i)
    local j = UI.sel
    amounts_read(j)
    if not item_of(i) then return end
    table.remove(draft[j], i)
    status[j] = ""
    relayout()
    refresh()
end
-- a war's, an alliance left's who switched (you, the player selected): the third kept if it can be, else the next
-- that can (his ds_third_switch)
local function third_switch(j, it, i)
    local by = it[2] == S.me and j or S.me
    local k = third_next(j, it[1], by, it[4] - 1, i)
    if k ~= 0 then it[2], it[4], status[j] = by, k, ""
    else status[j] = third_why(j, it[1], by, it[4]) or K("ds_tr_r_player") end
end
-- who gives an item switched (his ds_tr_who): a war's, an alliance left's; a share's - the percent kept when it can
-- be, else the next (a line of its own of that giver: why); a tribute's - its resource kept when the other doesn't
-- give it in another line, else the next it doesn't (none, or the other can't give: why)
local function on_who(i)
    local j, me = UI.sel, S.me
    amounts_read(j)
    local it = item_of(i)
    if not it then return end
    if third(it[1]) then third_switch(j, it, i)
    elseif it[1] == TI_SHARE then
        local by = it[2] == me and j or me
        local p = share_why(j, by, it[5]) and share_next(j, by, it[5]) or it[5]
        local why
        if share_used(j, by, i) then why = K("ds_tr_r_share_same") elseif p < 0 then why = share_why(j, by, it[5]) end
        if why then status[j] = why else it[2], it[5], status[j] = by, p, "" end
    elseif it[1] == TI_TRIBUTE then
        local by = it[2] == me and j or me
        local r = res_next(j, by, it[3] - 1 < 2 and 6 or it[3] - 1, i)
        local why = trib_why(j, by)
        if r == 0 then why = K("ds_tr_gives_all") end
        if why then status[j] = why else it[2], it[3], status[j] = by, r, "" end
    else
        return
    end
    refresh()
end
-- a tribute's resource stepped to the next its giver doesn't give in another line; a war's on whom (an alliance's with
-- whom) to the next that can be; a share's percent to the next its giver can give (his ds_tr_res)
local function on_res(i)
    local j = UI.sel
    amounts_read(j)
    local it = item_of(i)
    if not it then return end
    if it[1] == TI_SHARE then
        local p = share_next(j, it[2], it[5])
        if p < 0 then return end
        it[5] = p
    else
        local k = third(it[1]) and third_next(j, it[1], it[2], it[4], i) or it[1] == TI_TRIBUTE and res_next(j, it[2], it[3], i) or 0
        if k == 0 then return end
        if third(it[1]) then it[4] = k else it[3] = k end
    end
    refresh()
end
-- Propose (a gift, a declaration, a threat as well), What would it take: the treaty to player j as the command. A
-- declaration: the first click arms it, the second within ARM_MS sends it (his ds_tr_send)
local function on_send_treaty(op)
    local j, me = UI.sel, S.me
    if j < 1 or j > 15 or j == me or me < 1 then return end
    amounts_read(j)
    local d = draft[j]
    if #d == 0 then status[j] = K("ds_tr_r_empty") refresh() return end
    for _, it in ipairs(d) do
        if needs_neutral(it) then status[j] = K("ds_tr_r_no_neutral") refresh() return end
    end
    local kind = treaty_kind(me, j, d)
    if op == TR_PROPOSE and kind == TK_DECLARATION and (not UI.armed or UI.clock - UI.armed > ARM_MS) then
        UI.armed = UI.clock
        refresh()
        return
    end
    UI.armed = nil
    local sent = send(op, j, d)
    if not sent then status[j] = K("ds_tr_not_sent")
    elseif op == TR_ASK then status[j] = K("ds_tr_asked")
    elseif kind == TK_GIFT or kind == TK_DECLARATION then status[j] = ""   -- (carried out at once: the answer says so)
    else status[j] = K("ds_tr_proposed") end
    refresh()
end
-- Accept, Reject: the answer to what is shown (his ds_in_answer) - a standing offer's without items
local function on_answer(yes)
    local j, me = UI.sel, S.me
    local card = card_of(j)
    if not card or me < 1 then return end
    for _, it in ipairs(yes and card.items or {}) do
        if needs_neutral(it, j, me) then status[j] = K("ds_tr_r_no_neutral") refresh() return end
    end
    local op, items
    if card.kind == 2 then op, items = yes and TR_OFFER_ACCEPT or TR_OFFER_REJECT, {}
    else op, items = yes and TR_ACCEPT or TR_REJECT, card.items end
    local sent = send(op, j, items)
    status[j] = K(not sent and "ds_tr_not_sent" or yes and "ds_tr_accepted" or "ds_tr_rejected")
    refresh()
end
-- Counter: its items copied into your offer as they are (yours there before replaced; those that need the neutral
-- stance left out), your offer in view (his ds_in_counter)
local function on_counter()
    local j = UI.sel
    local card = card_of(j)
    if not card then return end
    draft[j] = {}
    local left = false
    for _, it in ipairs(card.items) do
        if needs_neutral(it) then left = true
        elseif #draft[j] < ITEMS then draft[j][#draft[j] + 1] = { it[1], it[2], it[3], it[4], it[5] } end
    end
    status[j] = left and K("ds_tr_r_no_neutral") or ""
    UI.chat_pos = 0
    relayout()
    refresh()
end
-- an item's click (his ds_pal_click): into your offer - a tribute a line of 100 of the first resource you don't give
-- yet (gold, food, wood, stone, iron), else the player selected (all five both: 100 gold more of yours), a war (an
-- alliance left) the first that can be and isn't in it (yours on the player selected first, then yours, then its),
-- an income share the player selected's first - the lowest percent it can give you -, then yours -, or why it can't
-- be; your offer in view
local function on_item(i)
    local j, me = UI.sel, S.me
    if j < 1 or j > 15 or j == me then return end
    amounts_read(j)
    local item = PAL[i]
    local kind, d = item.kind, draft[j]
    local by, res, th = item.by == 1 and j or me, 0, 0
    if kind == TI_TRIBUTE then
        for q = 0, 1 do
            for _, r in ipairs({ 5, 2, 3, 4, 6 }) do
                local g = q == 1 and j or me
                if res == 0 and not res_used(d, g, r) then res, by = r, g end
            end
        end
        if res == 0 then res, by = 5, me end
    end
    if third(kind) then
        local on_j = not third_why(j, kind, me, j)
        for _, it in ipairs(d) do if third(it[1]) and it[4] == j then on_j = false end end
        if on_j then th, by = j, me end
        for q = 0, 3 do
            if th ~= 0 then break end
            by = q % 2 == 1 and j or me
            th = third_next(j, kind, by, 0, q < 2 and -1 or -2)
        end
    end
    local bad = pal_why(j, item)
    if third(kind) and th == 0 then bad = bad or K("ds_tr_r_player") end
    local amount = kind == TI_TRIBUTE and 100 or 0
    if kind == TI_SHARE and not bad then
        local first = (not share_used(j, j, -1) and share_next(j, j, 0) >= 0) and j or me
        by = share_used(j, first, -1) and 0 or first
        amount = by ~= 0 and share_next(j, by, 0) or -1
        if amount < 0 then
            if by ~= 0 then bad = share_why(j, by, SHARE_STEP) else bad = K("ds_tr_r_share_same") end
        end
    end
    if not bad then
        local key = tr_add(j, by, kind, res, th, amount)
        bad = key and K(key)
    end
    status[j] = bad or ""
    UI.chat_pos = 0
    relayout()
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
-- another player selected (his ds_select): the typed amounts kept, Propose disarmed, the timeline at its newest
local function select_player(j)
    if j == UI.sel or not S.players[j] then return end
    amounts_read(UI.sel)
    UI.sel, UI.armed, UI.chat_pos = j, nil, 0
    relayout()
    refresh()
end
-- a column scrolled by px pixels towards its end (the timeline's newest)
local function scroll(pane, px)
    if pane == "rows" then UI.rows_pos = UI.rows_pos + px
    elseif UI.chat_back then UI.chat_pos = UI.chat_pos - px
    else UI.chat_pos = UI.chat_pos + px end
    refresh()
end
-- a bar's arrow a step (a line, a row), beside the ball a page (what shows but a step)
local function bar_click(area_name)
    local pane, part = (area_name or ""):match("^(%a+) (%a+)$")
    if pane ~= "rows" and pane ~= "chat" then return false end
    local step = pane == "rows" and ROW_H or CHAT_LH
    local shown = pane == "rows" and RW_BOTTOM - RW_TOP or TL_BOTTOM - TL_TOP
    local page = shown > 2 * step and shown - step or step
    scroll(pane, part == "up" and -step or part == "down" and step or part == "before" and -page or page)
    return true
end

-- ---- the answers and the talk as they come (his ds_tr_answers, the talk's lines), the state twice a second
ee.ui.on_text(function(key, body)
    if key == "ds_state" then
        S = read_state(body)
        refresh()
    elseif key == "ds_game" then   -- a new game: the treaties written are gone
        draft, status, talk, talk_ver, shown_amount = {}, {}, {}, {}, {}
        wrapped.key = nil
        UI.sel, UI.armed, UI.chat_pos, UI.rows_pos, UI.chat_player = 0, nil, 0, 0, -1
    elseif key == "ds_talk_reset" then
        local j = tonumber(body)
        if not j then return end
        talk[j], talk_ver[j] = {}, (talk_ver[j] or 0) + 1
    elseif key == "ds_talk" then
        local j, grey, line = body:match("^(%d+)\t(%d)\t(.*)$")
        j = tonumber(j)
        if not j then return end
        talk[j] = talk[j] or {}
        table.insert(talk[j], { grey == "1", line })
        if #talk[j] > 64 then table.remove(talk[j], 1) end
        talk_ver[j] = (talk_ver[j] or 0) + 1
        if UI.open and j == UI.sel then refresh() end
    elseif key == "ds_answer" then
        -- an accepted treaty (a gift, a declaration too) emptied; a refused threat's war (its leaving) left alone in
        -- it, to carry out; an ask's price added as your tribute. What was typed is read first, the boxes written anew
        -- only when j's lines are the ones under them
        local f = split(body)
        local j, ask, accepted, price, res, line, threat = tonumber(f[1]), f[2] == "1", f[3] == "1", tonumber(f[4]),
                                                          tonumber(f[5]), f[6] or "", f[7] == "1"
        if not j or j < 1 or j > 15 then return end
        amounts_read(UI.sel)
        draft[j] = draft[j] or {}
        local moved = false
        if not ask then
            status[j] = line
            if accepted then draft[j], moved = {}, true
            elseif threat then
                local keep = {}
                for _, it in ipairs(draft[j]) do if against_other(S.me, j, it) then keep[#keep + 1] = it end end
                if #keep > 0 then draft[j], moved = keep, true end
            end
        elseif price and price > 0 and not tr_add(j, S.me, TI_TRIBUTE, res, 0, price) then
            status[j] = line .. " " .. K("ds_tr_added")
            moved = true
        else
            status[j] = line
        end
        if moved and j == UI.sel then relayout() end
        refresh()
    end
end)

ee.ui.on(WINDOW, "open", function()
    ee.ui.group(WINDOW, 1, true)
    UI.open = true
    relayout()
    refresh()
end)
ee.ui.on(WINDOW, "close", function() amounts_read(UI.sel) UI.open = false end)
ee.ui.on(WINDOW, "escape", function() ee.ui.close(WINDOW) end)
ee.ui.on(WINDOW, "timer", function(_, _, ms)
    UI.clock = UI.clock + (ms or 0)
    if UI.armed and UI.clock - UI.armed > ARM_MS then refresh() end
end)
ee.ui.on("DS Close", "click", function() ee.ui.close(WINDOW) end)
ee.ui.on("DS Rows", "click", function(_, _, area_name)
    if bar_click(area_name) then return end
    local j = tonumber((area_name or ""):match("^p(%d+)$"))
    if j then select_player(j) end
end)
ee.ui.on("DS Mid", "click", function(_, _, area_name)
    if bar_click(area_name) then return end
    local what, i = (area_name or ""):match("^(%a+) (%d+)$")
    i = tonumber(i)
    if what == "del" then on_del(i)
    elseif what == "who" then on_who(i)
    elseif what == "res" then on_res(i)
    elseif area_name == "accept" then on_answer(true)
    elseif area_name == "reject" then on_answer(false)
    elseif area_name == "counter" then on_counter() end
end)
ee.ui.on("DS Rows Wheel", "changed", function(_, _, value) UI.rows_pos = value refresh() end)
ee.ui.on("DS Chat Wheel", "changed", function(_, _, value)
    UI.chat_pos = UI.chat_back and UI.chat_room - value or value
    refresh()
end)
ee.ui.on("DS Send", "click", on_chat)
ee.ui.on("DS Input", "enter", on_chat)
for _, c in ipairs(PROPOSE) do ee.ui.on(c, "click", function() on_send_treaty(TR_PROPOSE) end) end
ee.ui.on("DS Ask", "click", function() on_send_treaty(TR_ASK) end)
ee.ui.on("DS Clear", "click", function()
    if UI.sel >= 1 and UI.sel <= 15 then draft[UI.sel], status[UI.sel] = {}, "" relayout() refresh() end
end)
for i = 1, #PAL do
    ee.ui.on("DS Item " .. i, "click", function() on_item(i) end)
    ee.ui.on("DS Item Grey " .. i, "click", function() on_item(i) end)
end
