// The debug overlay's drawing ([display] overlay; base/overlay.c keeps the shapes): once a frame, where the game
// turns from the map to the interface (its first draw without the depth test after the map's camera, else at the
// scene's end), the shapes go into the map's view with that camera - lines and circles as ribbons on the ground
// (the tiles' heights, bilinear between their centres, a little above), tiles as quads, rings as the game's command
// circle (below); depth tested so hills and buildings hide them, not written; blended by their alpha; under the
// interface drawn after them.
#ifdef _WIN32   // Direct3D 11 of the own renderer: Windows only (the pipe's stand-in at the end)

#define RO_VERTS 131072      // 3 MB of 24-byte vertices at first: about 21000 ribbon quads a frame - grown as a frame needs
#define RO_VERTS_MAX 2097152 // ... to 48 MB at most: past it the rest is cut (counted). A fixed room cut what came last,
                             // and the producers' shapes move to the end as each updates: a different part missing every
                             // update - all layers on a big map flickered (the player, 2026-11-13: "now evrething flickers")
typedef struct { float x, y, z; uint32_t argb; float u, v; } ro_vertex;
// the constants: the map's view, Direct3D 7's pixel centres (px.z 1: at the far depth - ro_space_tiles); the overlay's
// levels (render_ground.c rg_ov_consts) for the space's draw
typedef struct { float vp[16], px[4], gov[4], gol[4 * RG_OV_LEVELS]; } ro_consts;
internal const char k_ro_shader[] =
    "cbuffer o : register(b0) { row_major float4x4 vp; float4 px; float4 gov; float4 gol[6]; };\n"
    "Texture2D tx : register(t0); SamplerState sm : register(s0); Texture2DArray gom : register(t1);\n"
    RD3_OV_AT_HLSL
    "struct I { float3 p : POSITION; float4 c : COLOR; float2 t : TEXCOORD; };\n"
    "struct O { float4 p : SV_Position; float4 c : COLOR; float2 t : TEXCOORD; };\n"
    "O vs(I i) { O o; o.p = mul(float4(i.p, 1), vp); o.p.xy += px.xy * o.p.w; if (px.z > 0) o.p.z = o.p.w; o.c = i.c.zyxw; o.t = i.t; return o; }\n"   // ARGB's bytes: B G R A
    "float4 ps(O i) : SV_Target { return i.c; }\n"
    "float4 pst(O i) : SV_Target { return i.c * tx.Sample(sm, i.t); }\n"
    "float4 pss(O i) : SV_Target { float4 o = ov_at(i.t, sm); if (o.a < 0.002) discard; return float4(o.rgb / o.a, o.a); }\n";   // t: the place on the map
internal struct {
    int ready;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps, *pst, *pss;
    ID3D11InputLayout *inputs;
    ID3D11Buffer *cb, *vb;
    ID3D11SamplerState *samp;
    ro_vertex *v;
    int n, cap, vb_cap;   // the vertices of this frame, the room for them, the buffer's
    int last_n, cut;      // the last frame's vertices; those cut since the start (the pipe's overlay)
    ov_shape shapes[OV_SHAPES];
    // the map, read once a frame
    ee_tile **tiles;
    int size;
    // the screen's shapes: the view's size in pixels; the font (ro_font)
    float sw, sh;
    int font_state;   // 0 not made yet, 1 made, -1 failed
    ID3D11ShaderResourceView *font;
    uint8_t adv[256];
    // THE VIEW'S PART (the player, 2026-11-24: 50 fps zoomed in over a 1024 map with the ai and territory_borders layers
    // on - 26 000 shapes, 600 000 vertices a frame, each four tiles' heights: 70% of the render thread): the map's shapes
    // only where the ground's visible chunks are this frame (render_ground.c vis_t), the screen's only near the screen
    int cull;
    float cx0, cy0, cx1, cy1;
    // THE ZOOM'S DETAIL (ro_scale): the screen's pixels a tile where the camera looks, the detail drawn at it (OVD_)
    float ppt;
    int level;
} g_ro = { .level = OVD_NEAR };

internal int ro_init(void) {
    if (g_ro.ready) return g_ro.ready > 0;
    g_ro.ready = -1;
    if (!g_d3d.dev || !(g_ro.v = malloc(RO_VERTS * sizeof *g_ro.v))) return 0;
    g_ro.cap = g_ro.vb_cap = RO_VERTS;
    ID3DBlob *code = d3d_compile(k_ro_shader, sizeof k_ro_shader - 1, "vs", "vs_4_0");
    HRESULT hr = code ? ID3D11Device_CreateVertexShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_ro.vs) : E_FAIL;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 } };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateInputLayout(g_d3d.dev, el, 3, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), &g_ro.inputs);
    D3D_RELEASE(code);
    code = SUCCEEDED(hr) ? d3d_compile(k_ro_shader, sizeof k_ro_shader - 1, "ps", "ps_4_0") : NULL;
    hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_ro.ps) : E_FAIL;
    D3D_RELEASE(code);
    code = SUCCEEDED(hr) ? d3d_compile(k_ro_shader, sizeof k_ro_shader - 1, "pst", "ps_4_0") : NULL;
    hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_ro.pst) : E_FAIL;
    D3D_RELEASE(code);
    code = SUCCEEDED(hr) ? d3d_compile(k_ro_shader, sizeof k_ro_shader - 1, "pss", "ps_4_0") : NULL;
    hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_ro.pss) : E_FAIL;
    D3D_RELEASE(code);
    D3D11_SAMPLER_DESC sd = { D3D11_FILTER_MIN_MAG_MIP_LINEAR, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_CLAMP,
                              0, 1, D3D11_COMPARISON_NEVER, { 0, 0, 0, 0 }, 0, D3D11_FLOAT32_MAX };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateSamplerState(g_d3d.dev, &sd, &g_ro.samp);
    D3D11_BUFFER_DESC bd = { sizeof(ro_consts), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, NULL, &g_ro.cb);
    D3D11_BUFFER_DESC ud = { RO_VERTS * sizeof(ro_vertex), D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(g_d3d.dev, &ud, NULL, &g_ro.vb);
    if (FAILED(hr)) return rd_fail("the overlay", hr), 0;
    g_ro.ready = 1;
    return 1;
}

// the ground's height at a point (tiles): bilinear between the tile centres, water at 0
internal float ro_tile_h(int x, int y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= g_ro.size) x = g_ro.size - 1;
    if (y >= g_ro.size) y = g_ro.size - 1;
    ee_tile *t = g_ro.tiles[y * g_ro.size + x];
    float h = t ? tile_get_height(t) : 0.0f;
    return h > 0 ? h : 0;
}
internal float ro_height(float x, float y) {
    float fx = x - 0.5f, fy = y - 0.5f;
    int ix = (int)floorf(fx), iy = (int)floorf(fy);
    float ax = fx - (float)ix, ay = fy - (float)iy;
    float h0 = ro_tile_h(ix, iy) * (1 - ax) + ro_tile_h(ix + 1, iy) * ax;
    float h1 = ro_tile_h(ix, iy + 1) * (1 - ax) + ro_tile_h(ix + 1, iy + 1) * ax;
    return h0 * (1 - ay) + h1 * ay + 0.06f;   // a little above: no fight with the ground's own depth
}
internal void ro_counts(int *last, int *cap, int *cut) { *last = g_ro.last_n; *cap = g_ro.cap; *cut = g_ro.cut; }   // the pipe's overlay
internal int ro_detail_now(float *ppt) { *ppt = g_ro.ppt; return g_ro.level; }
// room for k more vertices this frame (the room grown to RO_VERTS_MAX); 0: none, they are cut
internal int ro_room(int k) {
    if (g_ro.n + k <= g_ro.cap) return 1;
    int cap = g_ro.cap;
    while (cap < g_ro.n + k && cap < RO_VERTS_MAX) cap *= 2;
    ro_vertex *v = g_ro.n + k <= cap ? realloc(g_ro.v, (size_t)cap * sizeof *v) : NULL;
    if (!v) { g_ro.cut += k; return 0; }
    g_ro.v = v; g_ro.cap = cap;
    return 1;
}
internal void ro_vtx(float x, float y, uint32_t argb, float u, float v) {
    ro_vertex *o = &g_ro.v[g_ro.n++];
    o->x = x; o->y = y; o->z = ro_height(x, y); o->argb = argb; o->u = u; o->v = v;
}
// the box x0..x1, y0..y1 (tiles) lies wholly outside the view's part
internal int ro_out(float x0, float y0, float x1, float y1) {
    return g_ro.cull && (x1 < g_ro.cx0 || x0 > g_ro.cx1 || y1 < g_ro.cy0 || y0 > g_ro.cy1);
}
// the view's part for this frame's map shapes: the ground's visible chunks when it drew them this frame, and a chunk round
// them - a chunk of an Art of Conquest map's space alone has no ground of its own to be found visible by
internal void ro_cull_set(void) {
    g_ro.cull = g_rg.vis_at == g_rd_frames && g_rg.vis_t[2] > g_rg.vis_t[0];
    g_ro.cx0 = g_rg.vis_t[0] - RG_CHUNK; g_ro.cy0 = g_rg.vis_t[1] - RG_CHUNK;
    g_ro.cx1 = g_rg.vis_t[2] + RG_CHUNK; g_ro.cy1 = g_rg.vis_t[3] + RG_CHUNK;
}
internal void ro_quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t argb) {
    if (ro_out(fminf(fminf(x0, x1), fminf(x2, x3)), fminf(fminf(y0, y1), fminf(y2, y3)), fmaxf(fmaxf(x0, x1), fmaxf(x2, x3)), fmaxf(fmaxf(y0, y1), fmaxf(y2, y3))))
        return;
    if (!ro_room(6)) return;
    float px[4] = { x0, x1, x2, x3 }, py[4] = { y0, y1, y2, y3 };
    static const int order[6] = { 0, 1, 2, 0, 2, 3 };
    for (int k = 0; k < 6; k++) ro_vtx(px[order[k]], py[order[k]], argb, 0, 0);
}
// a ribbon along a -> b, w tiles wide, in pieces of half a tile (on the ground between them)
internal void ro_ribbon(float ax, float ay, float bx, float by, float w, uint32_t argb) {
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-4f) return;
    float nx = -dy / len * w * 0.5f, ny = dx / len * w * 0.5f;
    int pieces = (int)(len / 0.5f) + 1;
    for (int i = 0; i < pieces; i++) {
        float t0 = (float)i / (float)pieces, t1 = (float)(i + 1) / (float)pieces;
        float x0 = ax + dx * t0, y0 = ay + dy * t0, x1 = ax + dx * t1, y1 = ay + dy * t1;
        ro_quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, argb);
    }
}
internal void ro_circle(float x, float y, float r, float w, uint32_t argb) {
    int seg = (int)(r * 6.0f);
    seg = seg < 16 ? 16 : seg > 96 ? 96 : seg;
    for (int k = 0; k < seg; k++) {
        float a0 = 6.2831853f * (float)k / (float)seg, a1 = 6.2831853f * (float)(k + 1) / (float)seg;
        ro_ribbon(x + r * cosf(a0), y + r * sinf(a0), x + r * cosf(a1), y + r * sinf(a1), w, argb);
    }
}

// THE GAME'S COMMAND CIRCLE (the player, 2026-11-11: "can you use the games own circle texture?"): an OV_RING is drawn
// as the game draws a command's circle (EEE3DCommandConfirmation::vf4) - its texture (ui.circle_texture: a white ring
// lit from one side) tinted by the shape's colour, on a square that the game turns with the camera, so the ring's light
// stays where it is on the screen: here the square's sides along the screen's right and up on the ground at its
// middle, turned by RO_RING_TURN. In cells of about RO_RING_CELL tiles, each corner on the ground's height. Without the
// texture (another renderer's surface, none loaded) a plain circle of the ring's middle.
#define RO_RING_MID 0.88f    // the texture's ring between 0.79 and 0.97 of the square's half (its alpha): the middle
#define RO_RING_WIDTH 0.07f  // the plain circle's width without it
#define RO_RING_CELL 0.5f
#define RO_RING_CELLS 16
#define RO_RING_TURN 0.0f    // radians, from the screen's up
// the screen's right and up on the ground at (x, y) by the view x projection vp (unit vectors, at right angles; 0: none)
internal int ro_screen_axes(const float *vp, float x, float y, float *right, float *up) {
    float z = ro_height(x, y), s[3][2];
    const float d[3][2] = { { 0, 0 }, { 0.5f, 0 }, { 0, 0.5f } };
    for (int k = 0; k < 3; k++) {
        float px = x + d[k][0], py = y + d[k][1];
        float cx = px * vp[0] + py * vp[4] + z * vp[8] + vp[12], cy = px * vp[1] + py * vp[5] + z * vp[9] + vp[13];
        float cw = px * vp[3] + py * vp[7] + z * vp[11] + vp[15];
        if (!(cw > 1e-6f)) return 0;
        s[k][0] = cx / cw; s[k][1] = cy / cw;
    }
    // the screen's change for a step along x (a) and along y (b); the ground's step that goes straight up: J^-1 (0, 1)
    float ax = s[1][0] - s[0][0], ay = s[1][1] - s[0][1], bx = s[2][0] - s[0][0], by = s[2][1] - s[0][1];
    float det = ax * by - bx * ay;
    if (fabsf(det) < 1e-12f) return 0;
    float ux = -bx / det, uy = ax / det, n = sqrtf(ux * ux + uy * uy);
    if (!(n > 0)) return 0;
    ux /= n; uy /= n;
    float rx = uy, ry = -ux;   // at right angles, the way that goes right on the screen
    if ((ax * rx + bx * ry) < 0) rx = -rx, ry = -ry;
    float c = cosf(RO_RING_TURN), sn = sinf(RO_RING_TURN);
    right[0] = rx * c + ux * sn; right[1] = ry * c + uy * sn;
    up[0] = ux * c - rx * sn; up[1] = uy * c - ry * sn;
    return 1;
}
internal void ro_ring(const float *vp, float x, float y, float r, uint32_t argb) {
    float rt[2], up[2], h = r / RO_RING_MID;
    if (!ro_screen_axes(vp, x, y, rt, up)) return;
    int n = (int)ceilf(2.0f * h / RO_RING_CELL);
    n = n < 1 ? 1 : n > RO_RING_CELLS ? RO_RING_CELLS : n;
    if (!ro_room(n * n * 6)) return;
    for (int j = 0; j < n; j++)
        for (int i = 0; i < n; i++) {
            static const int ci[6] = { 0, 1, 1, 0, 1, 0 }, cj[6] = { 0, 0, 1, 0, 1, 1 };
            for (int k = 0; k < 6; k++) {
                float u = (float)(i + ci[k]) / (float)n, v = (float)(j + cj[k]) / (float)n;
                float a = h * (2 * u - 1), b = h * (1 - 2 * v);   // v 0: the picture's top, the screen's up
                ro_vtx(x + rt[0] * a + up[0] * b, y + rt[1] * a + up[1] * b, argb, u, v);
            }
        }
}

// THE SCREEN'S SHAPES (OV_MARK, OV_ARROW, OV_TEXT; the AI's tactical map, ai/ai_overlay.c): their place on the map
// projected to the view's pixels, their size the screen's, drawn after the map's shapes without the depth test - over
// hills, buildings and units, seen at any zoom. The text's font: Tahoma bold, RO_FONT_H pixels, the 256 characters of
// the Windows code page drawn with GDI once into a 16 x 16 grid of RO_FONT_CELL cells (white, its coverage the alpha);
// each line edged in black (drawn a pixel off four ways first) to be read on any ground.
#define RO_FONT_H 20
#define RO_FONT_CELL 28
#define RO_FONT_SIDE (16 * RO_FONT_CELL)
#define RO_LINE_H (RO_FONT_H + 2)
internal int ro_font(void) {
    if (g_ro.font_state) return g_ro.font_state > 0;
    g_ro.font_state = -1;
    HDC dc = CreateCompatibleDC(NULL);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = RO_FONT_SIDE; bi.bmiHeader.biHeight = -RO_FONT_SIDE;   // top-down
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    uint32_t *px = NULL;
    HBITMAP bm = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0) : NULL;
    HFONT f = CreateFontA(-RO_FONT_H, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, DEFAULT_PITCH, "Tahoma");
    int ok = 0;
    if (bm && px && f) {
        HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f);
        memset(px, 0, (size_t)RO_FONT_SIDE * RO_FONT_SIDE * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        INT w[256];
        if (!GetCharWidth32A(dc, 0, 255, w)) for (int c = 0; c < 256; c++) w[c] = RO_FONT_H / 2;
        for (int c = 32; c < 256; c++) {
            char ch = (char)c;
            TextOutA(dc, (c % 16) * RO_FONT_CELL + 2, (c / 16) * RO_FONT_CELL + 2, &ch, 1);
            g_ro.adv[c] = (uint8_t)(w[c] < 0 ? 0 : w[c] > RO_FONT_CELL - 4 ? RO_FONT_CELL - 4 : w[c]);
        }
        GdiFlush();
        for (int i = 0; i < RO_FONT_SIDE * RO_FONT_SIDE; i++) {   // the coverage (grey) into the alpha, white
            uint32_t g = px[i] >> 8 & 255;
            px[i] = g << 24 | 0xFFFFFF;
        }
        for (int yy = 0; yy < RO_FONT_CELL; yy++)   // character 0's cell solid: the plates' (ro_squad's texture coordinates 0, 0)
            for (int xx = 0; xx < RO_FONT_CELL; xx++) px[yy * RO_FONT_SIDE + xx] = 0xFFFFFFFF;
        D3D11_TEXTURE2D_DESC td = { RO_FONT_SIDE, RO_FONT_SIDE, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        D3D11_SUBRESOURCE_DATA sd = { px, RO_FONT_SIDE * 4, 0 };
        ID3D11Texture2D *t = NULL;
        HRESULT hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &td, &sd, &t);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)t, NULL, &g_ro.font);
        D3D_RELEASE(t);
        if (FAILED(hr)) rd_fail("the overlay's font", hr);
        else ok = 1;
        SelectObject(dc, of); SelectObject(dc, ob);
    }
    if (f) DeleteObject(f);
    if (bm) DeleteObject(bm);
    if (dc) DeleteDC(dc);
    g_ro.font_state = ok ? 1 : -1;
    return ok;
}
// a place in the view's pixels, at height z; 0: behind the camera
internal int ro_project_at(const float *vp, float x, float y, float z, float *px, float *py) {
    float cx = x * vp[0] + y * vp[4] + z * vp[8] + vp[12], cy = x * vp[1] + y * vp[5] + z * vp[9] + vp[13];
    float cw = x * vp[3] + y * vp[7] + z * vp[11] + vp[15];
    if (!(cw > 1e-6f)) return 0;
    *px = (cx / cw + 1.0f) * 0.5f * g_ro.sw;
    *py = (1.0f - cy / cw) * 0.5f * g_ro.sh;
    return 1;
}
// ... on the ground
internal int ro_project(const float *vp, float x, float y, float *px, float *py) { return ro_project_at(vp, x, y, ro_height(x, y), px, py); }
// a vertex at the view's pixel (px, py): drawn with the identity for the view x projection
internal void ro_svtx(float px, float py, uint32_t argb, float u, float v) {
    ro_vertex *o = &g_ro.v[g_ro.n++];
    o->x = px / g_ro.sw * 2.0f - 1.0f; o->y = 1.0f - py / g_ro.sh * 2.0f; o->z = 0; o->argb = argb; o->u = u; o->v = v;
}
internal void ro_squad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t argb) {
    if (!ro_room(6)) return;
    ro_svtx(x0, y0, argb, 0, 0); ro_svtx(x1, y1, argb, 0, 0); ro_svtx(x2, y2, argb, 0, 0);
    ro_svtx(x0, y0, argb, 0, 0); ro_svtx(x2, y2, argb, 0, 0); ro_svtx(x3, y3, argb, 0, 0);
}
internal void ro_sline(float ax, float ay, float bx, float by, float w, uint32_t argb) {
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-3f) return;
    float nx = -dy / len * w * 0.5f, ny = dx / len * w * 0.5f;
    ro_squad(ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, ax - nx, ay - ny, argb);
}
// a shape's corners round (cx, cy), r out: k of them, the first at angle a0 (0: right, the screen's y down)
internal int ro_corners(int shape, float cx, float cy, float r, float *x, float *y) {
    int k = shape == OVM_CIRCLE ? 16 : shape == OVM_TRIANGLE ? 3 : shape == OVM_STAR ? 10 : 4;
    float a0 = shape == OVM_SQUARE ? 0.78539816f : -1.5707963f;   // a square's sides upright; a diamond's, a triangle's point up
    if (shape == OVM_SQUARE) r *= 1.2f;   // its corners out further: the same size to the eye as a diamond
    if (shape == OVM_TRIANGLE) cy += r * 0.2f, r *= 1.15f;
    for (int i = 0; i < k; i++) {
        float a = a0 + 6.2831853f * (float)i / (float)k;
        float ri = shape == OVM_STAR ? (i & 1 ? r * 0.55f : r * 1.3f) : r;   // a star: five points, the corners between them in
        x[i] = cx + ri * cosf(a); y[i] = cy + ri * sinf(a);
    }
    return k;
}
internal void ro_spoly(int shape, float cx, float cy, float r, uint32_t argb) {
    float x[16], y[16];
    int k = ro_corners(shape, cx, cy, r, x, y);
    if (!ro_room(3 * k)) return;
    for (int i = 0; i < k; i++) {
        int j = (i + 1) % k;
        ro_svtx(cx, cy, argb, 0, 0); ro_svtx(x[i], y[i], argb, 0, 0); ro_svtx(x[j], y[j], argb, 0, 0);
    }
}
internal void ro_sedge(int shape, float cx, float cy, float r, float w, uint32_t argb) {   // its outline, w pixels inward
    float x[16], y[16], xi[16], yi[16];
    int k = ro_corners(shape, cx, cy, r, x, y);
    ro_corners(shape, cx, cy, r - w, xi, yi);
    for (int i = 0; i < k; i++) {
        int j = (i + 1) % k;
        ro_squad(x[i], y[i], x[j], y[j], xi[j], yi[j], xi[i], yi[i], argb);
    }
}
// a point in the view's pixels further than m off the screen
internal int ro_off_screen(float px, float py, float m) { return px < -m || py < -m || px > g_ro.sw + m || py > g_ro.sh + m; }
internal void ro_mark(const float *vp, const ov_shape *s) {
    float px, py;
    int on = s->width > 0.0f ? ro_project_at(vp, s->a[0], s->a[1], s->a[3], &px, &py) : ro_project(vp, s->a[0], s->a[1], &px, &py);   // (overlay_mark_at's: its height)
    if (!on || ro_off_screen(px, py, s->a[2] + 8)) return;
    int shape = s->sub & 0x7F;
    float r = s->a[2] * 0.5f;
    uint32_t edge = (s->argb & 0xFF000000u) | 0x101010;
    if (s->sub & OVM_HOLLOW) {
        ro_sedge(shape, px, py, r + 1.5f, 5.0f, edge);
        ro_sedge(shape, px, py, r, 2.0f, s->argb);
    } else {
        ro_spoly(shape, px, py, r + 1.5f, edge);
        ro_spoly(shape, px, py, r, s->argb);
    }
}
internal void ro_arrow(const float *vp, const ov_shape *s) {
    float ax, ay, bx, by;
    if (!ro_project(vp, s->a[0], s->a[1], &ax, &ay) || !ro_project(vp, s->a[2], s->a[3], &bx, &by)) return;
    if ((ax < 0 && bx < 0) || (ay < 0 && by < 0) || (ax > g_ro.sw && bx > g_ro.sw) || (ay > g_ro.sh && by > g_ro.sh)) return;   // both ends off one side
    float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy), w = s->width > 0 ? s->width : 2.0f, head = w * 3.0f + 6.0f;
    if (len < head) return;
    dx /= len; dy /= len;
    float hx = bx - dx * head, hy = by - dy * head, nx = -dy * head * 0.55f, ny = dx * head * 0.55f;
    uint32_t edge = (s->argb & 0xFF000000u) | 0x101010;
    for (int pass = 0; pass < 2; pass++) {   // the black edge, then the colour
        float g = pass ? 0.0f : 1.5f;
        uint32_t c = pass ? s->argb : edge;
        ro_sline(ax - dx * g, ay - dy * g, hx, hy, w + 2.0f * g, c);
        if (!ro_room(3)) return;
        ro_svtx(bx + dx * g * 2.0f, by + dy * g * 2.0f, c, 0, 0);
        ro_svtx(hx + nx * (1 + g / head * 2.0f), hy + ny * (1 + g / head * 2.0f), c, 0, 0);
        ro_svtx(hx - nx * (1 + g / head * 2.0f), hy - ny * (1 + g / head * 2.0f), c, 0, 0);
    }
}
internal void ro_glyphs(const char *t, float x, float y, uint32_t argb) {
    for (const uint8_t *p = (const uint8_t *)t; *p; p++) {
        int c = *p;
        if (c >= 32 && ro_room(6)) {
            float u0 = (float)((c % 16) * RO_FONT_CELL) / RO_FONT_SIDE, v0 = (float)((c / 16) * RO_FONT_CELL) / RO_FONT_SIDE;
            float u1 = u0 + (float)RO_FONT_CELL / RO_FONT_SIDE, v1 = v0 + (float)RO_FONT_CELL / RO_FONT_SIDE;
            float x0 = x - 2, y0 = y - 2, x1 = x0 + RO_FONT_CELL, y1 = y0 + RO_FONT_CELL;
            ro_svtx(x0, y0, argb, u0, v0); ro_svtx(x1, y0, argb, u1, v0); ro_svtx(x1, y1, argb, u1, v1);
            ro_svtx(x0, y0, argb, u0, v0); ro_svtx(x1, y1, argb, u1, v1); ro_svtx(x0, y1, argb, u0, v1);
        }
        x += (float)g_ro.adv[c];
    }
}
// a text's line w pixels wide with its left top at x, y
internal void ro_text_at(const ov_shape *s, float x, float y, float w) {
    uint32_t edge = s->argb & 0xFF000000u;
    // a dark plate under the line, then its edge a pixel off eight ways, then the text
    ro_squad(x - 4, y - 1, x + w + 4, y - 1, x + w + 4, y + RO_LINE_H - 1, x - 4, y + RO_LINE_H - 1, 0x70000000);
    static const float off[8][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    for (int k = 0; k < 8; k++) ro_glyphs(s->t, x + off[k][0], y + off[k][1], edge);
    ro_glyphs(s->t, x, y, s->argb);
}
// NO LABEL OVER ANOTHER (the player 2026-12-08, base/overlay.c DETAIL BY ZOOM: all layers on over a gigantic map with six
// AIs, the texts lay on each other three and four deep - every territory's lines of every AI at its middle, at the
// screen's size at any zoom). A label is the lines one producer wrote at one place (layer, key, anchor, place). The
// labels are placed by weight (OVP_: a push or an attack before a base, a territory, a sea), of one weight the one
// nearer the screen's middle first; one whose box would cover a placed one is left out whole - zoomed in there is room
// again. Only labels of (nearly) the same place - what several AIs and the territories' own layer say of one territory -
// are stacked instead: moved down or up by whole lines, RO_STACK at most; and one of OVP_HIGH and more (a base's name
// far out, where a territory under attack beside it had taken its place) moves RO_STACK_OTHER lines out of another's way.
#define RO_TEXTS 8192
#define RO_LABELS 4096
#define RO_STACK 6
#define RO_STACK_OTHER 2
typedef struct { int shape, next; float x, y, w; } ro_line;
typedef struct { float x0, y0, x1, y1, ax, ay, d, dy; int pri, first, on; } ro_label;
internal int ro_label_cmp(const void *a, const void *b) {
    const ro_label *p = a, *q = b;
    return p->pri != q->pri ? q->pri - p->pri : p->d < q->d ? -1 : p->d > q->d;
}
internal void ro_labels(const float *vp, int n) {
    static ro_line ln[RO_TEXTS];
    static ro_label lb[RO_LABELS];
    static short tab[RO_LABELS * 2];
    int nl = 0, nb = 0;
    memset(tab, 0, sizeof tab);
    for (int i = 0; i < n && nl < RO_TEXTS; i++) {
        const ov_shape *s = &g_ro.shapes[i];
        float px, py, w = 0;
        if (s->kind != OV_TEXT || !s->t[0] || !ro_project(vp, s->a[0], s->a[1], &px, &py)) continue;
        int row = (int)s->a[2];
        for (const uint8_t *p = (const uint8_t *)s->t; *p; p++) w += (float)g_ro.adv[*p];
        float x = floorf(px - w * 0.5f), y = floorf(row >= 0 ? py + 16.0f + (float)(row * RO_LINE_H) : py - 16.0f + (float)(row * RO_LINE_H));
        if (x + w + 8 < 0 || x - 8 > g_ro.sw || y + RO_LINE_H + 2 < 0 || y - 2 > g_ro.sh) continue;   // the plate wholly off the screen
        uint32_t bx, by;
        memcpy(&bx, &s->a[0], 4); memcpy(&by, &s->a[1], 4);
        uint32_t h = ((uint32_t)s->layer * 31u + (uint32_t)s->key * 2654435761u + bx * 97u + by * 131u + s->id * 7u) % (RO_LABELS * 2);
        ro_label *l = NULL;
        for (; tab[h]; h = (h + 1) % (RO_LABELS * 2)) {
            const ov_shape *f = &g_ro.shapes[ln[lb[tab[h] - 1].first].shape];
            if (f->layer == s->layer && f->key == s->key && f->id == s->id && f->a[0] == s->a[0] && f->a[1] == s->a[1]) { l = &lb[tab[h] - 1]; break; }
        }
        if (!l) {
            if (nb == RO_LABELS) continue;
            tab[h] = (short)(nb + 1);
            l = &lb[nb++];
            l->x0 = l->y0 = 1e9f; l->x1 = l->y1 = -1e9f;
            l->ax = px; l->ay = py; l->pri = s->pri; l->first = -1; l->on = 0; l->dy = 0;
            l->d = (px - g_ro.sw * 0.5f) * (px - g_ro.sw * 0.5f) + (py - g_ro.sh * 0.5f) * (py - g_ro.sh * 0.5f);
        }
        ln[nl].shape = i; ln[nl].x = x; ln[nl].y = y; ln[nl].w = w; ln[nl].next = l->first;
        l->first = nl++;
        if (s->pri > l->pri) l->pri = s->pri;
        l->x0 = fminf(l->x0, x - 4); l->x1 = fmaxf(l->x1, x + w + 4);
        l->y0 = fminf(l->y0, y - 1); l->y1 = fmaxf(l->y1, y + RO_LINE_H - 1);
    }
    qsort(lb, (size_t)nb, sizeof *lb, ro_label_cmp);   // (tab is of no use from here)
    for (int k = 0; k < nb; k++) {
        ro_label *l = &lb[k];
        for (int t = 0, most = 2 * RO_STACK; t <= most && !l->on; t++) {   // where it is, then a line down, a line up, two down ...
            float dy = (float)((t + 1) / 2 * RO_LINE_H) * (t & 1 ? 1.0f : -1.0f);
            int hit = 0, other = 0;
            for (int j = 0; j < k && !other; j++) {
                const ro_label *o = &lb[j];
                if (!o->on || l->x0 >= o->x1 || l->x1 <= o->x0 || l->y0 + dy >= o->y1 + o->dy || l->y1 + dy <= o->y0 + o->dy) continue;
                hit = 1;
                other = fabsf(o->ax - l->ax) > 28.0f || fabsf(o->ay - l->ay) > 28.0f;
            }
            if (!hit) { l->on = 1; l->dy = dy; }
            else if (other && !t) {   // another place's label is there: left out
                if (l->pri < OVP_HIGH) break;
                most = 2 * RO_STACK_OTHER;
            }
        }
        if (!l->on) continue;
        for (int i = l->first; i >= 0; i = ln[i].next) ro_text_at(&g_ro.shapes[ln[i].shape], ln[i].x, ln[i].y + l->dy, ln[i].w);
    }
}

// THE GLIDE (the player, 2026-11-13: "the positions snap to the tiles grid now i think, wich make sthem jump around, make
// them follow smoth"): an anchor's mark (base/overlay.c overlay_anchor) comes anew with each update of its producer - the
// AI's once a second of game time. Each anchor keeps the place it is drawn at; a new place starts it towards it at the
// speed that arrives there as the next update comes (the time since the last new place, RO_GLIDE_MIN .. RO_GLIDE_MAX s),
// a jump of more than RO_GLIDE_SNAP tiles is taken at once. The anchor's texts and its arrows' starts move with it. A
// table by id, emptied when three quarters full (each anchor then starts where it is).
#define RO_GLIDES 8192
#define RO_GLIDE_MIN 0.1f
#define RO_GLIDE_MAX 1.5f
#define RO_GLIDE_SNAP 24.0f
typedef struct { uint32_t id; float tx, ty, sx, sy, vx, vy; LONGLONG at, seen; } ro_glide_e;
internal ro_glide_e g_rgl[RO_GLIDES];
internal int g_rgl_n;
internal LONGLONG g_rgl_t;
internal ro_glide_e *ro_glide_at(uint32_t id) {
    uint32_t h = id * 2654435761u & (RO_GLIDES - 1);
    while (g_rgl[h].id && g_rgl[h].id != id) h = (h + 1) & (RO_GLIDES - 1);
    return &g_rgl[h];
}
internal void ro_glide(ov_shape *sh, int n) {
    LONGLONG now = qpc_ticks(), sec = rd_qpc_ms(1000);
    float dt = g_rgl_t && sec > 0 ? (float)(now - g_rgl_t) / (float)sec : 0.0f;
    g_rgl_t = now;
    dt = dt < 0 ? 0 : dt > 0.25f ? 0.25f : dt;
    if (g_rgl_n > RO_GLIDES * 3 / 4) { memset(g_rgl, 0, sizeof g_rgl); g_rgl_n = 0; }
    for (int i = 0; i < n; i++) {   // each anchor's mark: its place now
        ov_shape *s = &sh[i];
        if (!s->id || s->kind != OV_MARK) continue;
        ro_glide_e *e = ro_glide_at(s->id);
        if (!e->id) {
            memset(e, 0, sizeof *e);
            e->id = s->id; e->tx = e->sx = s->a[0]; e->ty = e->sy = s->a[1]; e->at = now;
            g_rgl_n++;
        }
        if (e->seen == now) continue;   // its first mark this frame only
        e->seen = now;
        if (e->tx != s->a[0] || e->ty != s->a[1]) {   // a new place
            float T = sec > 0 ? (float)(now - e->at) / (float)sec : RO_GLIDE_MAX;
            T = T < RO_GLIDE_MIN ? RO_GLIDE_MIN : T > RO_GLIDE_MAX ? RO_GLIDE_MAX : T;
            float dx = s->a[0] - e->sx, dy = s->a[1] - e->sy;
            if (dx * dx + dy * dy > RO_GLIDE_SNAP * RO_GLIDE_SNAP) e->sx = s->a[0], e->sy = s->a[1], e->vx = e->vy = 0;
            else e->vx = dx / T, e->vy = dy / T;
            e->tx = s->a[0]; e->ty = s->a[1]; e->at = now;
        }
        float ox = e->tx - e->sx, oy = e->ty - e->sy;
        e->sx += e->vx * dt; e->sy += e->vy * dt;
        if ((e->tx - e->sx) * ox + (e->ty - e->sy) * oy <= 0) e->sx = e->tx, e->sy = e->ty, e->vx = e->vy = 0;   // arrived
    }
    for (int i = 0; i < n; i++) {   // everything of the anchor by its way left to go
        ov_shape *s = &sh[i];
        if (!s->id || (s->kind != OV_MARK && s->kind != OV_TEXT && s->kind != OV_ARROW)) continue;
        ro_glide_e *e = ro_glide_at(s->id);
        if (e->id != s->id || e->seen != now) continue;
        s->a[0] += e->sx - e->tx; s->a[1] += e->sy - e->ty;
    }
}

// the camera now, as the map's own draws have it (render_frame.c rf_shift: this frame's depths, then V_now V^-1 before
// view x projection) - with the map's view alone, the last camera step's, the lines lagged up to a step's scrolling
// behind the ground under them and jumped back at each step (the player, 2026-11-11: "the line jitter when i move the
// camera")
internal void ro_camera_vp(float *out) {
    memcpy(out, g_rd3.scene_vp, 16 * sizeof *out);
    if (g_cam_now_ok) {
        float inv[16], to_now[16], vp[16];
        rf_depth_vpm(out);
        rd3_rigid_inverse(inv, g_rd3.scene_view);
        rd3_mul(to_now, g_cam_view_now, inv);
        rd3_mul(vp, to_now, out);
        memcpy(out, vp, sizeof vp);
    }
}
// THE ZOOM'S DETAIL (base/overlay.c DETAIL BY ZOOM): how many of the screen's pixels a tile takes where the camera looks
// at the ground (along its view from the eye; the longer of a tile's two sides there) - RO_PPT_NEAR and more: every
// shape (OVD_NEAR), RO_PPT_MID and more: those of OVD_MID, under it only OVD_ALWAYS. A level is left only RO_PPT_HOLD
// past its bound: no flicker at a bound. Read in rd3_overlay, the ground's picture of the next frame draws by it.
#define RO_PPT_NEAR 8.0f
#define RO_PPT_MID 3.5f
#define RO_PPT_HOLD 0.08f
internal void ro_scale(const float *vp) {
    const float *v = g_cam_now_ok ? g_cam_view_now : g_rd3.scene_view;
    float inv[16];
    rd3_rigid_inverse(inv, v);
    float ppt = 0;
    for (int flip = 0; flip < 2 && ppt <= 0; flip++) {   // the view's depth axis, either way round: the one that meets the ground on the screen
        float k = flip ? -1.0f : 1.0f, dx = v[2] * k, dy = v[6] * k, dz = v[10] * k;
        if (!(fabsf(dz) > 1e-4f)) continue;
        float t = -inv[14] / dz, x = inv[12] + dx * t, y = inv[13] + dy * t, px, py, qx, qy, rx, ry;
        if (!(t > 0) || !ro_project(vp, x, y, &px, &py) || ro_off_screen(px, py, 0)) continue;
        if (!ro_project(vp, x + 1, y, &qx, &qy) || !ro_project(vp, x, y + 1, &rx, &ry)) continue;
        ppt = sqrtf(fmaxf((qx - px) * (qx - px) + (qy - py) * (qy - py), (rx - px) * (rx - px) + (ry - py) * (ry - py)));
    }
    if (!(ppt > 0)) return;   // it looks past the map: as it was
    g_ro.ppt = ppt;
    float b_near = RO_PPT_NEAR * (g_ro.level >= OVD_NEAR ? 1 - RO_PPT_HOLD : 1 + RO_PPT_HOLD);
    float mid = RO_PPT_MID * (g_ro.level >= OVD_MID ? 1 - RO_PPT_HOLD : 1 + RO_PPT_HOLD);
    g_ro.level = ppt >= b_near ? OVD_NEAR : ppt >= mid ? OVD_MID : OVD_ALWAYS;
}
// the shapes shown at this zoom, copied out (base/overlay.c overlay_copy) into g_ro.shapes; their count
internal int ro_shapes(void) {
    int n = overlay_copy(g_ro.shapes, OV_SHAPES, game_time()), k = 0;
    for (int i = 0; i < n; i++)
        if (g_ro.shapes[i].detail <= g_ro.level) { if (k != i) g_ro.shapes[k] = g_ro.shapes[i]; k++; }
    return k;
}
// the shapes on the map into g_ro.v: lines, circles, tiles (plain), then the rings (with the game's texture); *plain the
// end of the first
internal void ro_map_shapes(const float *vp, int n, ID3D11ShaderResourceView *ring, int *plain) {
    ro_cull_set();
    // far out a line is no thinner than RO_LINE_PX of the screen's pixels where the camera looks (a border's 0.14 tiles
    // were a third of a pixel over a gigantic map: a shimmer), and under RO_DASH_PPT pixels a tile a dashed one is drawn
    // whole - its marks in the dashes' middles (a dash of 4 sixteenths or less: territory.c TER_MARK) not at all
    #define RO_LINE_PX 1.5f
    #define RO_DASH_PPT 5.0f
    float wmin = g_ro.ppt > 0 ? RO_LINE_PX / g_ro.ppt : 0;
    int whole = g_ro.ppt > 0 && g_ro.ppt < RO_DASH_PPT;
    for (int i = 0; i < n; i++) {
        ov_shape *s = &g_ro.shapes[i];
        if (s->kind == OV_LINE || s->kind == OV_CIRCLE) {
            if (s->kind == OV_LINE && s->sub && whole) { if ((s->sub & 15) <= 4) continue; s->sub = 0; }
            if (s->width < wmin) s->width = wmin;
        }
        float m = s->width;   // the shape's box, out of the view's part: none of it
        if (s->kind == OV_LINE && ro_out(fminf(s->a[0], s->a[2]) - m, fminf(s->a[1], s->a[3]) - m, fmaxf(s->a[0], s->a[2]) + m, fmaxf(s->a[1], s->a[3]) + m)) continue;
        if ((s->kind == OV_CIRCLE || s->kind == OV_RING) && ro_out(s->a[0] - s->a[2] - m, s->a[1] - s->a[2] - m, s->a[0] + s->a[2] + m, s->a[1] + s->a[2] + m)) continue;
        if (s->kind == OV_TILE && ro_out(s->a[0], s->a[1], s->a[0] + s->a[2], s->a[1] + 1)) continue;
        if (s->kind == OV_LINE && s->sub) {   // dashed (overlay_line_dashed): a dash in the middle of each tile of the grid it runs along
            float dx = s->a[2] - s->a[0], dy = s->a[3] - s->a[1], h = (float)(s->sub & 15) / 32.0f;
            int along_x = fabsf(dx) >= fabsf(dy);
            float ua = along_x ? s->a[0] : s->a[1], ub = along_x ? s->a[2] : s->a[3];
            if (ua == ub) continue;
            // in the axis's coordinate, low end to high: the tiles between the grid lines nearest the ends, the joined
            // end's dash out to it, the others' cut at their end
            int lo_join = s->sub & (ua < ub ? OV_JOIN_A : OV_JOIN_B), hi_join = s->sub & (ua < ub ? OV_JOIN_B : OV_JOIN_A);
            float lo = fminf(ua, ub), hi = fmaxf(ua, ub), first = floorf(lo + 0.5f) + 0.5f, last = floorf(hi + 0.5f) - 0.5f;
            for (float c = first; c <= last; c += 1.0f) {
                float u0 = c == first && lo_join ? lo : fmaxf(c - h, lo), u1 = c == last && hi_join ? hi : fminf(c + h, hi);
                float t0 = (u0 - ua) / (ub - ua), t1 = (u1 - ua) / (ub - ua);
                if (u0 < u1) ro_ribbon(s->a[0] + dx * t0, s->a[1] + dy * t0, s->a[0] + dx * t1, s->a[1] + dy * t1, s->width, s->argb);
            }
        }
        else if (s->kind == OV_LINE) ro_ribbon(s->a[0], s->a[1], s->a[2], s->a[3], s->width, s->argb);
        else if (s->kind == OV_CIRCLE) ro_circle(s->a[0], s->a[1], s->a[2], s->width, s->argb);
        else if (s->kind == OV_RING) { if (!ring) ro_circle(s->a[0], s->a[1], s->a[2] * RO_RING_MID, RO_RING_WIDTH, s->argb); }
        else if (s->kind == OV_TILE) {   // a run of tiles: a quad per tile, on each one's own heights
            float y = s->a[1];
            for (int k = 0; k < (int)s->a[2]; k++) {
                float x = s->a[0] + (float)k;
                ro_quad(x, y, x + 1, y, x + 1, y + 1, x, y + 1, s->argb);
            }
        }
    }
    *plain = g_ro.n;
    if (ring)
        for (int i = 0; i < n; i++) {
            const ov_shape *s = &g_ro.shapes[i];
            float h = s->a[2] / RO_RING_MID;
            if (s->kind == OV_RING && !ro_out(s->a[0] - h, s->a[1] - h, s->a[0] + h, s->a[1] + h)) ro_ring(vp, s->a[0], s->a[1], s->a[2], s->argb);
        }
    g_ro.cull = 0;
}
// the vertex buffer as large as the room grew; the vertices into it (0: failed)
internal int ro_upload(ID3D11DeviceContext *x) {
    if (g_ro.n > g_ro.vb_cap) {
        ID3D11Buffer *nb = NULL;
        D3D11_BUFFER_DESC ud = { (UINT)g_ro.cap * sizeof(ro_vertex), D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
        HRESULT hr = ID3D11Device_CreateBuffer(g_d3d.dev, &ud, NULL, &nb);
        if (FAILED(hr)) { g_ro.cut += g_ro.n - g_ro.vb_cap; g_ro.n = g_ro.vb_cap; }
        else { D3D_RELEASE(g_ro.vb); g_ro.vb = nb; g_ro.vb_cap = g_ro.cap; }
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (FAILED(ID3D11DeviceContext_Map(x, (ID3D11Resource *)g_ro.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) return 0;
    memcpy(ms.pData, g_ro.v, (size_t)g_ro.n * sizeof *g_ro.v);
    ID3D11DeviceContext_Unmap(x, (ID3D11Resource *)g_ro.vb, 0);
    return 1;
}
// the inputs, the vertex shader and its constants for a draw of g_ro.vb
internal void ro_bind(ID3D11DeviceContext *x) {
    ID3D11DeviceContext_IASetInputLayout(x, g_ro.inputs);
    UINT stride = sizeof(ro_vertex), off = 0;
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &g_ro.vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(x, g_ro.vs, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 1, &g_ro.cb);
}
// THE PICTURE OF THE GROUND (render_ground.c "the overlay on the ground"): the shapes on the map drawn from above into the
// picture of the ground's visible chunks - its tiles as rg_draw_now found them this frame -, once a frame, before the
// list's first ground batch reads it. Premultiplied: each shape's colour times its alpha over what lies under it, the
// alpha joined (one, 1 - its alpha), on a clear picture.
internal struct { ID3D11Texture2D *t; ID3D11RenderTargetView *rtv[RG_OV_LEVELS]; ID3D11BlendState *blend; LONG frame; int fail, drawn; } g_rgm;   // t: the levels, a slice each
// the picture's shapes (g_ro.vb: the plain ones first, the rings' after) into rtv: the tiles from x0, y0 over w x h pixels, ppt a tile
internal void ro_ground_draw(ID3D11DeviceContext *x, ID3D11RenderTargetView *rtv, float x0, float y0, float w, float h, float ppt, int plain,
                             ID3D11ShaderResourceView *ring) {
    // from above: the map's x, y to the picture's (y down its rows), the region's tiles over its pixels
    ro_consts c;
    memset(&c, 0, sizeof c);
    c.vp[0] = 2.0f * ppt / w; c.vp[12] = -1.0f - 2.0f * ppt * x0 / w;
    c.vp[5] = -2.0f * ppt / h; c.vp[13] = 1.0f + 2.0f * ppt * y0 / h;
    c.vp[14] = 0.5f; c.vp[15] = 1.0f;
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_ro.cb, 0, NULL, &c, 0, 0);
    D3D11_VIEWPORT port = { 0, 0, w, h, 0, 1 };
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &rtv, NULL);
    ID3D11DeviceContext_RSSetViewports(x, 1, &port);
    ID3D11DeviceContext_OMSetBlendState(x, g_rgm.blend, NULL, 0xFFFFFFFF);
    ID3D11DeviceContext_OMSetDepthStencilState(x, rd3_cache(g_rd3.depths, &g_rd3.n_depth, 32, 0, rd3_mk_depth), 0);
    ID3D11DeviceContext_RSSetState(x, rd3_cache(g_rd3.rasters, &g_rd3.n_raster, 8, D3DCULL_NONE, rd3_mk_raster));
    if (plain) {
        ID3D11DeviceContext_PSSetShader(x, g_ro.ps, NULL, 0);
        ID3D11DeviceContext_Draw(x, (UINT)plain, 0);
    }
    if (g_ro.n > plain) {
        ID3D11DeviceContext_PSSetShader(x, g_ro.pst, NULL, 0);
        ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &ring);
        ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &g_ro.samp);
        ID3D11DeviceContext_Draw(x, (UINT)(g_ro.n - plain), (UINT)plain);
    }
}
internal void ro_ground_map(ID3D11DeviceContext *x) {
    g_rgm.drawn = 0;
    if (!g_ov.on || g_ov.flat || !g_rg.ov_n || g_rgm.fail || !ro_init()) return;
    if (g_rgm.frame == g_rd_frames && g_rgm.t) { g_rgm.drawn = 1; return; }
    ee_map *map = game_map();
    if (!map) return;
    if (!g_rgm.t) {   // the levels' pictures (render_ground.c THE OVERLAY'S LEVELS): one array, a target a slice
        D3D11_TEXTURE2D_DESC td = { RG_OV_SIDE, RG_OV_SIDE, 1, RG_OV_LEVELS, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        D3D11_BLEND_DESC bd;
        memset(&bd, 0, sizeof bd);
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA; bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA; bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE; bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        HRESULT hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &g_rgm.t);
        for (int k = 0; k < RG_OV_LEVELS && SUCCEEDED(hr); k++) {
            D3D11_RENDER_TARGET_VIEW_DESC rv;
            memset(&rv, 0, sizeof rv);
            rv.Format = td.Format; rv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
            rv.Texture2DArray.FirstArraySlice = (UINT)k; rv.Texture2DArray.ArraySize = 1;
            hr = ID3D11Device_CreateRenderTargetView(g_d3d.dev, (ID3D11Resource *)g_rgm.t, &rv, &g_rgm.rtv[k]);
        }
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)g_rgm.t, NULL, &g_rg_ov_srv);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBlendState(g_d3d.dev, &bd, &g_rgm.blend);
        if (FAILED(hr)) {
            D3D_RELEASE(g_rg_ov_srv);
            for (int k = 0; k < RG_OV_LEVELS; k++) D3D_RELEASE(g_rgm.rtv[k]);
            D3D_RELEASE(g_rgm.t);
            g_rgm.fail = 1;
            rd_fail("the overlay's pictures of the ground", hr);
            return;
        }
    }
    g_rgm.frame = g_rd_frames;
    g_rgm.drawn = 1;
    static const float none[4] = { 0, 0, 0, 0 };
    for (int k = 0; k < g_rg.ov_n; k++) ID3D11DeviceContext_ClearRenderTargetView(x, g_rgm.rtv[k], none);
    int n = ro_shapes();
    g_ro.tiles = map_tile_table();
    g_ro.size = (int)map_get_size(map);
    if (!n || !g_ro.tiles || g_ro.size <= 0) return;
    float vp[16];
    ro_camera_vp(vp);
    void *dds = circle_texture_dds();
    ID3D11ShaderResourceView *ring = rd_is_surface(dds) ? rd_gpu_texture((rd_surface *)dds, 0) : NULL;
    g_ro.n = 0;
    int plain = 0;
    ro_map_shapes(vp, n, ring, &plain);
    if (!g_ro.n || !ro_upload(x)) return;
    if (plain > g_ro.n) plain = g_ro.n;
    ro_bind(x);
    for (int k = 0; k < g_rg.ov_n; k++) {
        const float *l = g_rg.ov[k];
        float e = fminf((float)RG_OV_SIDE, floorf(l[2] * l[3] + 0.5f));   // its tiles' pixels (the whole view's may fall short of the side)
        ro_ground_draw(x, g_rgm.rtv[k], l[0], l[1], e, e, l[3], plain, ring);
    }
    ID3D11RenderTargetView *nort = NULL;
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &nort, NULL);
    g_rd3.bound = 0;
}

// THE OVERLAY OVER SPACE (the player, 2026-12-07: "next problem is the overlay not working on space"): a space tile of Art
// of Conquest's maps is nothing (render_ground.c ART OF CONQUEST'S SPACE MAPS), no ground to lay the picture on. So a quad
// over each space tile the last level takes, at the ribbons' heights (ro_height: a space tile's own corners hold heights
// far off the planets', its quad stood up across the view), reads the levels' pictures (k_ro_shader pss) at the far depth:
// drawn only where nothing of the map was - the space between the planets and the see-through parts of the edges' texture
// -, never over a planet, a cliff's face or a ship. A line across the edge goes on from the ground's picture into space
internal void ro_space_tiles(void) {
    if (!g_rg.ov_n || !g_rg.mesh) return;
    const float *l = g_rg.ov[g_rg.ov_n - 1];
    int x0 = (int)l[0], y0 = (int)l[1], x1 = x0 + (int)ceilf(l[2]), y1 = y0 + (int)ceilf(l[2]);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > g_ro.size) x1 = g_ro.size;
    if (y1 > g_ro.size) y1 = g_ro.size;
    static const int corner[6][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            if (!rg_space_tile(g_rg.mesh, x, y)) continue;
            if (!ro_room(6)) return;
            for (int k = 0; k < 6; k++) {
                unsigned long px = (unsigned long)(x + corner[k][0]), py = (unsigned long)(y + corner[k][1]);
                ro_vertex *o = &g_ro.v[g_ro.n++];
                o->x = o->u = (float)px; o->y = o->v = (float)py; o->z = ro_height((float)px, (float)py); o->argb = 0xFFFFFFFF;
            }
        }
}
// the overlay into the target (the map's view of this frame), once: the shapes on the map in the ground's picture if it
// was drawn this frame (ro_ground_map) - and over space (ro_space_tiles) -, else here as ribbons on the ground's heights;
// the screen's shapes over all
internal void rd3_overlay(rd_device *d) {
    g_rd3.overlay_done = 1;
    ee_map *map = game_map();
    if (!g_ov.on || !g_rd3.scene_seen || !map || !d->target || !d->target->rtv) return;
    rd3_submit();   // the list first: its ground may draw the picture (ro_ground_map), which takes g_ro's shapes and vertices
    if (!ro_init()) return;
    g_ro.tiles = map_tile_table();
    g_ro.size = (int)map_get_size(map);
    if (!g_ro.tiles || g_ro.size <= 0) return;
    ro_consts c;
    memset(&c, 0, sizeof c);
    ro_camera_vp(c.vp);
    D3D11_VIEWPORT port = rs_port(&g_rd3.scene_port, d->target->rtv);
    g_ro.sw = port.Width; g_ro.sh = port.Height;
    if (g_ro.sw > 0 && g_ro.sh > 0) ro_scale(c.vp);
    int n = ro_shapes();
    if (!n) return;
    ro_glide(g_ro.shapes, n);
    // the rings' texture: the own renderer's surface of the game's (rd_is_surface: not another renderer's)
    void *dds = circle_texture_dds();
    ID3D11ShaderResourceView *ring = rd_is_surface(dds) ? rd_gpu_texture((rd_surface *)dds, 0) : NULL;
    g_ro.n = 0;
    int plain = 0, space = 0;
    if (!(g_rgm.drawn && g_rgm.frame == g_rd_frames)) ro_map_shapes(c.vp, n, ring, &plain);
    else if (g_rg.space) { ro_space_tiles(); space = plain = g_ro.n; }
    int rings = g_ro.n;
    // the screen's: arrows under marks, then the text over both
    if (g_ro.sw > 0 && g_ro.sh > 0) {
        for (int i = 0; i < n; i++) if (g_ro.shapes[i].kind == OV_ARROW) ro_arrow(c.vp, &g_ro.shapes[i]);
        for (int i = 0; i < n; i++) if (g_ro.shapes[i].kind == OV_MARK) ro_mark(c.vp, &g_ro.shapes[i]);
    }
    int screen = g_ro.n;
    if (g_ro.sw > 0 && g_ro.sh > 0 && ro_font()) ro_labels(c.vp, n);
    g_ro.last_n = g_ro.n;
    if (!g_ro.n) return;
    ID3D11DeviceContext *x = g_d3d.ctx;
    if (!ro_upload(x)) return;
    if (space > g_ro.n) space = g_ro.n;
    if (plain > g_ro.n) plain = g_ro.n;
    if (rings > g_ro.n) rings = g_ro.n;
    if (screen > g_ro.n) screen = g_ro.n;
    c.px[0] = port.Width > 0 ? 1.0f / port.Width : 0;   // Direct3D 7's pixel centres, as the map's
    c.px[1] = port.Height > 0 ? -1.0f / port.Height : 0;
    c.px[2] = c.px[3] = 0;
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_ro.cb, 0, NULL, &c, 0, 0);
    ID3D11DepthStencilView *dsv = d->target->zbuf ? d->target->zbuf->dsv : NULL;
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &d->target->rtv, dsv);
    ID3D11DeviceContext_RSSetViewports(x, 1, &port);
    // alpha blended (SRCALPHA / INVSRCALPHA), depth tested LESSEQUAL and not written, no culling
    ID3D11DeviceContext_OMSetBlendState(x, rd3_cache(g_rd3.blends, &g_rd3.n_blend, 32, 1 | D3DBLEND_SRCALPHA << 1 | D3DBLEND_INVSRCALPHA << 5, rd3_mk_blend), NULL, 0xFFFFFFFF);
    ID3D11DeviceContext_OMSetDepthStencilState(x, rd3_cache(g_rd3.depths, &g_rd3.n_depth, 32, 1 | D3DCMP_LESSEQUAL << 2, rd3_mk_depth), 0);
    ID3D11DeviceContext_RSSetState(x, rd3_cache(g_rd3.rasters, &g_rd3.n_raster, 8, D3DCULL_NONE, rd3_mk_raster));
    ro_bind(x);
    if (space && g_rg_ov_srv) {   // the space's (ro_space_tiles): the levels' pictures, at the far depth
        rg_ov_consts(c.gov, c.gol);
        c.px[2] = 1;
        ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_ro.cb, 0, NULL, &c, 0, 0);
        ID3D11DeviceContext_PSSetShader(x, g_ro.pss, NULL, 0);
        ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 1, &g_ro.cb);   // (ro_bind: the vertex shader's alone)
        ID3D11DeviceContext_PSSetShaderResources(x, 1, 1, &g_rg_ov_srv);
        ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &g_ro.samp);
        ID3D11DeviceContext_Draw(x, (UINT)space, 0);
        ID3D11ShaderResourceView *none = NULL;   // (the next frame draws into it)
        ID3D11DeviceContext_PSSetShaderResources(x, 1, 1, &none);
        c.px[2] = 0;
        ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_ro.cb, 0, NULL, &c, 0, 0);
    }
    if (plain > space) {
        ID3D11DeviceContext_PSSetShader(x, g_ro.ps, NULL, 0);
        ID3D11DeviceContext_Draw(x, (UINT)(plain - space), (UINT)space);
    }
    if (rings > plain) {
        ID3D11DeviceContext_PSSetShader(x, g_ro.pst, NULL, 0);
        ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &ring);
        ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &g_ro.samp);
        ID3D11DeviceContext_Draw(x, (UINT)(rings - plain), (UINT)plain);
    }
    if (g_ro.n > rings) {   // the screen's: in the view's pixels already (the identity), no depth test
        static const float ident[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
        memcpy(c.vp, ident, sizeof c.vp);
        c.px[0] = c.px[1] = 0;
        ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_ro.cb, 0, NULL, &c, 0, 0);
        ID3D11DeviceContext_OMSetDepthStencilState(x, rd3_cache(g_rd3.depths, &g_rd3.n_depth, 32, 0, rd3_mk_depth), 0);
        if (screen > rings) {
            ID3D11DeviceContext_PSSetShader(x, g_ro.ps, NULL, 0);
            ID3D11DeviceContext_Draw(x, (UINT)(screen - rings), (UINT)rings);
        }
        if (g_ro.n > screen) {
            ID3D11DeviceContext_PSSetShader(x, g_ro.pst, NULL, 0);
            ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &g_ro.font);
            ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &g_ro.samp);
            ID3D11DeviceContext_Draw(x, (UINT)(g_ro.n - screen), (UINT)screen);
        }
    }
    g_rd3.bound = 0;   // the game's next draw binds all its states again (its texture, its sampler)
}
// before a draw: the map is done when the game draws without the depth test after it
internal void rd3_overlay_before(rd_device *d) {
    if (g_rd3.scene_seen && !g_rd3.overlay_done && !d->rs[D3DRENDERSTATE_ZENABLE]) rd3_overlay(d);
}
// at the scene's end: drawn if the interface came without such a draw; the next frame looks again
internal void rd3_overlay_frame_end(rd_device *d) {
    if (g_rd3.scene_seen && !g_rd3.overlay_done) rd3_overlay(d);
    g_rd3.scene_seen = g_rd3.overlay_done = 0;
}
#else   // Linux, macOS: no own renderer, so the overlay is never drawn - the pipe's overlay counts no vertices
internal void ro_counts(int *last, int *cap, int *cut) { *last = 0; *cap = 0; *cut = 0; }
internal int ro_detail_now(float *ppt) { *ppt = 0; return OVD_NEAR; }
#endif
