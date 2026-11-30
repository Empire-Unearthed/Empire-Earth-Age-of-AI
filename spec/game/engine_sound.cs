[c_type("void")]
unsafe struct SEMixer
{
    [offset(0xB0), found(c)]
    block spim;
}

[c_type("ee_sample")]
unsafe struct SESample
{
    [offset(0x24), found(c)]
    int32 channel;
}

unsafe struct ee_sound_cat
{
    [offset(0x0), found(c)]
    float32 share;

    [offset(0x4), found(c)]
    int32 max;

    [offset(0x8), found(c)]
    int32 used;

    [offset(0xC), found(c)]
    int32 priority;
}

[c_type("ee_sound_node")]
unsafe struct SESMInstanceNode
{
    [offset(0xC), found(c)]
    int32 id;

    [offset(0x1C), found(c)]
    int32 channel;

    [offset(0x20), found(c)]
    SESample* sample;
}

/// a sound of the data (a dbsounds.dat record; vtable AoC 0x43F7C0 in the reconstruction): its loudness, the sound
/// manager's sample it plays (Play's id - not the record's number), whether it loops. The animations' sounds
/// (0x53BFA4) play the sample at their loudness, queued as it loops
[c_type("ee_sound_obj")]
unsafe struct EESoundObject
{
    [offset(0x14), found(c)]
    float32 volume;

    [offset(0x18), found(c)]
    uint32 sample;

    /// its uses (load_media's count): 0 its sample not loaded yet - sample then 0, another sound's
    [offset(0x28), found(c)]
    uint32 uses;

    [offset(0x2C), found(c)]
    uint8 looping;

    /// EEMedia's LoadMedia (the reconstruction's vf1): under the media's lock, at its first use its sample loaded into
    /// the sound manager (sample), every use counted; 0, or 9 when there is no such sample
    [address((ee)0x004D49A6, (aoc)0x004DA7E6)]
    extern int32 load_media();
}

[c_type("ee_sound_mgr")]
unsafe struct SESoundManager
{
    [offset(0x24), found(c)]
    SESMInstanceNode** slots;

    [offset(0x34), found(c)]
    uint8* paused_begin;

    [offset(0x54), found(c)]
    ee_sound_cat** cats_begin;

    [offset(0x70), found(c)]
    ee_mixer* mixer;

    [offset(0x88), found(c)]
    uint32 channels;
}

/// engine_sound's data of the game, places in its code and numbers
static unsafe class engine_sound
{
    /// SESoundManager::Play(id, vol, pan, pitch, bool queue, char *) -> id or -1
    [import_slot("Low-Level Engine.dll", "?Play@SESoundManager@@QAEKKMMM_NPAD@Z")]
    [address((ee)0x008232D0, (aoc)0x008372CC)]
    static block iat_snd_play;

    /// SESoundManager::PlayAndReturnReferencedNode(same) -> node or NULL
    [import_slot("Low-Level Engine.dll", "?PlayAndReturnReferencedNode@SESoundManager@@QAEPAVSESMInstanceNode@@KMMM_NPAD@Z")]
    [address((ee)0x008233EC, (aoc)0x00837380)]
    static block iat_snd_playref;

    [import_slot("Low-Level Engine.dll", "?SetMaxChannels@SESoundManager@@QAEJK@Z")]
    [address((ee)0x00823AD4, (aoc)0x00837AC4)]
    static block iat_snd_setmaxch;

    /// SEConductor::SetMusicFolder(const UWideString &) -> 0 (keseOK) or an error: none when the folder has no music
    [import_slot("Low-Level Engine.dll", "?SetMusicFolder@SEConductor@@QAEJABVUWideString@@@Z")]
    [address((ee)0x00823ADC, (aoc)0x00837ACC)]
    static block iat_set_music_folder;

    /// the sound's start's call of it (call [import]), an ESVerify of its result after it (Empire Earth.cpp line 1956
    /// in AoC: the game stops at a breakpoint). The 2017 update hands it a folder of its own install; AoC "%s%s%s" of
    /// the original game's registry values (HKCU\Software\SSSI\Empire Earth "Installed From Volume", "... Directory",
    /// upper-cased) and "Data\Music\" - a stale install path there stopped AoC at its start
    [address((ee)0x00538594, (aoc)0x005436F1)]
    static code call_set_music_folder;

    /// the data's sounds (EESoundObject *), a vector - its first and past-the-last element (+4): dbsounds.dat's records
    /// in the file's order, a record's index its second number (the data's "Sound ID" the units name: 37 "Explosion",
    /// 8 "Flare"); read by the game's Get (0x405A58, AoC 0x40525D: NULL past the end) - the reconstruction's
    /// gSoundObjects
    [address((ee)0x008D1F7C, (aoc)0x008E867C)]
    static block sound_objects;

    /// Miles Sound System Mixer.dll: its channels, a vector of 8 bytes each
    [value(0x52AC)]
    static uint32 rva_mix_channels;

    /// int: the most channels it gives
    [value(0x5320)]
    static uint32 rva_mix_max_channels;

    /// the output rate its startup opens the driver with: AIL_open_digital_driver(22050, 16 bits, 2 channels, 1)'s
    /// push imm32 (6A 01 6A 02 6A 10 68 22 56 00 00 at 0x125B - both builds' mixers)
    [value(0x1262)]
    static uint32 rva_mix_rate;
}

/// the game's functions engine_sound.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class engine_sound_functions
{
    /// cdecl(volume, point, out volume, out pan, out pitch, range): a sound's volume, pan and pitch at a point of the map
    /// (x, y, z) as the local player hears it - 0 on a tile the player hasn't explored or off the map, fainter by its
    /// place on the screen (0x53C193) - for the sound manager's Play after it; a unit's sounds (EEUnitClass vf11
    /// 0x61E737, the animations' 0x53BFA4) pass a range of 4, the rain (EEE3DRain vf29 0x4EE494, AoC 0x4F80E8) its
    /// size x 5
    [address((ee)0x0062ECD1, (aoc)0x006449CA), cdecl]
    static extern void sound_at(float32 vol, float32* pos, float32* out_vol, float32* out_pan, float32* out_pitch, float32 range);
}
