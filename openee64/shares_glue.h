// Age of AI on OpenEE64: THE INCOME SHARES TAKEN AT THE TICK'S END (dll/ai/treaty.c INCOME SHARES). Retail takes a
// share off each load in the stock add's hooks (econ.c hook_add_resource, hook_stock_add), knowing a load gathered by
// the call's return address (game/api/player.c stock_add_gathered: the deposit's, a mining building's). OpenEE64's
// deposit (EEDepositLoad) and mining building (EEUCMiningBuilding::Update) are no overrides and a human's stock add
// (EEPlayer::AddResource) is inline: here what each player gathered is read from the game's statistics, which
// EEDepositLoad books with the amount it adds (api/player.cpp ageofai_gathered_of), and what grew since the last
// tick's end goes to his share_taken as one load, with the one return address stock_add_gathered answers
// (api/player.cpp ageofai_gathered_ret). share_taken books it as his (gathered, part, rest, paid: saved in his
// g_tr_share), hands each taker its part through the stock add, and the giver's stock gives up what was taken - the
// stock add with the amount negative (a computer player's through hook_add_resource, which passes it on as it is).
// His carried parts make the sums those of load by load; a tick's loads are one load here. Every PC alike: the
// statistics are the simulation's, read on its thread at the same tick (tick_end), in the players' and the
// resources' order. Included by ageofai.c after eeaimod.c (share_taken and his names are its unit's).
// Not as on retail: a mining building's yield is booked in no statistic and is shared by none; Art of Conquest's
// robotic farm books its food as gathered (EEUCBuilding) and is shared; a trigger that raises a gathered statistic
// is shared (one that lowers it is not); the giver holds the whole load until the tick's end (what it spends meanwhile
// can take its stock below 0 there, for at most the share of that tick's loads: the game queues nothing until a load
// brings it back), and the AI's own books of its income (hook_add_resource: the resource manager's but the stock
// add's, metal.c, the budgets) count it whole.

// the layer's partners (api/player.cpp)
extern const char ageofai_gathered_ret;
unsigned ageofai_gathered_of(ee_player *pl, int res);

internal uint32_t g_sh_seen[16][7];   // [player][res]: its gathered statistic as last read (the last tick's end)

// the statistics as they are at a game's start (api/world.cpp, after his game start: a loaded game's are the save's,
// as they were at the tick's end before it was saved) - nothing before is anyone's income
void ageofai_shares_game_start(void) {
    for (int p = 1; p < 16; p++) {
        ee_player *pl = player_at(p);
        for (int r = 2; r < 7; r++) g_sh_seen[p][r] = pl ? ageofai_gathered_of(pl, r) : 0;
    }
}

// the tick's end (api/player.cpp patch_human_stock_add registers it before his step's end and safe point)
void ageofai_shares_tick_end(void) {
    for (int p = 1; p < 16; p++) {
        ee_player *pl = player_at(p);
        for (int r = 2; r < 7; r++) {
            uint32_t now = pl ? ageofai_gathered_of(pl, r) : 0, was = g_sh_seen[p][r];
            g_sh_seen[p][r] = now;
            if (!pl || now <= was || now - was > 0x7FFFFFFFu) continue;   // (lowered: a trigger's, no income)
            int got = (int)(now - was), left = share_taken(pl, r, got, &ageofai_gathered_ret);
            if (left < got) player_stock_add(pl, r, left - got);
        }
    }
}
