// Age of AI on OpenEE64: THE DIPLOMACY SCREEN'S GLUE between his treaties and talk (dll/ai/treaty.c, dll/voice/chat.c,
// dll/screens/diplomacy.c's readers) and the Lua screen (openee64/diplomacy.lua). Included by ageofai.c after
// eeaimod.c: it reads his internal state as his own screen does. His screen is a form made in code on the UI's thread,
// which OpenEE64 has no way to make (scripts/build/openee64/dropped.tsv: eeuiemg_display_diplomacy_execute,
// dialog_back_init, ui_dialog_init); the Lua screen is the same screen on ee.ui, and this file its two ways to his C:
//
// INTO THE GAME, the treaties (lockstep): the screen's Propose, What would it take?, Accept, Reject and Declare war go
// out as the mod's command ds_treaty (ee.ui.send -> ee.command: run in a tick on every PC, the sender's player given by
// the game), whose handler writes them into the sender's MAILBOX - saved player properties declared here, DS_SLOTS
// treaties a player - and the tick's end hands each to treaty_msg_seen, as his own message (MOD_MSG_TREATY) did:
// every PC alike, at the same tick, in the players' and the slots' order. The command's player is the treaty's from,
// and its message slot the one treaty_msg_seen checks, so a PC speaks for its own player only, as with his message.
// Nothing of the screen's own (names, texts, sizes) reaches the treaty: only the numbers the command carried.
//
// OUT OF THE GAME, what the screen shows (this PC's alone): texts for the Lua screen (EEModHost::mPostText, the
// handler ee.ui.on_text), made at each frame shown (the graphics thread, under the world's read lock, the game paused
// or not) from what his screen read on the UI's thread - the talk with each player line by line as it grows, the
// answers to this PC's player, the state twice a second (DS_REFRESH_MS) and at once when a proposal or an answer
// changed. Only while [general] diplomacy_screen is on (his key: off by default, the game's own screen then).
// The texts' format: diplomacy.lua's reader (its "THE TEXTS"), a line a record, its fields between tabs.

#define DS_SLOTS 4   // a player's treaties waiting in the mailbox for the tick's end (more in one tick: dropped by Lua)

// the host's partners (api/main.cpp)
long ageofai_declare_player_whole(const char *name);
double ageofai_property_get(long field, long owner);
int ageofai_property_set(long field, long owner, double value);
void ageofai_post_text(const char *key, const char *text, long length);
int ageofai_on_frame_shown(void (*fn)(float));

// THE MAILBOX: per player and slot its op + 1 (0: empty), to, n and the items, each two wholes - kind | by << 8 | res
// << 16 | third << 24 and its amount (diplomacy.lua's ds_treaty command writes them)
internal long g_dg_op[DS_SLOTS], g_dg_to[DS_SLOTS], g_dg_n[DS_SLOTS], g_dg_item[DS_SLOTS][TREATY_ITEMS],
    g_dg_amount[DS_SLOTS][TREATY_ITEMS];
internal int g_dg_ready;   // every field declared

// the treaties waiting, handed to his message's handler and taken out (tick_end: the simulation's thread, every PC)
internal void dg_tick_end(void) {
    if (!g_dg_ready) return;
    for (int p = 1; p < 16; p++)
        for (int k = 0; k < DS_SLOTS; k++) {
            long op = (long)ageofai_property_get(g_dg_op[k], p);
            if (op <= 0) continue;
            ageofai_property_set(g_dg_op[k], p, 0);
            ee_player *pf = player_at(p);
            if (g_set.vanilla_compatible || !pf || op > TR_WAR + 1) continue;   // (his treaties are off: no message kind)
            struct treaty t;
            memset(&t, 0, sizeof t);
            long n = (long)ageofai_property_get(g_dg_n[k], p), to = (long)ageofai_property_get(g_dg_to[k], p);
            if (n < 0 || n > TREATY_ITEMS || to < 0 || to > 15) continue;
            t.from = (uint8_t)p, t.to = (uint8_t)to, t.n = (uint8_t)n, t.op = (uint8_t)(op - 1);
            for (int i = 0; i < n; i++) {
                uint32_t v = (uint32_t)(long)ageofai_property_get(g_dg_item[k][i], p);
                t.item[i].kind = (uint8_t)v, t.item[i].by = (uint8_t)(v >> 8), t.item[i].res = (uint8_t)(v >> 16);
                t.item[i].third = (uint8_t)(v >> 24);
                t.item[i].amount = (int32_t)(long)ageofai_property_get(g_dg_amount[k][i], p);
            }
            treaty_msg_seen((int)player_get_msg_id(pf), (const uint8_t *)&t, (int)sizeof t);
        }
}

// THE TEXTS. A text built in one buffer; a field's tabs and line ends made spaces (a name, a line of the talk)
internal struct { char *s; int n, cap; } g_dg_out;
internal void dg_put(const char *s) {
    for (; s && *s; s++) {
        if (g_dg_out.n + 2 > g_dg_out.cap) {
            int cap = g_dg_out.cap ? g_dg_out.cap * 2 : 16384;
            char *m = (char *)realloc(g_dg_out.s, (size_t)cap);
            if (!m) return;
            g_dg_out.s = m, g_dg_out.cap = cap;
        }
        g_dg_out.s[g_dg_out.n++] = *s == '\t' || *s == '\n' || *s == '\r' ? ' ' : *s;
    }
}
internal void dg_raw(const char *s) {   // a tab or a line's end between the fields
    int n = (int)strlen(s);
    if (g_dg_out.n + n + 1 > g_dg_out.cap) {
        int cap = (g_dg_out.cap ? g_dg_out.cap * 2 : 16384) + n;
        char *m = (char *)realloc(g_dg_out.s, (size_t)cap);
        if (!m) return;
        g_dg_out.s = m, g_dg_out.cap = cap;
    }
    memcpy(g_dg_out.s + g_dg_out.n, s, (size_t)n);
    g_dg_out.n += n;
}
internal void dg_num(long v) { char t[24]; snprintf(t, sizeof t, "%ld", v); dg_raw(t); }
internal void dg_send(const char *key) {
    ageofai_post_text(key, g_dg_out.s ? g_dg_out.s : "", g_dg_out.n);
    g_dg_out.n = 0;
}

// what this PC's screen was last given
internal struct {
    LONG talk_n[16];   // the talk's lines given, by player
    LONG ans[16], ask[16], pend, game;
    uint32_t at;       // os_ticks of the last state given (0: at the next frame)
    int me;            // the player it was for
} g_dg_seen;

// an item of a proposal to you as his card writes it: "Peace", "Khan: 500 Gold"
internal void dg_item_line(const struct treaty_item *it, int me) {
    char what[DS_TEXT];
    treaty_item_text(it, what, sizeof what);
    if (it->kind != TI_PEACE && it->kind != TI_ALLIANCE) {
        dg_put(it->by == me ? word("ds_you") : player_name(player_at(it->by)));
        dg_raw(": ");
    }
    dg_put(what);
}
// why an item of the palette can't be given now (ds_pal_why's: treaty_check of it alone, a tribute of 1 gold, its
// payment left to the offer's amount), NULL: it can
internal const char *dg_why(int me, int j, int kind, int by, int third) {
    if (kind == TI_VASSAL && !mod_ai(by)) return "ds_tr_r_vassal";
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.n = 1;
    int trib = ds_tribute(kind);
    struct treaty_item it = { (uint8_t)kind, (uint8_t)by, (uint8_t)(trib ? 5 : 0), (uint8_t)third, trib ? 1 : 0 };
    t.item[0] = it;
    const char *bad = treaty_check(&t);
    return bad && !strcmp(bad, "ds_tr_r_pay") ? NULL : bad;
}
internal void dg_why_line(int me, int j, const char *code, int kind, int by, int third) {
    const char *bad = dg_why(me, j, kind, by, third);
    if (!bad) return;
    dg_raw("w\t"); dg_num(j); dg_raw("\t"); dg_raw(code); dg_raw("\t"); dg_put(word(bad)); dg_raw("\n");
}

// the state (key ds_state), as his screen's refresh reads it: g (you, fixed teams, the treaties on), p (a player: out,
// its colour as the names show it, a mod's AI, a vassal, its lord, it proposes something to you, its name, its
// civilization), r (a player's relation towards each: 0 allied, 1 at war, 2 neutral), o (an AI's opinions, rounded),
// h (the header's line for a player), s (your relations and the tributes running), c and ci (a proposal to you and its
// items: kind, by, res, third, amount, its line), w (an item that can't be given now: why), d (war can be declared)
internal void dg_state(int me) {
    int np = nplayers();
    dg_raw("g\t"); dg_num(me); dg_raw("\t"); dg_num(TEAMS_LOCKED ? 1 : 0); dg_raw("\t"); dg_num(g_set.vanilla_compatible ? 0 : 1);
    dg_raw("\n");
    for (int j = 1; j < np; j++) {
        ee_player *pj = player_at(j);
        if (!pj) continue;
        int out = is_out(pj);
        float rgb[3] = { 0.5f, 0.5f, 0.5f };
        if (!out) ds_readable((const float *)player_color_at(pj), rgb);
        struct treaty in;
        char t[64];
        dg_raw("p\t"); dg_num(j); dg_raw("\t"); dg_num(out);
        snprintf(t, sizeof t, "\t%.3f\t%.3f\t%.3f\t", rgb[0], rgb[1], rgb[2]);
        dg_raw(t);
        dg_num(mod_ai(j)); dg_raw("\t"); dg_num(is_vassal(j)); dg_raw("\t"); dg_num(g_lord[j]); dg_raw("\t");
        dg_num(ds_incoming(j, &in, NULL, 0)); dg_raw("\t");
        dg_put(player_name(pj)); dg_raw("\t");
        const char *civ = player_civ(pj);
        dg_put(civ ? civ : ""); dg_raw("\n");
        dg_raw("r\t"); dg_num(j); dg_raw("\t");
        for (int k = 0; k < 16; k++) { char d[2] = { (char)('0' + relation_of(j, k)), 0 }; dg_raw(d); }
        dg_raw("\n");
        if (mod_ai(j)) {
            dg_raw("o\t"); dg_num(j);
            for (int k = 0; k < 16; k++) { dg_raw(k ? "," : "\t"); dg_num(ds_round(g_opinion[j][k])); }
            dg_raw("\n");
        }
        // the header's line (ds_header_fill's): its civilization, you / defeated / the relation, a lord or vassal,
        // its opinion of you
        char line[DS_TEXT * 2], part[DS_TEXT];
        int o = 0;
        line[0] = 0;
#define DG_PART(...) do { snprintf(part, sizeof part, __VA_ARGS__); if (part[0] && o < (int)sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, "%s%s", o ? "  \xB7  " : "", part); } while (0)
        DG_PART("%s", civ ? civ : "");
        if (j == me) DG_PART("%s", word("ds_you"));
        else if (out) DG_PART("%s", word("defeated"));
        else {
            char rel[64];
            ds_relation(rel, sizeof rel, me, j);
            DG_PART("%s", rel);
            if (me && g_lord[j] == me && is_vassal(j)) DG_PART("%s", word("your_vassal"));
            else if (me && g_lord[me] == j && is_vassal(me)) DG_PART("%s", word("your_lord"));
            else if (is_vassal(j) && player_at(g_lord[j])) DG_PART("%s: %s", word("vassal"), player_name(player_at(g_lord[j])));
            char op[DS_TEXT];
            ds_opinion(op, sizeof op, j, me);
            if (op[0]) DG_PART("%s: %s", word("ds_opinion"), op);
        }
#undef DG_PART
        dg_raw("h\t"); dg_num(j); dg_raw("\t"); dg_put(line); dg_raw("\n");
        if (j == me) continue;
        // a proposal to you: his card's head and lines, the items as shown (answered as shown); none from one out
        char head[DS_TEXT];
        int kind = out ? 0 : ds_incoming(j, &in, head, sizeof head);
        if (kind) {
            dg_raw("c\t"); dg_num(j); dg_raw("\t"); dg_num(kind); dg_raw("\t"); dg_put(head); dg_raw("\n");
            for (int i = 0; i < in.n; i++) {
                const struct treaty_item *it = &in.item[i];
                dg_raw("ci\t"); dg_num(j); dg_raw("\t");
                dg_num(it->kind); dg_raw(","); dg_num(it->by); dg_raw(","); dg_num(it->res); dg_raw(",");
                dg_num(it->third); dg_raw(","); dg_num(it->amount); dg_raw("\t");
                dg_item_line(it, me);
                dg_raw("\n");
            }
        }
        // the palette's items that can't be given now: resources given by you, asked of it, peace, an alliance, its
        // vassalage, war on each other player declared by you (m) or by it (t); a player out too (all grey, his)
        if (me >= 1) {
            dg_why_line(me, j, "give", TI_TRIBUTE, me, 0);
            dg_why_line(me, j, "ask", TI_TRIBUTE, j, 0);
            dg_why_line(me, j, "peace", TI_PEACE, me, 0);
            dg_why_line(me, j, "alliance", TI_ALLIANCE, me, 0);
            dg_why_line(me, j, "vassal", TI_VASSAL, j, 0);
            for (int k = 1; k < np; k++) {
                ee_player *pk = player_at(k);
                if (!pk || is_out(pk) || k == me || k == j) continue;
                char code[16];
                snprintf(code, sizeof code, "war%d_m", k);
                dg_why_line(me, j, code, TI_WAR, me, k);
                snprintf(code, sizeof code, "war%d_t", k);
                dg_why_line(me, j, code, TI_WAR, j, k);
            }
            if (ds_can_declare(j)) { dg_raw("d\t"); dg_num(j); dg_raw("\n"); }
        }
    }
    // you: your relations, your lord and vassals, the tributes running (ds_self_fill's lines, before their wrapping)
    if (me >= 1) {
        char line[DS_TEXT];
        static const int rels[3] = { REL_ALLIED, REL_NEUTRAL, REL_ENEMY };
        static const char *const titles[3] = { "ds_allied_with", "ds_neutral_with", "ds_at_war_with" };
        for (int i = 0; i < 3; i++) { ds_who(line, sizeof line, titles[i], me, rels[i]); dg_raw("s\t"); dg_put(line); dg_raw("\n"); }
        if (is_vassal(me) && player_at(g_lord[me])) {
            snprintf(line, sizeof line, "%s: %s", word("your_lord"), player_name(player_at(g_lord[me])));
            dg_raw("s\t"); dg_put(line); dg_raw("\n");
        }
        for (int k = 1; k < 16; k++)
            if (k != me && g_lord[k] == me && is_vassal(k) && player_at(k)) {
                snprintf(line, sizeof line, "%s: %s", word("your_vassal"), player_name(player_at(k)));
                dg_raw("s\t"); dg_put(line); dg_raw("\n");
            }
        int head = 0;
        for (int k = 0; k < TREATY_PAYS; k++) {
            if (!g_tr_pay[k].left || (g_tr_pay[k].from != me && g_tr_pay[k].to != me)) continue;
            if (!head++) { dg_raw("s\t"); dg_put(word("ds_tr_running")); dg_raw("\n"); }
            ee_player *pf = player_at(g_tr_pay[k].from), *pt = player_at(g_tr_pay[k].to);
            snprintf(line, sizeof line, "  %s -> %s: %d %s (%d %s)", g_tr_pay[k].from == me ? word("ds_you") : pf ? player_name(pf) : "?",
                     g_tr_pay[k].to == me ? word("ds_you") : pt ? player_name(pt) : "?", g_tr_pay[k].amount,
                     word(k_tr_res[g_tr_pay[k].res & 7]), g_tr_pay[k].left, word("ds_min_left"));
            dg_raw("s\t"); dg_put(line); dg_raw("\n");
        }
    }
    dg_send("ds_state");
}

// a line of the talk with player j as his timeline writes it (ds_chat_fill's): "name: text", between two others
// "name -> name: text", the mod's own lines as they are (key ds_talk: j, 1 for the mod's grey line, the text)
internal void dg_talk_line(int j, const struct talk_line *l, int me) {
    ee_player *pf = l->from != TALK_SYSTEM ? player_at(l->from) : NULL, *pt = l->to ? player_at(l->to) : NULL;
    char text[TALK_LEN];
    memcpy(text, l->text, sizeof text);
    text[sizeof text - 1] = 0;
    dg_num(j); dg_raw("\t"); dg_num(l->from == TALK_SYSTEM); dg_raw("\t");
    if (l->from != TALK_SYSTEM) {
        dg_put(pf ? player_name(pf) : "?");
        if (pt && l->to != me && l->from != me && l->to != l->from) { dg_raw(" -> "); dg_put(player_name(pt)); }
        dg_raw(": ");
    }
    dg_put(text);
    dg_send("ds_talk");
}

// at each frame shown (the graphics thread): what changed given to the Lua screen
internal void dg_frame_shown(float ms) {
    (void)ms;
    if (!g_set.diplomacy_screen) return;
    int me = own_player();
    if (me < 1 || me > 15 || !player_at(me)) { g_dg_seen.me = 0; return; }
    if (me != g_dg_seen.me || g_dg_seen.game != g_tr_game) {   // another game, another player: the screen anew
        memset(&g_dg_seen, 0, sizeof g_dg_seen);
        g_dg_seen.me = me, g_dg_seen.game = g_tr_game;
        for (int j = 0; j < 16; j++) g_dg_seen.ans[j] = g_tr_answer[me][j].seq, g_dg_seen.ask[j] = g_tr_answer[me][j].ask_seq;
        dg_send("ds_game");
    }
    // the talk, line by line (at most 48 a frame: the host keeps 256 texts waiting for the Lua)
    int budget = 48;
    for (int j = 1; j < 16 && budget > 0; j++) {
        const struct talk_log *t = &g_talk_with[j];
        LONG n = t->n;
        if (n < g_dg_seen.talk_n[j]) {   // a new talk (a game started or loaded): its lines anew
            g_dg_seen.talk_n[j] = 0;
            dg_num(j);
            dg_send("ds_talk_reset");
        }
        if (g_dg_seen.talk_n[j] < n - TALK_LINES) g_dg_seen.talk_n[j] = n - TALK_LINES;
        for (; g_dg_seen.talk_n[j] < n && budget > 0; g_dg_seen.talk_n[j]++, budget--)
            dg_talk_line(j, &t->line[g_dg_seen.talk_n[j] % TALK_LINES], me);
    }
    // the answers to your proposals and asks (ds_tr_answers' reading): j, 1 an ask's, accepted, its price and resource,
    // the text
    int changed = 0;
    for (int j = 1; j < 16; j++) {
        LONG a = g_tr_answer[me][j].seq, q = g_tr_answer[me][j].ask_seq;
        for (int ask = 0; ask < 2; ask++) {
            if ((ask ? q : a) == (ask ? g_dg_seen.ask[j] : g_dg_seen.ans[j])) continue;
            if (ask) g_dg_seen.ask[j] = q; else g_dg_seen.ans[j] = a;
            dg_num(j); dg_raw("\t"); dg_num(ask); dg_raw("\t"); dg_num(g_tr_answer[me][j].accepted); dg_raw("\t");
            dg_num(ask ? g_tr_answer[me][j].price : 0); dg_raw("\t"); dg_num(g_tr_answer[me][j].res); dg_raw("\t");
            dg_put(g_tr_answer[me][j].text);
            dg_send("ds_answer");
            changed = 1;
        }
    }
    uint32_t now = os_ticks();
    if (changed || g_dg_seen.pend != g_tr_pend_seq || !g_dg_seen.at || now - g_dg_seen.at >= DS_REFRESH_MS) {
        g_dg_seen.pend = g_tr_pend_seq;
        g_dg_seen.at = now ? now : 1;
        dg_state(me);
    }
}

// from EEModMain (api/main.cpp), after ageofai_start: the mailbox's properties declared, the two handlers in. Always,
// whatever this PC's keys: the saved properties are the same on every PC
void ageofai_diplomacy_start(void) {
    char name[32];
    int ok = 1;
    for (int k = 0; k < DS_SLOTS; k++) {
        snprintf(name, sizeof name, "ds_m%d_op", k + 1), ok &= (g_dg_op[k] = ageofai_declare_player_whole(name)) >= 0;
        snprintf(name, sizeof name, "ds_m%d_to", k + 1), ok &= (g_dg_to[k] = ageofai_declare_player_whole(name)) >= 0;
        snprintf(name, sizeof name, "ds_m%d_n", k + 1), ok &= (g_dg_n[k] = ageofai_declare_player_whole(name)) >= 0;
        for (int i = 0; i < TREATY_ITEMS; i++) {
            snprintf(name, sizeof name, "ds_m%d_i%d", k + 1, i + 1), ok &= (g_dg_item[k][i] = ageofai_declare_player_whole(name)) >= 0;
            snprintf(name, sizeof name, "ds_m%d_a%d", k + 1, i + 1), ok &= (g_dg_amount[k][i] = ageofai_declare_player_whole(name)) >= 0;
        }
    }
    g_dg_ready = ok;
    if (!ageofai_on_tick_end(dg_tick_end)) ok = 0;
    if (!ageofai_on_frame_shown(dg_frame_shown)) ok = 0;
    if (g_log) fprintf(g_log, "# diplomacy screen (OpenEE64): the mailbox and its handlers %s\n", ok ? "in" : "NOT all in");
}
