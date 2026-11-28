// [random_map]: the mod's own random map, "Age of AI" in the game's list of map types (engine/mapgen.c). The
// scenario editor's Create Map asks for these in a dialog when that type is chosen (engine/mapgen_dialog.c), which
// writes them back here, so does the game setup screen's Options button (engine/mapgen_button.c); a multiplayer game
// plays the host's (every PC makes the map itself: the host's Start sends them to every PC). Every key here is one of
// the map's options, a choice (the dialog's dropdown, a byte of the host's message): the section's rows are them
// (mapgen.c MG_OPT_FIRST .. MG_OPT_LAST); a group (a class) is a heading of the dialog's over its keys, its word
// map_group_<its name in snake_case> (language.eeai), and ageofai_config.exe's topic.
namespace ageofai.settings;

///
/// The "Age of AI" map type: the mod's own random maps. The scenario editor asks for these when you create such a
/// map, the game setup's Options button beside the map type too, and keeps what you chose here. In a multiplayer
/// game every player gets the host's.
/// The amounts: none, few (half as many as the map's size gives), normal, many (twice as many), lots (three times).
[section(45), title("Age of AI maps")]
class random_map
{
    enum map_layout_choice
    {
        /// two continents west and east, the sea between them running north to south, the players by turns on either
        two_continents,
        /// one continent for all, the sea round it: the players by turns round it
        one_continent,
        /// all players on one continent (the Old World, in the west), across the sea a larger and richer one nobody
        /// starts on
        old_new_world,
    }
    /// What the map is:
    map_layout_choice map_layout = map_layout_choice.two_continents;
    enum map_rotation_choice
    {
        /// as said above
        deg_0,
        /// the continents north and south (the Old World in the north)
        deg_90,
        /// the first continent in the east (the Old World in the east)
        deg_180,
        /// the continents south and north (the Old World in the south)
        deg_270,
        /// one of those, drawn from the map's seed
        random,
    }
    /// The layout turned clockwise - the land only: the north stays the colder (Climate zones):
    map_rotation_choice map_rotation = map_rotation_choice.random;
    enum map_land_choice
    {
        /// smaller continents, more sea
        small,
        /// as made so far
        normal,
        /// larger continents, a narrower sea between them
        large,
    }
    /// How large the land is:
    map_land_choice map_land = map_land_choice.normal;
    class Climate
    {
        enum map_climate_choice
        {
            /// snow and ice over half the map
            cold,
            /// more of the cold, less of the hot
            cool,
            /// cold in the far north, hot in the near south
            normal,
            /// more of the hot, less of the cold
            warm,
            /// desert, savanna and tropics over half the map
            hot,
        }
        /// The climate (the north of the map is the far end):
        map_climate_choice map_climate = map_climate_choice.normal;
        enum range_choice
        {
            /// the whole scale, cold to hot or dry to wet, by the zones and the weather
            wide,
            /// half of it, round the choice above: cold reaches temperate, never hot
            narrow,
            /// the choice above all over: cool and warm the temperate's cool or warm side (spruce or maple, snow lower or
            /// higher on the mountains); the rain differs only by the water and the mountains' rain shadow
            uniform,
        }
        /// How much the temperature varies over the map (the rain's the same below):
        range_choice map_climate_range = range_choice.wide;
        enum map_climate_zones_choice
        {
            /// cold in the far north, hot in the near south
            north_south,
            /// cold at both ends of the continents, hot along the middle of the map
            poles,
            /// no zones: warm and cold places mixed, wherever the weather has them
            mixed,
        }
        /// Where it is cold and where hot:
        map_climate_zones_choice map_climate_zones = map_climate_zones_choice.north_south;
        enum map_rain_choice
        {
            /// deserts, steppes and tundra where it is dry
            arid,
            /// drier than normal
            dry,
            /// dry and wet places by the weather and the water near them
            normal,
            /// wetter than normal
            wet,
            /// forest, tropics and taiga where it is wet
            lush,
        }
        /// How much rain falls:
        map_rain_choice map_rain = map_rain_choice.normal;
        /// How much the rain varies over the map - by the water and the mountains' rain shadow as much as ever:
        range_choice map_rain_range = range_choice.wide;
        enum map_biome_size_choice
        {
            /// warm and cold, dry and wet places a twentieth as large: many small ones
            tiny,
            /// a quarter as large
            small,
            /// some 80 tiles across (until 2026-11-28 the largest)
            normal,
            /// four times as large
            large,
            /// twenty times as large: a few wide ones, on the largest maps
            huge,
        }
        /// How large the biomes' patches are (the size of the weather's warm and cold, dry and wet places):
        map_biome_size_choice map_biome_size = map_biome_size_choice.normal;
    }
    // the amounts' one type, the section's for the six keys below (mapgen.c mg_options: 0, 0.5, 1, 2, 3 times)
    enum amount_choice { none, few, normal, many, lots }
    /// How many mountain ranges and plateaus:
    amount_choice map_mountains = amount_choice.normal;
    class Water
    {
        /// How many rivers (none: no lake has an outflow either):
        amount_choice map_rivers = amount_choice.normal;
        /// How many lakes:
        amount_choice map_lakes = amount_choice.normal;
        /// How many islands off the coasts:
        amount_choice map_islands = amount_choice.normal;
    }
    class Forests
    {
        /// How many forests away from the starts:
        amount_choice map_forests = amount_choice.normal;
        enum map_forest_rain_choice
        {
            /// dry land nearly bare (1 - 2 % of it under trees), the wet land thick with forest (13 - 20 %)
            strong,
            /// dry land with some forest (3 - 5 %), the wet land still the thickest (10 - 14 %)
            moderate,
            /// about as much forest whatever the rain (8 - 14 %) - the warmth alone says which trees
            even,
        }
        /// How much the rain decides where forests grow:
        map_forest_rain_choice map_forest_rain = map_forest_rain_choice.moderate;
        enum map_forest_size_choice
        {
            /// half as large, twice as many: woods and groves all over
            small,
            /// as made so far
            normal,
            /// twice as large, half as many: wide woods with open land between
            large,
        }
        /// How large a forest is (as much land under trees whatever its size):
        map_forest_size_choice map_forest_size = map_forest_size_choice.normal;
    }
    class Resources
    {
        /// How many gold, iron and stone mines away from the starts (on the land, at the mountains' feet, on plateaus):
        amount_choice map_mines = amount_choice.normal;
        // the game's own levels (the player 2026-11-28); food is forage patches, the metal gold and iron mines
        enum map_start_resources_choice
        {
            /// nothing of its own: only what the land has near it (an AI with no forage near stalls)
            nothing,
            /// a forage patch
            food,
            /// two forage patches, a gold and an iron mine
            food_metal,
            /// two forage patches, two gold and two iron mines, a stone mine
            standard,
            /// two forage patches, three gold and three iron mines, two stone mines (the game's island start)
            island,
        }
        /// What every start gets of its own where the land has less near it - with all but nothing also a grove, two
        /// more forests and a herd:
        map_start_resources_choice map_start_resources = map_start_resources_choice.standard;
    }
}
