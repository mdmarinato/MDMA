/* SPDX-License-Identifier: GPL-3.0-only */
static void panel_circle(int x, int y, int radius, uint16_t line, uint16_t fill, int level)
{
    for (int dy = -radius; dy <= radius; ++dy)
        for (int dx = -radius; dx <= radius; ++dx) {
            const int square = dx * dx + dy * dy;
            if (square > radius * radius) continue;
            if (square >= (radius - 1) * (radius - 1)) cv_pset(x + dx, y + dy, line);
            else if (radius - dy < level) cv_pset(x + dx, y + dy, fill);
        }
}

typedef struct { int x, y, width, height; } PanelRect;

static int panel_overlap(PanelRect a, PanelRect b)
{
    const int x0 = a.x > b.x ? a.x : b.x, y0 = a.y > b.y ? a.y : b.y;
    const int x1 = a.x + a.width < b.x + b.width ? a.x + a.width : b.x + b.width;
    const int y1 = a.y + a.height < b.y + b.height ? a.y + a.height : b.y + b.height;
    return x1 > x0 && y1 > y0 ? (x1 - x0) * (y1 - y0) : 0;
}

static void panel_stage(void)
{
    static const char *const tag[] = {"DRUMS","BASS","PLUCK","LEAD","AMB","SPARK"};
    int x[LAYER_COUNT], y[LAYER_COUNT];
    PanelRect boxes[10] = {{10,57,29,14},{201,57,29,14},{10,190,29,14},{201,190,29,14}};
    unsigned boxes_used = 4;
    panel_header("MAP",display_palette->accent);
    panel_footer(51,false);
    panel_text(170,51,1,map_static?display_palette->accent:PANEL_OFF,ALIGN_RIGHT,map_static?"STATIC":"MOTION");
    if(queued_city>=CITY_COUNT){
        if(listen_mask==63u)panel_fill_banner(95,34,ALIGN_CENTER);
        else panel_listen_note(34,ALIGN_CENTER,95);
    }
    cv_rect(5, 55, 230, 151, PANEL_ROW);
    cv_line(6, 130, 233, 130, PANEL_DIM);
    cv_line(120, 56, 120, 204, PANEL_DIM);
    panel_text(10, 67, 1, PANEL_OFF, ALIGN_LEFT, "HPF");
    panel_text(230, 67, 1, PANEL_OFF, ALIGN_RIGHT, "HPF");
    panel_text(10, 201, 1, PANEL_OFF, ALIGN_LEFT, "LPF");
    panel_text(230, 201, 1, PANEL_OFF, ALIGN_RIGHT, "LPF");
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = layer_order[i];
        const uint8_t *mix = panel_mix[active_city][layer];
        const uint32_t live=!map_static && stage_enabled && groove_enabled ? stage_mix[layer]:pack_controls(mix);
        const int pan=(int)(live>>8&127)-64, neutral = 30 + 36 * (int)i;
        x[layer] = neutral + pan * (pan < 0 ? neutral - 18 : 222 - neutral) / 64;
        y[layer] = 130 - ((int)(live>>16&127) - 64) * 120 / 127;
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = (selected_layer + i + 1) % LAYER_COUNT;
        const bool selected = layer == selected_layer, on = qa_ready_mask & (1u << layer);
        const int radius = selected ? 7 : 5;
        const int fill = on ? 2 * radius * panel_mix[active_city][layer][MIX_VOL] / 127 : 0;
        panel_circle(x[layer], y[layer], radius, on ? layer_ink[layer] : PANEL_OFF, layer_ink[layer], fill);
        if (selected) panel_circle(x[layer], y[layer], 11, layer_ink[layer], PANEL_BG, 0);
    }
    for (unsigned i = 0; i < LAYER_COUNT; ++i) {
        const unsigned layer = (selected_layer + LAYER_COUNT - i) % LAYER_COUNT;
        static const int8_t offsets[][2] = {{11,-7},{-37,-7},{11,7},{-37,7},{11,-21},{-37,-21},{-13,-31},{-13,23}};
        PanelRect best = {0};
        int best_score = 100000;
        for (unsigned candidate = 0; candidate < sizeof offsets / sizeof offsets[0]; ++candidate) {
            int left = x[layer] + offsets[candidate][0], top = y[layer] + offsets[candidate][1];
            PanelRect r = {left < 11 ? 11 : left > 203 ? 203 : left,
                           top < 56 ? 56 : top > 192 ? 192 : top, 26, 13};
            int score = 0;
            for (unsigned j = 0; j < boxes_used; ++j) score += panel_overlap(r, boxes[j]);
            for (unsigned j = 0; j < LAYER_COUNT; ++j)
                score += panel_overlap(r, (PanelRect){x[j]-6,y[j]-6,13,13});
            if (score < best_score) { best_score = score; best = r; }
        }
        boxes[boxes_used++] = best;
        cv_rect(best.x, best.y, best.width, best.height, PANEL_BG);
        const bool selected = layer == selected_layer;
        if (selected) panel_box(best.x, best.y, best.width, best.height, layer_ink[layer]);
        panel_text(best.x + 4, best.y + 10, 1, selected ? layer_ink[layer] : C_WHITE, ALIGN_LEFT, tag[layer]);
    }
    panel_cards();
}
