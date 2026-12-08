/// an AI town or resource zone
unsafe struct ee_zone
{
    /// .. +0xC its sites (ee_unit *)
    /// port_check: 139 reads in the paired zone code, AoC the same
    [offset(0x8), found(c)]
    void** sites_begin;

    /// the end of sites_begin's vector: site 0x4886F2 counts (it - sites_begin) >> 2
    [offset(0xC), found(c)]
    void** sites_end;

    /// a drop site serves it
    /// port_check: 52 reads in the paired zone code, AoC the same
    [offset(0x14), found(c)]
    int32 drop;

    /// port_check: 16 reads in the paired zone code, AoC the same
    [offset(0x18), found(c)]
    uint8 active;

    /// thiscall(zone, type) -> first site of that type with amount > 0
    [address((ee)0x004886F2, (aoc)0x0048D065)]
    extern EEUnit* site(int32 kind);
}

/// a player's town (RTTI EETown, an EEAIArea of kind 5): an area round buildings of the player that stand together,
/// EEPlayer.towns - made by 0x554F11 for a finished building no town takes (game_new(0x9C), then the constructor
/// 0x4A67A5: the player, an id from the game's town counter 0x918E6C, the kind at +0x64). Its id is what a training
/// request's zone names: ee_unit_mgr.train keeps the producers whose town (EEComplexUnit.town) has it
[size(0x9C), c_type("ee_town"), vtable((ee)0x00827DA8, (aoc)0x0083C57C)]
unsafe struct EETown
{
    /// the constructor's first argument: the player 0x554F11 runs for
    [offset(0x68), found(c)]
    EEPlayer* player;

    /// the constructor's second argument, the town counter 0x918E6C counted on first: one town's alone (the request's
    /// zone, ee_unit_mgr.train 0x4902DC compares it; 0x4751F1 looks a town up by it)
    [offset(0x74), found(c)]
    int32 id;
}

/// the game's functions zone.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class zone_functions
{
}
