/* /26LAFF: the 11CCDB / 12CTIL beams are NBG1, in front of both the
 * stage and the VDP1 sprites. _LaffLight (0x26ea38) is a separate set
 * of meter bulbs. Use the NBG1 initializer referenced from 0x298c50.
 * In the USA overlay, dx=0x9600, dy=0x10000, ratio=21. The 32-part
 * blend and one-line origin match the Ymir captures of the bare wall. */
static void laff_light_draw(sidescrl_phase *p) {
    const uint8_t *nbg = overlay_at(p, 0x2b982cu, 0x42);
    if (!nbg || p->map.plane_count < 3u) return;
    const scrl_tile_cache *light = &p->map.planes[2].tiles;
    if (light->status != SCRL_TC_OK || !light->width_px || !light->height_px) return;
    const unsigned dx = layout_word(nbg + 0x18), dy = layout_word(nbg + 0x1c);
    const unsigned scene = 1u + (nbg[0x40] & 31u);
    const unsigned camera = (unsigned)laff_display_camera(p);
    unsigned columns[SCR_W];
    for (unsigned x = 0; x < SCR_W; ++x)
        columns[x] = (camera + ((x * dx) >> 16)) % light->width_px;

    /* The first active row is one. Keep the top border opaque black. */
    for (unsigned x = 0; x < SCR_W; ++x) {
        uint8_t *dst = p->frame_rgba + x * 4u;
        dst[0] = dst[1] = dst[2] = 0;
        dst[3] = 255;
    }
    for (unsigned y = 1; y < SCR_H; ++y) {
        unsigned sy = ((y - 1u) * dy) >> 16;
        if (sy >= light->height_px) break;
        uint8_t *dst = p->frame_rgba + y * SCR_W * 4u;
        for (unsigned x = 0; x < SCR_W; ++x, dst += 4) {
            int index = scrl_tilecache_cram(light, columns[x], sy);
            if (index <= 0 || index >= 1024) continue;
            const uint8_t *src = p->palette + 4u * (unsigned)index + 1u;
            for (unsigned c = 0; c < 3; ++c)
                dst[c] = (uint8_t)((scene * dst[c] + (32u - scene) * src[c]) >> 5);
        }
    }
}
