/* /17VORTEX, US. The angle advances in LevelSpecificState_Brain, while
 * InputTranslate updates the radius after the position is submitted. */
static void vortex_pose_origin(stage_body_pose *pose, int angle, int radius) {
    int nc, s;
    vortex_xy(angle, 256, &nc, &s);
    /* The two SH-2 shifts precede the X negation (27461a..274638).
     * Loose CVBones use signed division instead. */
    pose->origin[0] = -((-nc * radius) >> 8);
    pose->origin[1] = (s * radius) >> 8;
    pose->rotation[0] = 0x380;
    pose->rotation[1] = ((angle >> 8) + 0x300) & 1023;
    pose->tracks = 0x257d48u;
}

/* BreakMrBonesInVortex (274b14) and Hit_GenericVortex (2749ac) pass
 * BoneOrder[row].node + 0x94 to CVBone::MyMessage. Hanging updates X/Y,
 * leaving each detached part at the Z of its own joint. Sample the last
 * complete hierarchy once before following the removal chain. */
static void vortex_capture_depths(sidescrl_phase *p) {
    vortex_state *v = &p->vortex;
    unsigned t = v->ticks;
    if (v->blue_collected && v->blue_z > 0) v->blue_floor = t + 1;
    if (!t || !v->parts_count || !p->scene_body) return;
    unsigned prev = (t - 1) % 4;
    unsigned row = vortex_config(v, v->display[prev].config);
    if (row >= v->config) return;
    stage_body_pose before = {0};
    before.config = v->display[prev].config;
    before.scale = v->display[prev].scale;
    before.tick = t > 2 ? t - 2 : 0;
    vortex_pose_origin(&before, v->display[prev].angle, v->display[prev].radius);
    int32_t joints[FINALE_BODY_JOINTS][3];
    int count = stage_body_joints(p->scene_body, &before, joints);
    if (count <= 0) return;
    for (unsigned i = 0; i < v->parts_count && row < v->config; ++i) {
        vortex_piece *part = &v->pieces[i];
        const vortex_piece *old = &v->display[prev].pieces[i];
        if (part->state != VORTEX_HANG || (old->kind && old->state == VORTEX_HANG)) continue;
        const uint8_t *order = overlay_at(p, 0x28fbf0u + 40 * row, 16);
        if (!order || layout_word(order + 12) != part->kind) return;
        uint32_t node = layout_word(order + 8);
        if (node < 0x28ed80u || (node - 0x28ed80u) % 168u) return;
        unsigned joint = (node - 0x28ed80u) / 168u;
        if (joint >= (unsigned)count) return;
        part->depth = joints[joint][2];
        row = v->order[row].previous;
    }
}

static void vortex_apply_piece(const sidescrl_phase *p, const vortex_piece *part,
                               stage_body_pose *pose) {
    (void)p;
    pose->origin[2] = part->depth;
    pose->segment_turn = 128; /* CVBone::ManageMatrix, 0x283c78 */
}

static void vortex_apply_pose(const sidescrl_phase *p, stage_body_pose *pose) {
    const vortex_state *v = &p->vortex;
    /* VDP1 shows the submitted pose two retraces later. The MCplayer
     * track advances separately, two ticks behind the controller. */
    unsigned slot = v->ticks >= 2 ? (v->ticks - 2) % 4 : 0;
    unsigned radial = v->ticks >= 3 ? (v->ticks - 3) % 4 : 0;
    pose->config = v->ticks ? v->display[slot].config : p->body_config;
    pose->scale = v->ticks ? v->display[slot].scale : v->scale;
    pose->tick = v->ticks > 4 ? v->ticks - 4 : 0;
    int angle = v->ticks ? v->display[slot].angle : v->angle;
    int radius = v->ticks ? v->display[radial].radius : v->radius;
    vortex_pose_origin(pose, angle, radius);
    unsigned ending = v->display[slot].ending;
    if (ending) {
        /* TryEndingVortexLevel (274590..2745fa) truncates the per-tick
         * step once, before the 70 yields. */
        int elapsed = 71 - (int)ending;
        int heading = pose->rotation[1];
        pose->rotation[0] += elapsed * ((1024 - pose->rotation[0]) / 70);
        pose->rotation[1] += elapsed * ((512 - heading) / 70);
        pose->rotation[2] = elapsed * ((heading > 512 ? heading - 1024 : heading) / 70);
    }
}
