/* VDP1 meshes from the same overlay as the attachment table. */
static void vortex_body_draw(sidescrl_phase *p) {
    const vortex_state *v = &p->vortex;
    unsigned slot = v->ticks >= 4 ? v->ticks % 4 : 0;
    for (unsigned i = 0; i < v->parts_count; ++i) {
        const vortex_piece *part = &v->display[slot].pieces[i];
        if (part->state == VORTEX_ATTACHED || part->state == VORTEX_WAIT || part->scale <= 0) continue;
        for (unsigned k = 0; k < 6; ++k) {
            const uint8_t *row = overlay_at(p, p->piece_table + 8*k, 8);
            if (!row || layout_word(row + 4) != part->kind) continue;
            stage_body_pose loose = {0};
            memcpy(loose.rotation, part->spin, sizeof loose.rotation);
            loose.scale = part->scale;
            vortex_xy(part->angle, part->radius, &loose.origin[0], &loose.origin[1]);
            stage_body_draw_piece(p->scene_body, &loose, layout_word(row), p->frame_rgba);
            break;
        }
    }
    stage_body_pose pose = {0};
    pose.config = v->ticks ? v->display[slot].config : p->body_config;
    pose.tracks = 0x257d48u;
    pose.tick = v->ticks > 4 ? v->ticks - 4 : 0;
    int angle = v->ticks ? v->display[slot].angle : v->angle;
    pose.rotation[0] = 0x380;
    pose.rotation[1] = ((angle >> 8) + 0x300) & 1023;
    unsigned ending = v->display[slot].ending;
    if (ending) {
        /* TryEndingVortexLevel, 274590..2745fa. Divide each angular
         * displacement once, truncating toward zero before the 70 yields. */
        int age = 71 - (int)ending;
        int heading = pose.rotation[1];
        pose.rotation[0] += age * ((1024 - pose.rotation[0]) / 70);
        pose.rotation[1] += age * ((512 - heading) / 70);
        pose.rotation[2] = age * ((heading > 512 ? heading - 1024 : heading) / 70);
    }
    pose.scale = v->ticks ? v->display[slot].scale : v->scale;
    vortex_xy(angle, v->ticks ? v->display[slot].radius : v->radius, &pose.origin[0], &pose.origin[1]);
    stage_body_draw_pose(p->scene_body, &pose, p->frame_rgba, (unsigned)p->skel.segments, p->frames);
}

static void laff_draw(sidescrl_phase *p) {
    unsigned camera = (unsigned)laff_display_camera(p);
    scrl_map_draw(&p->map, p->palette, p->frame_rgba, SCR_W, SCR_H, camera);
    laff_junior_draw(p);
    stage_body_pose pose = {0};
    pose.config = p->body_config;
    pose.tracks = 0x27b058u;
    pose.tick = p->frames;
    if (p->laff.walk && (p->laff.good_jokes < 8 || p->laff.walk > 30)) {
        pose.tracks = 0x27be44u;
        pose.tick = p->laff.stride_tick;
    } else if (p->laff.speech_wait && p->frames < p->laff.gesture_end) {
        const uint8_t *line = laff_phrase(p, p->laff.current);
        const uint8_t *motion = line ? overlay_at(p, layout_word(line + 16), 4) : NULL;
        if (motion) {
            pose.tracks = layout_word(motion);
            pose.tick = p->laff.elapsed;
        }
    }
    pose.rotation[1] = 256;
    pose.scale = 256;
    pose.origin[0] = (159 + (int)camera) * 1024 + p->laff.positions[(p->frames + 1) % 5];
    pose.origin[1] = (111 - (int)p->initial.start_y + p->map.camera_y) * 1024;
    const laff_junior *j = &p->laff.junior;
    if (j->scatter && p->body_config != p->initial.config) {
        const uint8_t *cfg = overlay_at(p, p->body_config, 72);
        pose.origin[1] = (111 + p->map.camera_y) * 1024 + LAFF_FLOOR - (int32_t)layout_word(cfg + 68);
    }
    stage_body_draw_pose(p->scene_body, &pose, p->frame_rgba, (unsigned)p->skel.segments, p->frames);
    for (unsigned i = 0; i < LAFF_FRAGMENTS; ++i) {
        const laff_fragment *f = &j->fragments[i];
        if (!f->live) continue;
        stage_body_pose loose = {0};
        loose.scale = 256;
        loose.origin[0] = pose.origin[0] + f->x;
        loose.origin[1] = (111 + p->map.camera_y) * 1024 + LAFF_FLOOR + f->y;
        stage_body_draw_piece(p->scene_body, &loose, f->model, p->frame_rgba);
    }
    laff_meter_draw(p);
}
