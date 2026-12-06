// [autotest]: the test ini's own knobs (ageofai_autotest.ini, run_test.ps1): not in ageofai.ini
namespace ageofai.settings;

[section(0), title("Tests"), test]
class autotest
{
    /// a headless test game draws without the effects that hold the graphics card's memory (shadows, ambient occlusion,
    /// transparency, reflection, silhouettes, smoothing) until the control pipe first asks for a picture - shot,
    /// record, camtrace, picture, shadows, water (engine/render.c A TEST'S LEAN PICTURE); 0: the full picture from the
    /// start (a measurement of the renderer)
    bool lean_graphics = true;
    bool aim_hits = true;
    [range(0, 1000000)]
    int aim_log = 0;
    bool order_log = false;
    /// the AI's fronts (ai/fronts.c: territory, border, each front's width, threat, value, share) every 5 minutes
    bool fronts_log = false;
    /// the map's territories (game/territory.c): each one's tiles, borders, neighbours and what stands there, every 5 minutes
    bool territories_log = false;
    [range(100, 300)]
    int route_weight = 100;
    [range(-1, 7)]
    int formation_kind = -1;
    int citizen_train_ms = 28000;
    int citizen_queue = 0;
    bool navy_fleet_boats = true;
    bool navy_fleet_coast = true;
    int navy_fleet_raid = 130;
    /// the landings across the sea (ai/landing.c; the game's computer player on - with it off the pushes across take
    /// their place): 0 = none, for a test that wants the map quiet
    bool landing = true;
    bool landing_flag = false;
    bool landing_knows_map = false;
    bool landing_trace = false;
    int transport_log = 0;
}
