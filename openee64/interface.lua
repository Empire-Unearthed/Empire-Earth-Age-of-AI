-- Age of AI: what is this PC's own - the unit bar, the camera, the frame and sound logs. Every setting here is Cosmetic
-- on the Mods page (each player keeps his own), and no handler here is the simulation's.

-- The selection's cards by kind (cards.c): one card for the selected units of each class, with their count and their
-- average health, where the game gives each unit a card of its own
if ee.setting("selection_cards_by_kind") then
    ee.on("selection_card", function(unit, unit_class) return unit_class end)
end

-- The queue numbers (cards.c): a 0 on the button of the unit being made when none is queued after it, where the game
-- shows nothing - the button tells it is making one
if ee.setting("queue_numbers") then
    ee.on("production_number", function(unit, technology, queued, making)
        if making and queued == 0 then return 0 end
    end)
end

-- The focus key's follow (camera.c): a left click on the map selects without ending it. The camera's own moves (a
-- scroll, the minimap, a jump) still end it
if ee.setting("camera_focus_stays") then
    ee.on("camera_follow_ends", function() return false end)
end

-- The epic view's angle (camera.c hook_view_pitch): the game's curve turns 12 degrees further down at its last notch,
-- to the normal view's 35. Run on the zoom a notch short of the end, the angle goes on evenly and stops at the one a
-- notch before (23 degrees down). The game's curve and its ends (EECameraControl), the same in both games
local PITCH_NEAR, PITCH_FAR, PITCH_CURVE = math.rad(-5), math.rad(-35), 0.3
local EPIC_END = 0.95   -- the zoom the epic view's angle stops at
local EPIC = 1          -- camera_pitch's mode
if ee.setting("camera_epic_angle") then
    ee.on("camera_pitch", function(zoom, mode)
        if mode == EPIC then
            return (PITCH_FAR - PITCH_NEAR) * (1 - (1 - zoom * EPIC_END) ^ PITCH_CURVE) + PITCH_NEAR
        end
    end)
end

-- The camera's shape (camera.c): its field of view in degrees, how far it sees at the normal zoom in tiles (as the
-- retail mod, 1% short of the setting) and where the haze begins as a share of that (the page gives it in percent);
-- 0 leaves each to the game, all three no shape at all
local fov, view, fog = ee.setting("camera_fov"), ee.setting("camera_view_distance"), ee.setting("fog_start")
if fov > 0 or view > 0 or fog > 0 then
    ee.camera_shape{
        field_of_view = fov > 0 and fov or nil,
        view_distance = view > 0 and view * 0.99 or nil,
        fog_start = fog > 0 and fog / 100 or nil,
    }
end

-- The frame log (display_diag.c frame_watch) and the sound log (sound.c), each a line in Mods\mods.log every minute
-- of frames. The frames: their rate, the worst second's and the seconds under the setting's rate, and at once each
-- frame of 2 s or more (a stall). The sound: the channels and, for each sound, the plays it lost since the last
-- line. The script sees no game clock, so a paused game and the menus count too
local SLOW = ee.setting("frame_watch")   -- frames a second; 0 no frame log
local SOUND = ee.setting("sound_log") ~= "off"   -- (its "all", every play in the log, has no event here)
local STALL = 2000   -- milliseconds
local MINUTE = 60000

local minute = { number = 0, frames = 0, time = 0, worst = math.huge, slow = 0 }
local second = { frames = 0, time = 0 }
local lost = {}   -- a sound's plays dropped, replaced and paused as the last line counted them

local function frame_line()
    ee.log(("Age of AI: frames, minute %d: %.0f fps, worst second %.0f, %d s under %d fps"):format(minute.number,
        minute.frames * 1000 / minute.time, minute.worst, minute.slow, SLOW))
end

local function sound_line()
    local s = ee.sound.statistics()
    if not s then   -- the game plays no sound (sound off, or no device): said once, the log ends
        ee.log(("Age of AI: sound, minute %d: the game has no sound, no more sound lines"):format(minute.number))
        SOUND = false
        return
    end
    local grew = {}
    for id, n in pairs(s.samples) do
        local was = lost[id] or { dropped = 0, replaced = 0, paused = 0 }
        if n.dropped > was.dropped or n.replaced > was.replaced or n.paused > was.paused then
            grew[#grew + 1] = ("%d:%d/%d/%d of %d"):format(id, n.dropped - was.dropped, n.replaced - was.replaced,
                n.paused - was.paused, n.asked)
        end
        lost[id] = { dropped = n.dropped, replaced = n.replaced, paused = n.paused }
    end
    ee.log(("Age of AI: sound, minute %d: %d channels, %d in use; lost (id:dropped/replaced/paused of asked):%s")
        :format(minute.number, s.channels, s.in_use, #grew > 0 and " " .. table.concat(grew, ", ") or " none"))
end

if SLOW > 0 or SOUND then
    ee.on("frame_shown", function(milliseconds)
        if SLOW > 0 and milliseconds >= STALL then
            ee.log(("Age of AI: frames: a stall of %.1f s"):format(milliseconds / 1000))
        end
        second.frames, second.time = second.frames + 1, second.time + milliseconds
        if second.time >= 1000 then
            local rate = second.frames * 1000 / second.time
            minute.worst = math.min(minute.worst, rate)
            if rate < SLOW then minute.slow = minute.slow + 1 end
            second.frames, second.time = 0, 0
        end
        minute.frames, minute.time = minute.frames + 1, minute.time + milliseconds
        if minute.time >= MINUTE then
            minute.number = minute.number + 1
            if SLOW > 0 then frame_line() end
            if SOUND then sound_line() end
            minute.frames, minute.time, minute.worst, minute.slow = 0, 0, math.huge, 0
        end
    end)
end
