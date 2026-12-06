// THE TRANSPARENCY ([display] unit_transparency; the pipe: picture oit on | off). Art of Conquest's crystals and
// glass are textures half see-through over their whole face, not only at an edge: the soft edges (render_frame.c rf_edges)
// draw what is see-through of a texture after everything solid, without writing the depth and in the list's order - right
// for a ladder's rails, a few pixels wide, wrong for a crystal: inside one cluster's mesh and between clusters the later
// faces covered the earlier whichever stood in front (the player, 2026-11-23: "many materials in aoc make use of half
// trancparency, wich look quite bad witout sorting"). Sorting wouldn't do: a cluster is one draw, and triangles sorted
// every frame cost what the units' own draw saved. So a draw of such a texture (oit_glass, measured at its upload), or of
// a see-through material (a unit fading out), has its see-through part - by the texture's alpha and the material's
// (rf_edges parts 3 and 4) - go into lists, one a pixel: its colour, its alpha and how far it lies, in any order; at the
// soft edges' place one pass sorts each pixel's list by the distance and lays its layers over the scene, the front one
// over the next and so on (render_3d.c psoit, poitc). First it was two sums (McGuire and Bavoil 2013), the layers' order
// only in a weight falling with the distance: near the camera a crystal counted for much more than the one behind it, a
// little farther back, where both are about as far, for the same - their mean in front (the player, 2026-12-03: "being
// close it looks properly in front, going back just a bit and it fades into a mixup of transparent objects behind it").
// Layers nobody sees aren't listed: a pass before multiplies what the layers let through by steps of the distance, and one
// behind steps that let nothing through stays out. At the horizon of a big map hundreds of crystals stand behind each
// other: with all of them listed the pass read the first 256 of a list, the nearest crystal not always among them (the
// player, 2026-12-03: "the sorting fails sometimes", a ragged strip of far crystals over the near ones).
// The lists' room is OIT_ROOM_PIXEL layers for every pixel of the screen, made at the first batch, and doubled while what
// a pass needed, read back a few frames later, is more than half of it (OIT_ROOM_MAX at most): layers beyond the room
// are missing, others every frame. Begun with a million and grown once it was too small, the crystals flickered until it
// was enough (the player, 2026-12-03: "flickerd in and out the first few frames in view, and again when i zoomed in and
// looked horizontaly at them"; over 3 million in such a view at 2560 x 1440). A card that can't (feature level 10): the soft edges' way. The solid part writes the
// depth as before, so the see-through part is hidden by what stands before it and covers what stands behind it.
// Only those: with every soft edge in the sums (tried then) the trees came out darker and muddier - many layers of
// nearly solid leaves averaged instead of the front one covering - and every unit was drawn once more for nothing.
// All faces: the crystals' outer faces are wound the other way round, and front faces only by their winding (tried)
// took them all away. The lists go over the scene after everything that writes the depth (render_frame.c rf_replay).
// With the water's surface in the list, twice, as the water's split (rf_water_split): what lies under the level after
// the water's step and before the surface, the rest after the surface - laid over once before the water, the step fogged
// the crystals standing in it by the seabed behind them and the surface covered them (the player, 2026-11-23: "it always
// draw behind the water"). The batches are drawn into the lists twice then, each pixel once.
// The batches: the units' (units, buildings, the map's objects), blended as the game's usual alpha (source alpha, one
// less it), depth written, not drawn in pixels or at depth 0 (the health bars, the circles on the ground). The rest -
// added glows, the water's split - as before.
#ifdef _WIN32   // Direct3D 11 of the own renderer: Windows only (only the renderer calls in here)
internal struct {
    int force, fail;
    ID3D11PixelShader *ps, *over;   // a batch's see-through part into the lists; the lists over the scene
    void *over_blend;
    ID3D11Texture2D *ht;            // a pixel's first entry + 1, 0 none
    ID3D11Buffer *nb, *cnt;         // the entries; their count read back
    ID3D11UnorderedAccessView *hu, *nu;
    ID3D11ShaderResourceView *hs, *ns;
    ID3D11PixelShader *tps;         // a batch's see-through part into the steps of what is let through (render_3d.c psoitt)
    ID3D11BlendState *mul;
    ID3D11Texture2D *tt[4];
    ID3D11RenderTargetView *tr[4];
    ID3D11ShaderResourceView *ts[4];
    UINT hw, hh, room, used, most;  // the entries' room, the last count read back, the most room it may have
    int asked;
    ID3D11Texture2D *at, *rt;       // the soft edges' layer under the water (render_water.c): its colours, its depths
    ID3D11RenderTargetView *ar, *rr;
    ID3D11ShaderResourceView *as, *rs;
    UINT w, h;
    LONG passes, draws;             // the pipe's: passes run, batches drawn into the sums
} g_oit = { .force = -1 };
#define OIT_ALPHA_BLEND (1u | D3DBLEND_SRCALPHA << 1 | D3DBLEND_INVSRCALPHA << 5)   // rd3_mk_blend's key
internal int oit_on(void) { return !g_oit.fail && g_d3d.fl >= D3D_FEATURE_LEVEL_11_0 && !g_fe.fail && (g_oit.force < 0 ? g_set.unit_transparency : g_oit.force); }
// A texture see-through over much of its face: of its texels that show (alpha 16 or more) a quarter or more half
// see-through (under 230) - a crystal's or a window's; a leaf's or a rail's soft edge is a thin band of its outline
#define OIT_GLASS_SHARE 0.25f
internal int oit_glass(const uint32_t *px, size_t n) {
    size_t shown = 0, half = 0;
    for (size_t i = 0; i < n; i++) {
        uint32_t a = px[i] >> 24;
        if (a >= 16) { shown++; if (a < 230) half++; }
    }
    // (measured on Art of Conquest's: the crystals' and the interface's glass 0.29 .. 1.0, the trees' and the rest 0.08 .. 0.21)
    int glass = shown >= 64 && (float)half >= OIT_GLASS_SHARE * (float)shown;
    return glass;
}
// the batch being recorded (rd3_flush: its draws' entries still in g_rb.w): a glass texture, or a see-through material
internal int oit_batch(void) {
    if (g_ro_cur != RO_UNITS || g_rd3.bkey != OIT_ALPHA_BLEND || !g_rd3.depth_soft || !(g_rd3.vport.MaxDepth > 0)
        || rf_pixels(g_rd3.vc.view) || !oit_on()) return 0;
    // the map's camera only: the interface's 3D pieces - the crowns of the top bar and over the minimap, glass by their
    // texture - have their view at the origin (rd3_prepare) and viewports of their own, outside the scene's lists
    if (g_rd3.vc.view[12] == 0 && g_rd3.vc.view[13] == 0 && g_rd3.vc.view[14] == 0) return 0;
    if (g_rd3.srv_of && g_rd3.srv_of->glass) return 1;
    if (g_rd3.vc.lit[0] && !g_rd3.vc.src[0])
        for (int k = 0; k < g_rb.nw; k++) if (g_rb.w[k].diff[3] < RF_EDGES_SOLID) return 1;
    return 0;
}
// the soft edges' layer's two targets the size of the scene's depth; 0: not now
internal int oit_ready(ID3D11DepthStencilView *dsv) {
    ID3D11Device *dv = g_d3d.dev;
    HRESULT hr = S_OK;
    ID3D11Resource *zr = NULL;
    ID3D11Texture2D *zt = NULL;
    int ok = 0;
    ID3D11View_GetResource((ID3D11View *)dsv, &zr);
    if (zr && SUCCEEDED(ID3D11Resource_QueryInterface(zr, &IID_ID3D11Texture2D, (void **)&zt))) {
        D3D11_TEXTURE2D_DESC zd;
        ID3D11Texture2D_GetDesc(zt, &zd);
        if (zd.SampleDesc.Count == 1) {
            if (!g_oit.at || g_oit.w != zd.Width || g_oit.h != zd.Height) {
                D3D_RELEASE(g_oit.as); D3D_RELEASE(g_oit.ar); D3D_RELEASE(g_oit.at);
                D3D_RELEASE(g_oit.rs); D3D_RELEASE(g_oit.rr); D3D_RELEASE(g_oit.rt);
                D3D11_TEXTURE2D_DESC nd = { zd.Width, zd.Height, 1, 1, DXGI_FORMAT_R16G16B16A16_FLOAT, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
                hr = ID3D11Device_CreateTexture2D(dv, &nd, NULL, &g_oit.at);
                if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)g_oit.at, NULL, &g_oit.ar);
                if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)g_oit.at, NULL, &g_oit.as);
                nd.Format = DXGI_FORMAT_R16_FLOAT;
                if (SUCCEEDED(hr)) hr = ID3D11Device_CreateTexture2D(dv, &nd, NULL, &g_oit.rt);
                if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)g_oit.rt, NULL, &g_oit.rr);
                if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)g_oit.rt, NULL, &g_oit.rs);
                g_oit.w = zd.Width; g_oit.h = zd.Height;
                if (FAILED(hr)) rd_fail("the soft edges' layer", hr);
            }
            ok = SUCCEEDED(hr);
        }
    }
    D3D_RELEASE(zt); D3D_RELEASE(zr);
    return ok;
}
// the lists' shaders and views for a scene's depth dsv; the entries' room by what the passes needed. 0: not now
#define OIT_ENTRY 12u              // an entry's bytes (render_3d.c ON)
#define OIT_ROOM_PIXEL 4u          // entries for a pixel to begin with (2560 x 1440: 14.7 million, 177 MB)
#define OIT_ROOM_MAX (40u << 20)   // entries: 480 MB
internal int oit_lists(ID3D11DeviceContext *x, ID3D11DepthStencilView *dsv) {
    ID3D11Device *dv = g_d3d.dev;
    HRESULT hr = S_OK;
    if (!g_oit.ps) {
        ID3DBlob *code = d3d_compile(k_rd3_shader, sizeof k_rd3_shader - 1, "psoit", "ps_5_0");
        hr = code ? ID3D11Device_CreatePixelShader(dv, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_oit.ps) : E_FAIL;
        D3D_RELEASE(code);
        code = SUCCEEDED(hr) ? d3d_compile(k_rd3_shader, sizeof k_rd3_shader - 1, "poitc", "ps_5_0") : NULL;
        if (SUCCEEDED(hr)) hr = code ? ID3D11Device_CreatePixelShader(dv, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_oit.over) : E_FAIL;
        D3D_RELEASE(code);
        code = SUCCEEDED(hr) ? d3d_compile(k_rd3_shader, sizeof k_rd3_shader - 1, "psoitt", "ps_5_0") : NULL;
        if (SUCCEEDED(hr)) hr = code ? ID3D11Device_CreatePixelShader(dv, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_oit.tps) : E_FAIL;
        D3D_RELEASE(code);
        D3D11_BLEND_DESC bd = { 0 };
        bd.RenderTarget[0] = (D3D11_RENDER_TARGET_BLEND_DESC){ TRUE, D3D11_BLEND_ZERO, D3D11_BLEND_INV_SRC_COLOR, D3D11_BLEND_OP_ADD,
                                                               D3D11_BLEND_ZERO, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL };
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBlendState(dv, &bd, &g_oit.mul);
        g_oit.over_blend = rd3_cache(g_rd3.blends, &g_rd3.n_blend, 32, OIT_ALPHA_BLEND, rd3_mk_blend);
        D3D11_BUFFER_DESC cd = { 4, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0 };
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(dv, &cd, NULL, &g_oit.cnt);
        if (FAILED(hr)) { g_oit.fail = 1; rd_fail("the transparency", hr); return 0; }
    }
    ID3D11Resource *zr = NULL;
    ID3D11Texture2D *zt = NULL;
    D3D11_TEXTURE2D_DESC zd = { 0 };
    ID3D11View_GetResource((ID3D11View *)dsv, &zr);
    if (zr && SUCCEEDED(ID3D11Resource_QueryInterface(zr, &IID_ID3D11Texture2D, (void **)&zt))) ID3D11Texture2D_GetDesc(zt, &zd);
    D3D_RELEASE(zt); D3D_RELEASE(zr);
    if (zd.SampleDesc.Count != 1) return 0;
    if (!g_oit.ht || g_oit.hw != zd.Width || g_oit.hh != zd.Height) {
        D3D_RELEASE(g_oit.hs); D3D_RELEASE(g_oit.hu); D3D_RELEASE(g_oit.ht);
        D3D11_TEXTURE2D_DESC hd = { zd.Width, zd.Height, 1, 1, DXGI_FORMAT_R32_UINT, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        hr = ID3D11Device_CreateTexture2D(dv, &hd, NULL, &g_oit.ht);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateUnorderedAccessView(dv, (ID3D11Resource *)g_oit.ht, NULL, &g_oit.hu);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)g_oit.ht, NULL, &g_oit.hs);
        for (int i = 0; i < 4; i++) {
            D3D_RELEASE(g_oit.ts[i]); D3D_RELEASE(g_oit.tr[i]); D3D_RELEASE(g_oit.tt[i]);
            D3D11_TEXTURE2D_DESC td = { zd.Width, zd.Height, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                        D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
            if (SUCCEEDED(hr)) hr = ID3D11Device_CreateTexture2D(dv, &td, NULL, &g_oit.tt[i]);
            if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource *)g_oit.tt[i], NULL, &g_oit.tr[i]);
            if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)g_oit.tt[i], NULL, &g_oit.ts[i]);
        }
        g_oit.hw = zd.Width; g_oit.hh = zd.Height;
    }
    D3D11_MAPPED_SUBRESOURCE mr;
    if (g_oit.asked && SUCCEEDED(ID3D11DeviceContext_Map(x, (ID3D11Resource *)g_oit.cnt, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mr))) {
        g_oit.used = *(const UINT *)mr.pData;
        ID3D11DeviceContext_Unmap(x, (ID3D11Resource *)g_oit.cnt, 0);
        g_oit.asked = 0;
    }
    if (!g_oit.most) g_oit.most = OIT_ROOM_MAX;
    UINT want = zd.Width * zd.Height * OIT_ROOM_PIXEL;
    if (want < g_oit.room) want = g_oit.room;
    while (want < g_oit.most && want / 2 < g_oit.used) want *= 2;
    if (want > g_oit.most) want = g_oit.most;
    while (SUCCEEDED(hr) && (!g_oit.nb || want != g_oit.room)) {
        D3D_RELEASE(g_oit.ns); D3D_RELEASE(g_oit.nu); D3D_RELEASE(g_oit.nb);
        D3D11_BUFFER_DESC nd = { want * OIT_ENTRY, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE, 0,
                                 D3D11_RESOURCE_MISC_BUFFER_STRUCTURED, OIT_ENTRY };
        hr = ID3D11Device_CreateBuffer(dv, &nd, NULL, &g_oit.nb);
        D3D11_UNORDERED_ACCESS_VIEW_DESC ud = { DXGI_FORMAT_UNKNOWN, D3D11_UAV_DIMENSION_BUFFER, { { 0 } } };
        ud.Buffer.NumElements = want;
        ud.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_COUNTER;
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateUnorderedAccessView(dv, (ID3D11Resource *)g_oit.nb, &ud, &g_oit.nu);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource *)g_oit.nb, NULL, &g_oit.ns);
        g_oit.room = want;
        if (SUCCEEDED(hr) || want <= 1u << 20) break;
        want /= 2, g_oit.most = want, hr = S_OK;   // (no memory for it: half, and never more again)
        D3D_RELEASE(g_oit.ns); D3D_RELEASE(g_oit.nu); D3D_RELEASE(g_oit.nb);
    }
    if (FAILED(hr)) { g_oit.fail = 1; rd_fail("the transparency's lists", hr); return 0; }
    return 1;
}
// at the soft edges' place in the list (rf_replay, after its batch last): the see-through parts of the batches up to it
// into the lists, the lists over the scene (f: the list's first batch with the map's camera); b, first as for rf_draw -
// everything bound again after. Only the map's own (oit_batch leaves the interface's pieces out; with the crowns in, the
// scene's lists were laid over the crown's corner alone): a batch on another target or viewport, or all of them when the
// lists can't be made, drawn as an edge instead (RF_PART_M_SEE, no depth written)
internal int oit_scene(const rf_cmd *c, const rf_cmd *f) {   // (the rectangle: the ground's depth range is another than the units')
    return c->rtv == f->rtv && c->dsv == f->dsv && c->vport.TopLeftX == f->vport.TopLeftX && c->vport.TopLeftY == f->vport.TopLeftY
        && c->vport.Width == f->vport.Width && c->vport.Height == f->vport.Height;
}
internal void oit_pass(ID3D11DeviceContext *x, int last, const rf_cmd *f, rf_cmd *b, int *first) {
    int any = 0;   // (the soft edges' place comes in every frame with units: no sums cleared and laid over for nothing)
    for (int j = 0; j <= last && !any; j++) any = g_rf.cmd[j].oit;
    if (!any) return;
    int ok = f && f->dsv && f->rtv && oit_lists(x, f->dsv);
    rf_edges_part(x, RF_PART_M_SEE);
    for (int j = 0; j <= last; j++) {
        const rf_cmd *c = &g_rf.cmd[j];
        if (c->oit && !(ok && oit_scene(c, f))) { rf_cmd e = *c; e.depth = e.soft; rf_draw(x, &e, b, first); }
    }
    if (!ok) { rf_edges_part(x, RF_PART_ALL); return; }
    static const UINT none[4] = { 0, 0, 0, 0 };
    static const FLOAT all[4] = { 1, 1, 1, 1 };
    ID3D11ShaderResourceView *ns[4] = { NULL };
    ID3D11DeviceContext_PSSetShaderResources(x, 23, 4, ns);
    for (int i = 0; i < 4; i++) { ID3D11DeviceContext_ClearRenderTargetView(x, g_oit.tr[i], all); g_oit_rtv[i] = g_oit.tr[i]; }
    g_oit_n = 4, g_oit_scene = f->rtv;
    ID3D11DeviceContext_PSSetShader(x, g_oit.tps, NULL, 0);
    *first = 1;
    for (int j = 0; j <= last; j++) {
        const rf_cmd *c = &g_rf.cmd[j];
        if (!c->oit || !oit_scene(c, f)) continue;
        rf_cmd e = *c;
        e.rtv = g_oit.tr[0]; e.depth = e.soft; e.blend = g_oit.mul;
        rf_draw(x, &e, b, first);
    }
    g_oit_n = 2, g_oit_rtv[1] = g_oit_rtv[2] = g_oit_rtv[3] = NULL;
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, (ID3D11RenderTargetView **)&f->rtv, f->dsv);   // (the steps read now)
    ID3D11DeviceContext_PSSetShaderResources(x, 23, 4, g_oit.ts);
    ID3D11DeviceContext_ClearUnorderedAccessViewUint(x, g_oit.hu, none);
    g_oit_rtv[0] = f->rtv, g_oit_uav[0] = g_oit.hu, g_oit_uav[1] = g_oit.nu, g_oit_scene = f->rtv, g_oit_fresh = 1;
    ID3D11DeviceContext_PSSetShader(x, g_oit.ps, NULL, 0);
    *first = 1;
    for (int j = 0; j <= last; j++) {
        const rf_cmd *c = &g_rf.cmd[j];
        if (!c->oit || !oit_scene(c, f)) continue;
        rf_cmd e = *c;
        e.depth = e.soft;
        rf_draw(x, &e, b, first);
        g_oit.draws++;
    }
    if (!g_oit.asked && g_oit.passes % 3 == 0) {   // (with water two passes a frame: by turns the one and the other)
        ID3D11DeviceContext_CopyStructureCount(x, g_oit.cnt, 0, g_oit.nu);
        g_oit.asked = 1;
    }
    // the triangle over the whole target, cut to the scene's viewport
    D3D11_VIEWPORT port = rs_port(&f->vport, f->rtv);
    ID3D11DeviceContext_RSSetViewports(x, 1, &port);
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &g_oit_scene, NULL);   // (unbinds the lists: read now)
    ID3D11ShaderResourceView *srv[2] = { g_oit.hs, g_oit.ns };
    ID3D11DeviceContext_PSSetShaderResources(x, 16, 2, srv);
    ID3D11DeviceContext_OMSetBlendState(x, g_oit.over_blend, NULL, 0xFFFFFFFF);
    ID3D11DeviceContext_OMSetDepthStencilState(x, NULL, 0);
    ID3D11DeviceContext_RSSetState(x, NULL);
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(x, g_d3d.vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(x, g_oit.over, NULL, 0);
    ID3D11DeviceContext_Draw(x, 3, 0);
    srv[0] = srv[1] = NULL;
    ID3D11DeviceContext_PSSetShaderResources(x, 16, 2, srv);
    ID3D11DeviceContext_PSSetShaderResources(x, 23, 4, ns);
    g_oit_rtv[0] = g_oit_rtv[1] = g_oit_scene = NULL;
    g_oit_uav[0] = g_oit_uav[1] = NULL;
    g_oit.passes++;
    rf_edges_part(x, RF_PART_ALL);   // what follows in the list's water steps (the split's parts, the circles) drawn whole, as after the soft edges
    rf_bind(x);
    *first = 1;
    b->topo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
}
#endif
