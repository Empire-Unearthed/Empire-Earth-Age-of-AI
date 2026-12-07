// [patches]: fixes of the game's own behaviour - what it does wrong or can't have meant (an overflow, a unit stuck for
// good, a change of Art of Conquest's that misfired), or one build's fix carried to the other. Nothing new: a patch
// plays the game as it was meant to, so each is on by default even where a test shows no gain, and each can be set
// back to the original. The mod's own changes of how the game plays (movement, combat, the AI) are in [general] and
// the AI's sections.
namespace ageofai.settings;

///
[section(15), title("Game fixes")]
class patches
{
    /// Sight counts: a map tile counts the units that see it in one byte, so with more than 254 units seeing it the
    /// count wrapped - the tile took itself for unexplored, and it and everything on it (units, trees) blinked out in
    /// big armies. 1 = the whole count kept (up to 65000); 0 = the original
    [advanced, title("Sight counts over 254 units"), vanilla(false)]
    bool sight_counts = true;
    /// Turn fix: Art of Conquest's fix brought back - units that turn with momentum (ships, helicopters, tanks ...)
    /// stop on their heading instead of swinging past it and back. 0 = the original
    [title("Turn fix (from Art of Conquest)"), target(ee), vanilla(false)]
    bool turn_fix = true;
    /// Data order in The Art of Conquest: AoC takes what it didn't change from Empire Earth's folder, and the game
    /// looked in both folders' loose files before either archive - a loose file in Empire Earth's Data folder
    /// (a tweaked dbworld.dat ...) beat AoC's own data, and AoC read tables shorter than its own (units with no
    /// reload). 1 = AoC's files first, loose or packed, then Empire Earth's; 0 = the original
    [advanced, title("Data order in Art of Conquest"), target(aoc), vanilla(false)]
    bool aoc_data_order = true;
    enum reload_choice
    {
        /// each game its own
        game,
        /// Empire Earth's: the whole reload every time
        ee,
        /// Art of Conquest's: a random 80..120% of the reload each time
        aoc,
    }
    /// Reload: how long a unit waits between two attacks. Empire Earth waits the unit's whole reload, The Art of
    /// Conquest a random 80..120% of it (the same on average, but shots and blows don't come in step). Either game
    /// can play the other's. In multiplayer every player needs the same setting:
    [title("Reload"), vanilla("game")]
    reload_choice reload = reload_choice.game;
    /// Overseas mines: on a water map the game puts idle citizens on a boat to a mine elsewhere, but took any free
    /// mine for it - mostly one at home; the boat rarely came and they stood idle meanwhile. Only a mine on another
    /// island, as Art of Conquest fixed it (the AI's citizens). 0 = the original
    [title("Overseas mines (from Art of Conquest)"), target(ee), vanilla(false)]
    bool overseas_mines = true;
    /// Queue refunds: an order a building can no longer make when its turn comes (the unit gone obsolete, no longer
    /// available) is taken out of its queue and its price given back - except the last such order of the queue,
    /// whose price was lost (both games). 1 = that one is refunded too. In multiplayer every player needs the same
    /// setting. 0 = the original
    [title("Refund the last order of a queue"), vanilla(false)]
    bool queue_refund = true;
    /// Herds keep their young: a herd keeps one of the map's areas (the game's own division of the land) and takes
    /// a newborn only in it - but it kept the area of whichever animal joined it last, so a herd whose animals
    /// stood in another area refused all its young: each was a new herd, that bred up to its own size, while the
    /// old one stayed short and had the next. Such a spot gathered herd after herd of one kind - 82 deer in 16
    /// herds by the map's edge after two hours. 1 = a herd's area is the one most of its animals stand in, set again
    /// before each of its turns; 0 = the original. In multiplayer every player needs the same setting
    [title("Herds keep their young"), vanilla(false)]
    bool herd_area = true;
    /// Improved walls: walls stand on the ground and meet each other properly. A wall piece stood flat at the height of
    /// one corner of its tile, so on a hill one end floated and the other sank into the ground, and neighbours at other
    /// heights stuck out of each other in steps (the game's own sloped pieces fit one steepness and were hardly ever
    /// chosen): each piece now leans along its length onto the ground under its two ends (its sides stay upright;
    /// barbed wire leans across the slope too), fitted again when a gate is laid into it, its era's upgrade comes or
    /// the ground under it changes (the scenario editor). Its parts below: where posts stand (wall_joins), the walls a
    /// game starts with (wall_start_fit). In multiplayer every player needs the same setting. 0 = the original
    [title("Improved walls"), vanilla(false)]
    bool improved_walls = true;
    /// Wall skirts: below every wall piece its era's tower foundation reaches a tile's height down into the ground, so
    /// a piece over falling ground (an end floating on a hill, the far side of a slope) shows no gap under it - with
    /// improved_walls or without. Only the picture (the pieces' models). 0 = the original
    [advanced, title("Wall skirts"), local]
    bool wall_skirts = true;
    /// Wall building preview: a wall being dragged out is previewed on the tiles it will be built on - the game's preview
    /// followed the mouse's line a tile a step, the wall itself is laid along another line and carried on into a wall of
    /// its kind it meets, so a slanted wall was built on other tiles than shown. With improved_walls its pieces are shown
    /// fitted and joined as they will stand. Only the picture. 0 = the original
    [advanced, title("Wall building preview"), local]
    bool wall_build_preview = true;
    /// Wall joins (with improved_walls): the game put a round post at the end of every stretch of wall it laid and
    /// beside every joint, so a wall drawn on from another had two posts side by side, walls crossing or meeting
    /// three or four in a cluster, and a post stood between a wall and the tower or gate it ran into. A post now
    /// stands only where a wall ends, turns or branches: a wall runs on through, and into a tower or a gate. Set
    /// when a wall or a gate is built; a destroyed wall's gap stays open. In multiplayer every player needs the
    /// same setting. 0 = the original
    [advanced, title("Wall joins"), vanilla(false)]
    bool wall_joins = true;
    /// Walls a game starts with (with improved_walls): a scenario's walls (made without the mod, or with these settings
    /// off) and a game's saved before are fitted and joined at the game's start, as if built with them. 0 = they stay
    /// as they were made; walls built in the game are fitted, and an old one a new one is drawn onto with it. In the
    /// scenario editor 1 has every wall looked at whenever walls change there, 0 only those around the change.
    /// In multiplayer every player needs the same setting
    [advanced, title("Fit the walls a game starts with"), vanilla(false)]
    bool wall_start_fit = true;
    /// Buildings on slopes: some buildings lean with the ground under them (the AA guns), but one built in a game
    /// stood level, its legs in the hill on one side and in the air on the other, and the scenario editor leaned
    /// one only forward and back (on a hill falling sideways it sank in and floated) or, turned, stood it level.
    /// Now they lean with the ground both ways wherever they are built or placed, and a scenario's are mended at its
    /// start. Farms, mines, forage bushes and the ambient objects (debris, rocks, bones, wrecks, plants) stood
    /// level too: they now follow the slope under them, their upright parts kept upright. In multiplayer every
    /// player needs the same setting. 0 = the original
    [title("Objects on slopes"), vanilla(false)]
    bool building_lean = true;
    /// Drawing many units: for every object it drew, the game searched the whole list of what it had drawn so far
    /// (one on several tiles is met again), and for every unit drawn it made and freed sixteen empty lists while
    /// counting another user of the unit's pictures - with thousands of units on the screen a good share of every
    /// frame. 1 = the list looked up, the user counted directly; 0 = the original
    [advanced, title("Drawing many units"), local]
    bool draw_many_units = true;
    /// Interface redraw: with the hardware T&L renderer the game left unset whether the screen keeps its picture
    /// between frames, so in some games (by chance, at every start) it redrew the whole interface every frame - its
    /// bars and their text - instead of only what changed: a third slower on a big map. 1 = only what changed, as
    /// with the other renderer; 0 = the original
    [advanced, title("Interface redrawn only where it changed"), local]
    bool interface_redraw = true;
}
