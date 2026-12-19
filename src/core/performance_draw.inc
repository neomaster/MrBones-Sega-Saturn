/* VDP1 meshes from the same overlay as the attachment table. */
static void vortex_body_draw(sidescrl_phase *p) {
    const vortex_state *v = &p->vortex;
    unsigned slot = v->ticks >= 3 ? (v->ticks - 3) % 4 : 0;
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
            vortex_apply_piece(p, part, &loose);
            stage_body_draw_piece(p->scene_body, &loose, layout_word(row), p->frame_rgba);
            break;
        }
    }
    stage_body_pose pose = {0};
    vortex_apply_pose(p, &pose);
    stage_body_draw_pose(p->scene_body, &pose, p->frame_rgba, (unsigned)p->skel.segments, p->frames);
}

static void laff_draw(sidescrl_phase *p) {
    unsigned camera = (unsigned)laff_display_camera(p);
    scrl_map_draw(&p->map, p->palette, p->frame_rgba, SCR_W, SCR_H, camera);
    laff_junior_draw(p);
    stage_body_pose pose = {0};
    pose.config = p->body_config;
    pose.rotation[1] = 256;
    pose.scale = 256;
    pose.origin[1] = (111 - (int)p->initial.start_y + p->map.camera_y) * 1024;
    const laff_junior *j = &p->laff.junior;
    /* Detached objects and the body mask arrive two fields after submission. */
    unsigned slot = (p->frames + 2u) % 4;
    if (j->submitted[slot].config) pose.config = j->submitted[slot].config;
    if (pose.config != p->initial.config) {
        const uint8_t *cfg = overlay_at(p, pose.config, 72);
        pose.origin[1] = (111 + p->map.camera_y) * 1024 + LAFF_FLOOR - (int32_t)layout_word(cfg + 68);
    }
    laff_apply_pose(p, &pose);
    stage_body_draw_pose(p->scene_body, &pose, p->frame_rgba, (unsigned)p->skel.segments, p->frames);
    for (unsigned i = 0; i < LAFF_FRAGMENTS; ++i) {
        const laff_fragment *f = &j->fragments[i];
        if (!j->submitted[slot].part[i].live) continue;
        stage_body_pose loose = {0};
        loose.scale = 256;
        memcpy(loose.rotation, j->submitted[slot].part[i].rotation, sizeof loose.rotation);
        loose.origin[0] = (160 + (int)camera) * 1024 + p->laff.world_x + j->submitted[slot].part[i].x;
        loose.origin[1] = (111 + p->map.camera_y) * 1024 + LAFF_FLOOR + j->submitted[slot].part[i].y;
        stage_body_draw_piece(p->scene_body, &loose, f->model, p->frame_rgba);
    }
    laff_meter_draw(p);
}
