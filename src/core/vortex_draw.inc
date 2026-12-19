/* 17VORTEX. The coloured rings are plane B, behind a rotating bitmap.
 * A shard replaces the bitmap in the colour calculation. Blending against
 * the already composed framebuffer would apply the bitmap twice. */
static int vortex_ring_dot(const sidescrl_phase *p, unsigned x, unsigned y) {
    int dot = scrl_tilecache_pixel(&p->map.planes[1].tiles, x, y + 48u);
    return dot > 0 ? dot : 0;
}

/* _RedShard is embedded in 03CODE. Each 12-byte tagANIM points to a
 * tagSHAPE, then a sprite descriptor and finally a raw indexed bitmap. */
static void vortex_draw_wave(sidescrl_phase *p, const vortex_ring *r,
                             unsigned age, const uint8_t *const *rings) {
    const uint8_t *anim = overlay_at(p, 0x261240, 16 * 12);
    if (!anim || age < 5 + r->yield_delay || age >= 542 || !r->mask) return;
    /* Position and the animation callback sample different sides of
     * CreateWave's yield. Keep glass hit timing on the level clock. */
    age -= r->yield_delay;
    unsigned tick = (age - 2 - r->yield_delay) % (16 * 3);
    for (unsigned i = 0; i < 16; ++i, anim += 12) {
        unsigned hold = layout_word(anim + 4);
        if (tick < hold) break;
        if (i == 15) return;
        tick -= hold;
    }
    const uint8_t *shape = overlay_at(p, layout_word(anim), 16);
    const uint8_t *sprite = shape ? overlay_at(p, layout_word(shape + 12), 12) : NULL;
    if (!sprite) return;
    uint32_t addr = layout_word(sprite + 8);
    const uint8_t *bitmap = overlay_at(p, addr, 16);
    if (!bitmap || layout_word(bitmap + 4) != 1 ||
        memcmp(bitmap + 10, "\x12\x34\x56\x78\x9a\xbc", 6)) return;
    int w = (int)(layout_word(bitmap) >> 16), h = (int)(layout_word(bitmap) & 65535u);
    int ax = (int)(layout_word(sprite) >> 16), ay = (int)(layout_word(sprite) & 65535u);
    if (!w || !h || w > 512 || h > 256 || ax > w || ay > h ||
        (layout_word(bitmap + 8) >> 16) * 4u != (unsigned)(w*h) ||
        !overlay_at(p, addr, 16u + (unsigned)(w*h))) return;

    /* CGlass::MoveUp (0x283580). The displayed VDP1 list trails physics by
     * two ticks. Radius uses the previous cubic scale, size the current one. */
    int size = 60 + ((int)age - 4) / 2;
    int prior = 60 + ((int)age - 5) / 2;
    int scale = size * size * size >> 16;
    int radius = (prior * prior * prior >> 16) * VORTEX_TURN / 460;
    int angle = r->angle + (int)r->speed * (2 + (int)r->yield_delay) * 512;
    /* Loader 0x2061fc / 0x2078c0. Truncate anchor and size separately
     * before projecting both inclusive endpoints with signed shifts. */
    int proj = -(int)p->projection_px;
    int left = ax * scale >> 8, top = ay * scale >> 8;
    int dx = (left * proj) >> 6, dy = (top * proj) >> 6;
    int dw = 1 - dx - ((((w * scale) >> 8) - left) * proj >> 6);
    int dh = 1 - dy - ((((h * scale) >> 8) - top) * proj >> 6);
    for (int j = 14; j >= 0; --j) {
        if (!(r->mask & (1u << j))) continue;
        int wx, wy;
        vortex_xy(angle + j * 0x4000, radius, &wx, &wy);
        int x0 = 159 + ((wx * proj) >> 16) + dx;
        int y0 = 111 + ((wy * proj) >> 16) + dy;
        for (int y = 0; y < dh; ++y) {
            unsigned py = (unsigned)(y0 + y);
            if (py >= SCR_H) continue;
            int v = (2*y + 1) * h / (2*dh);
            for (int x = 0; x < dw; ++x) {
                unsigned px = (unsigned)(x0 + x);
                if (px >= SCR_W) continue;
                int u = (2*x + 1) * w / (2*dw);
                unsigned dot = bitmap[16 + v*w + u];
                if (!dot) continue;
                const uint8_t *glass = p->palette + 4*(512 + dot) + 1;
                const uint8_t *bg = rings[vortex_ring_dot(p, px, py)];
                uint8_t *dst = p->frame_rgba + 4*(py*SCR_W + px);
                for (int k = 0; k < 3; ++k)
                    dst[k] = (uint8_t)((glass[k] * 21 + bg[k] * 11) >> 5);
            }
        }
    }
}

/* CBlueHead (0x282b1c) passes _BlueHeadAnim_3D to CRender. Unlike the
 * embedded glass textures, these frames use 04STXT addresses and bank 0. */
static void vortex_blue_sprite(sidescrl_phase *p, const uint8_t *const *rings,
                               uint32_t table, unsigned tick, int cx, int cy) {
    int projected = table == 0x232454u;
    unsigned count = table == 0x23262cu ? 7u : 9u;
    const uint8_t *anim = overlay_at(p, table, count * 12);
    if (!anim) return;
    unsigned hold = layout_word(anim + 4);
    if (!hold) return;
    unsigned frame = (tick / hold) % count;
    const uint8_t *shape = overlay_at(p, layout_word(anim + 12 * frame), 16);
    const uint8_t *sprite = shape ? overlay_at(p, layout_word(shape + 12), 12) : NULL;
    if (!sprite) return;
    uint32_t addr = layout_word(sprite + 8);
    if (addr < 0x25c08000u) return;
    size_t off = addr - 0x25c08000u;
    if (off > p->textures_size || p->textures_size - off < 16) return;
    const uint8_t *bitmap = (const uint8_t *)p->textures + off;
    int w = (int)(layout_word(bitmap) >> 16), h = (int)(layout_word(bitmap) & 65535u);
    int ax = (int)(layout_word(sprite) >> 16), ay = (int)(layout_word(sprite) & 65535u);
    if (!w || !h || w > 512 || h > 256 || ax > w || ay > h ||
        layout_word(bitmap + 4) != (table == 0x23262cu ? 2u : 1u) ||
        (layout_word(bitmap + 8) >> 16) * 4u != (unsigned)(w*h) ||
        p->textures_size - off - 16 < (unsigned)(w*h)) return;

    /* Loader 0x207ce4 builds -65536 / depth, indexed by the camera-relative
     * 8.8 Z at 0x2078c0. Camera Z is -10 units in this scene. */
    int dx = -ax, dy = -ay, dw = w, dh = h;
    if (projected) {
        int depth = (0xa0000 + p->vortex.blue_z) >> 8;
        if (depth <= 0) return;
        int proj = -65536 / depth;
        dx = (ax * proj) >> 6;
        dy = (ay * proj) >> 6;
        dw = 1 - dx - (((w - ax) * proj) >> 6);
        dh = 1 - dy - (((h - ay) * proj) >> 6);
    }
    for (int y = 0; y < dh; ++y) {
        unsigned py = (unsigned)(cy + dy + y);
        if (py >= SCR_H) continue;
        int row = (2*y + 1) * h / (2*dh);
        for (int x = 0; x < dw; ++x) {
            unsigned px = (unsigned)(cx + dx + x);
            if (px >= SCR_W) continue;
            int col = (2*x + 1) * w / (2*dw);
            unsigned dot = bitmap[16 + row*w + col];
            if (!dot) continue;
            const uint8_t *head = p->palette + 4*dot + 1;
            const uint8_t *bg = rings[vortex_ring_dot(p, px, py)];
            uint8_t *dst = p->frame_rgba + 4*(py*SCR_W + px);
            for (int k = 0; k < 3; ++k)
                dst[k] = (uint8_t)((head[k] * 31 + bg[k]) >> 5);
        }
    }
}

static void vortex_draw_blue_head(sidescrl_phase *p, const uint8_t *const *rings) {
    const vortex_state *v = &p->vortex;
    if (!p->textures || v->ticks < 2) return;
    unsigned tick = v->ticks - 2;
    if (!v->blue_tick || tick <= v->blue_tick) {
        vortex_blue_sprite(p, rings, 0x232454, tick, 159, 111);
        return;
    }
    /* BuzzTheHealthBar (282d30) switches to screen coordinates in 8.8.
     * Reconstruct the flight from the contact tick, so pauses and repeated
     * renders cannot advance it. The last sparkle lives for ten yields. */
    unsigned age = tick - v->blue_tick;
    if (age >= 130) return;
    int x = 0, y = 0, vx = 0x400, vy = 0x400;
    for (unsigned i = 1; i <= age && i <= 120; ++i) {
        /* An early pickup still receives 08010007 from 2747fa until Z
         * reaches the plane. 282c66 writes XYZ, preserving the animation
         * and the two velocity accumulators in BuzzTheHealthBar. */
        if (v->blue_tick + i - 1 <= v->blue_floor) x = y = 0;
        vx += (0x5c00 - x) / 32;
        vy += (0x6400 - y) / 8;
        if (vx > 0x400) vx = 0x400;
        if (vx < -0x400) vx = -0x400;
        if (vy > 0x433) vy = 0x433;
        if (vy < -0x433) vy = -0x433;
        x += vx;
        y += vy;
        /* 282dd0 tests the low three clock bits. At the US sound-load
         * anchor the Saturn counter is 331. CBlueSparkle::Brain: 282f4c. */
        if (!((331u + v->blue_tick + i - 1) & 7u) && age - i < 10)
            vortex_blue_sprite(p, rings, 0x23262c, age - i + 1,
                               159 + (x >> 8), 111 - (y >> 8));
    }
    /* Disappear (282e24) keeps the last horizontal position. */
    for (unsigned i = 120; i < age; ++i) {
        if (y > 0x77ff) return;
        y += 0x400;
    }
    vortex_blue_sprite(p, rings, 0x232214, age, 159 + (x >> 8), 111 - (y >> 8));
}

static void vortex_draw(sidescrl_phase *p) {
    const vortex_state *v = &p->vortex;
    const uint8_t *amap = p->amap;
    if (!amap || p->amap_size < 512u * 256u || p->map.plane_count < 2) return;
    const uint8_t *rings[256];
    unsigned cycle = (v->ticks / 2) % 255;
    rings[0] = p->palette + 4*(256 + amap[127*512 + 256]) + 1;
    for (unsigned i = 1; i <= 255; ++i)
        rings[i] = p->palette + 4*(769 + (i - 1 + 255 - cycle) % 255) + 1;

    /* CRotScroller::Brain (0x261760), 8.8 trigonometry to signed 10-bit
     * fractional VDP2 coefficients. Quantize BEFORE incrementing each row. */
    int nc, s;
    vortex_xy(-3 * (int)(v->ticks & 1023u) * 256, 256, &nc, &s);
    int a = (-nc * 176) >> 6, b = (-s * 176) >> 6, d = (s * 176) >> 6;
    uint8_t *under = stage_body_ring_plane(p->scene_body);
    uint8_t *dst = p->frame_rgba;
    for (unsigned y = 0; y < SCR_H; ++y) {
        int u = 256 * 1024 - 160 * a + ((int)y - 111) * b;
        int w = 127 * 1024 - 160 * d + ((int)y - 111) * a;
        for (unsigned x = 0; x < SCR_W; ++x, u += a, w += d, dst += 4) {
            unsigned dot = amap[((w >> 10) & 255) * 512 + ((u >> 10) & 511)];
            const uint8_t *grey = p->palette + 4*(256 + dot) + 1;
            int index = vortex_ring_dot(p, x, y);
            /* The palette cycle takes effect on the last visible scanline. */
            if (y + 1 == SCR_H && !(v->ticks & 1u) && index) index = index == 1 ? 255 : index - 1;
            const uint8_t *bg = rings[index];
            if (under) {
                memcpy(under, bg, 3);
                under[3] = 255;
                under += 4;
            }
            for (int k = 0; k < 3; ++k)
                dst[k] = index ? (uint8_t)((grey[k] * 26 + bg[k] * 6) >> 5) : grey[k];
            dst[3] = 255;
        }
    }
    if (!v->period) return;
    unsigned time = v->ticks % v->period;
    for (unsigned i = v->ring_count; i > 1; --i) {
        const vortex_ring *r = &v->rings[i - 2];
        if (r->mask) vortex_draw_wave(p, r, (time + v->period - r->spawn_frame) % v->period, rings);
    }
    vortex_draw_blue_head(p, rings);
}
