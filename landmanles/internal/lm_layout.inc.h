/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 11 : Layout engine
 * ==========================================================================*/

typedef struct lm_inline_item {
    lm_node* node;
    int      start, len;
    float    w, h, line_h;
    uint8_t  atomic;
    uint8_t  space;
    uint8_t  br;
} lm_inline_item;

typedef struct lm_inline_builder {
    lm_inline_item* items;
    int   count;
    int   cap;
    lm_arena* arena;
    int   last_space;
    int   wrap;
    int   preserve;
} lm_inline_builder;

static float lm_resolve_len(lm_ctx* c, lm_len l, float base, float em) {
    switch (l.unit) {
    case BG_UNIT_PX: return l.v;
    case BG_UNIT_PCT: return base * l.v / 100.0f;
    case BG_UNIT_EM: return em * l.v;
    case BG_UNIT_VW: return (float)c->viewport_w * l.v / 100.0f;
    case BG_UNIT_VH: return (float)c->viewport_h * l.v / 100.0f;
    case BG_UNIT_AUTO: return 0.0f;
    case BG_UNIT_FR: return 0.0f;
    default: return l.v;
    }
}

static float lm_text_width_node(lm_node* n) {
    if (!n || n->type != BG_NODE_TEXT || !n->text) return 0.0f;
    int len = (int)lm_strlen_(n->text);
    return lm_text_advance(n->text, len, n->st.font_size,
                           lm_style_letter_spacing(&n->st), 1);
}

static int lm_text_is_blank_node(lm_node* n) {
    if (!n || n->type != BG_NODE_TEXT) return 1;
    if (!n->text) return 1;
    for (const char* p = n->text; *p; p++) {
        if (*p != ' ' && *p != '\n' && *p != '\r' && *p != '\t') return 0;
    }
    return 1;
}

static float lm_node_content_width_explicit(lm_ctx* c, lm_node* n, float base) {
    if (!n || n->type != BG_NODE_ELEMENT) return -1.0f;
    if (lm_len_is_auto(n->st.width)) return -1.0f;
    if (n->st.width.unit == BG_UNIT_PCT && base <= 0.0f) return -1.0f;
    float w = lm_resolve_len(c, n->st.width, base, n->st.font_size);
    if (n->st.box_sizing) {
        w -= lm_resolve_len(c, n->st.padding[1], base, n->st.font_size) +
             lm_resolve_len(c, n->st.padding[3], base, n->st.font_size) +
             n->st.border_w[1] + n->st.border_w[3];
    }
    if (w < 0.0f) w = 0.0f;
    return w;
}

static float lm_intrinsic_width(lm_ctx* c, lm_node* n, float max_w, int depth);
static float lm_intrinsic_height(lm_ctx* c, lm_node* n, float width, int depth);

static float lm_intrinsic_width(lm_ctx* c, lm_node* n, float max_w, int depth) {
    if (!n || depth > 12) return 0.0f;
    if (n->type == BG_NODE_TEXT) {
        return lm_text_width_node(n);
    }
    if (n->type != BG_NODE_ELEMENT) return max_w;
    if (n->st.display == BG_DISPLAY_NONE) return 0.0f;
    float fs = n->st.font_size;
    float pad = lm_resolve_len(c, n->st.padding[1], max_w, fs) +
                lm_resolve_len(c, n->st.padding[3], max_w, fs) +
                n->st.border_w[1] + n->st.border_w[3];
    float explicit_w = -1.0f;
    if (!lm_len_is_auto(n->st.width)) {
        if (n->st.width.unit == BG_UNIT_PCT) {
            if (max_w > 0.0f) explicit_w = max_w * n->st.width.v / 100.0f;
        } else {
            explicit_w = lm_resolve_len(c, n->st.width, max_w, fs);
        }
    }
    if (explicit_w >= 0.0f) {
        if (n->st.box_sizing) return explicit_w;
        return explicit_w + pad;
    }
    float inner = 0.0f;
    int is_row = (n->st.display == BG_DISPLAY_FLEX &&
                  (n->st.flex_dir == BG_FLEX_ROW || n->st.flex_dir == BG_FLEX_ROW_REVERSE));
    if (n->st.display == BG_DISPLAY_FLEX && is_row) {
        int item_count = 0;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type == BG_NODE_TEXT) {
                if (lm_text_is_blank_node(ch)) continue;
                inner += lm_intrinsic_width(c, ch, max_w - pad, depth + 1);
                item_count++;
            } else if (ch->type == BG_NODE_ELEMENT && ch->st.display != BG_DISPLAY_NONE &&
                       ch->st.position != BG_POS_ABSOLUTE && ch->st.position != BG_POS_FIXED) {
                inner += lm_intrinsic_width(c, ch, max_w - pad, depth + 1);
                inner += lm_resolve_len(c, ch->st.margin[1], max_w, ch->st.font_size) +
                         lm_resolve_len(c, ch->st.margin[3], max_w, ch->st.font_size);
                item_count++;
            }
        }
        if (item_count > 1) {
            inner += lm_resolve_len(c, n->st.gap, max_w, fs) * (float)(item_count - 1);
        }
    } else if (n->st.display == BG_DISPLAY_GRID) {
        int cols = 1;
        if (n->st.grid_template) {
            cols = 1;
            for (const char* p = n->st.grid_template; *p; p++) if (*p == ' ') cols++;
        }
        float cw = cols > 0 ? (max_w - pad) / (float)cols : max_w;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            float w = lm_intrinsic_width(c, ch, cw, depth + 1);
            if (w > inner) inner = w;
        }
        if (cols > 1) inner *= (float)cols;
    } else {
        int has_text = 0;
        float line_w = 0.0f;
        float best = 0.0f;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type == BG_NODE_TEXT) {
                has_text = 1;
                line_w += lm_intrinsic_width(c, ch, max_w - pad, depth + 1);
                if (line_w > best) best = line_w;
            } else if (ch->type == BG_NODE_ELEMENT) {
                if (ch->st.display == BG_DISPLAY_NONE) continue;
                if (ch->st.display == BG_DISPLAY_INLINE ||
                    ch->st.display == BG_DISPLAY_INLINE_BLOCK) {
                    has_text = 1;
                    line_w += lm_intrinsic_width(c, ch, max_w - pad, depth + 1) +
                              lm_resolve_len(c, ch->st.margin[1], max_w, ch->st.font_size) +
                              lm_resolve_len(c, ch->st.margin[3], max_w, ch->st.font_size);
                    if (line_w > best) best = line_w;
                } else {
                    float cw = lm_intrinsic_width(c, ch, max_w - pad, depth + 1);
                    if (cw > best) best = cw;
                    line_w = 0.0f;
                }
            }
        }
        if (line_w > best) best = line_w;
        (void)has_text;
        inner = best;
    }
    float total = inner + pad;
    if (max_w > 0.0f && total > max_w) total = max_w;
    if (!lm_len_is_auto(n->st.min_w)) {
        float mn = lm_resolve_len(c, n->st.min_w, max_w, fs);
        if (total < mn) total = mn;
    }
    return total;
}

static float lm_intrinsic_height(lm_ctx* c, lm_node* n, float width, int depth) {
    if (!n || depth > 12) return 0.0f;
    if (n->type == BG_NODE_TEXT) {
        return lm_style_line_height(&n->st);
    }
    if (n->type != BG_NODE_ELEMENT) return 0.0f;
    if (n->st.display == BG_DISPLAY_NONE) return 0.0f;
    float fs = n->st.font_size;
    if (!lm_len_is_auto(n->st.height)) {
        float h = lm_resolve_len(c, n->st.height, width, fs);
        if (h > 0.0f) return h;
    }
    float pad = lm_resolve_len(c, n->st.padding[0], width, fs) +
                lm_resolve_len(c, n->st.padding[2], width, fs) +
                n->st.border_w[0] + n->st.border_w[2];
    int is_col = (n->st.display == BG_DISPLAY_FLEX &&
                  (n->st.flex_dir == BG_FLEX_COLUMN || n->st.flex_dir == BG_FLEX_COLUMN_REVERSE));
    float inner = 0.0f;
    if (n->st.display == BG_DISPLAY_FLEX && is_col) {
        int n_items = 0;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type == BG_NODE_ELEMENT &&
                (ch->st.display == BG_DISPLAY_NONE ||
                 ch->st.position == BG_POS_ABSOLUTE || ch->st.position == BG_POS_FIXED)) continue;
            inner += lm_intrinsic_height(c, ch, width, depth + 1);
            inner += lm_resolve_len(c, ch->st.margin[0], width, ch->st.font_size) +
                     lm_resolve_len(c, ch->st.margin[2], width, ch->st.font_size);
            n_items++;
        }
        if (n_items > 1) {
            inner += lm_resolve_len(c, n->st.gap, width, fs) * (float)(n_items - 1);
        }
    } else if (n->st.display == BG_DISPLAY_FLEX || n->st.display == BG_DISPLAY_INLINE_BLOCK) {
        float mx = 0.0f;
        int has_text = 0;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            float h = lm_intrinsic_height(c, ch, width, depth + 1);
            if (ch->type == BG_NODE_TEXT) has_text = 1;
            if (h > mx) mx = h;
        }
        if (has_text) mx = LM_MAX(mx, lm_style_line_height(&n->st));
        inner = mx;
    } else {
        /* block flow: inline fragments estimate height by line box, block children accumulate their own height */
        float line_h = lm_style_line_height(&n->st);
        int pending = 0;
        float pending_w = 0.0f;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type == BG_NODE_ELEMENT) {
                if (ch->st.display == BG_DISPLAY_NONE) continue;
                if (ch->st.position == BG_POS_ABSOLUTE || ch->st.position == BG_POS_FIXED) continue;
                if (ch->tag == BG_TAG_OPTION) continue;
            }
            if (ch->type == BG_NODE_TEXT && (!ch->text || !ch->text[0])) continue;
            if (lm_node_is_inline_level(ch)) {
                float w = lm_intrinsic_width(c, ch, width, depth + 1);
                float h = lm_intrinsic_height(c, ch, width, depth + 1);
                if (h > line_h) line_h = h;
                pending_w += w;
                pending = 1;
                continue;
            }
            if (pending) {
                int lines = 1;
                if (width > 0.0f && pending_w > width) {
                    lines = (int)(pending_w / width) + 1;
                }
                inner += line_h * (float)lines;
                pending = 0;
                pending_w = 0.0f;
                line_h = lm_style_line_height(&n->st);
            }
            inner += lm_intrinsic_height(c, ch, width, depth + 1);
            inner += lm_resolve_len(c, ch->st.margin[0], width, ch->st.font_size) +
                     lm_resolve_len(c, ch->st.margin[2], width, ch->st.font_size);
        }
        if (pending) {
            int lines = 1;
            if (width > 0.0f && pending_w > width) {
                lines = (int)(pending_w / width) + 1;
            }
            inner += line_h * (float)lines;
        }
    }
    float total = inner + pad;
    if (!lm_len_is_auto(n->st.min_h)) {
        float mn = lm_resolve_len(c, n->st.min_h, width, fs);
        if (total < mn) total = mn;
    }
    return total;
}

/* ---- Inline content --------------------------------------------------- */
static void lm_inline_push(lm_inline_builder* b, lm_inline_item it) {
    if (b->count >= b->cap) {
        int newcap = b->cap ? b->cap * 2 : 128;
        lm_inline_item* arr = (lm_inline_item*)lm_arena_alloc(b->arena,
                                    sizeof(lm_inline_item) * (size_t)newcap);
        if (!arr) return;
        if (b->items) lm_memcpy_(arr, b->items, sizeof(lm_inline_item) * (size_t)b->count);
        b->items = arr;
        b->cap = newcap;
    }
    b->items[b->count++] = it;
}

static void lm_inline_add_text(lm_ctx* c, lm_node* tn, lm_inline_builder* b) {
    if (!tn->text) return;
    const char* s = tn->text;
    int len = (int)lm_strlen_(s);
    float fs = tn->st.font_size;
    float ls = lm_style_letter_spacing(&tn->st);
    int ws = tn->st.white_space;
    int preserve = (ws == BG_WS_PRE || ws == BG_WS_PRE_WRAP);
    int i = 0;
    while (i < len) {
        uint32_t cp = 0;
        int adv = lm_utf8_decode(s + i, len - i, &cp);
        if (cp == '\r') { i += adv; continue; }
        if (cp == '\n') {
            if (preserve) {
                lm_inline_item it;
                lm_memset_(&it, 0, sizeof(it));
                it.node = tn;
                it.br = 1;
                it.line_h = lm_style_line_height(&tn->st);
                lm_inline_push(b, it);
            } else {
                if (!b->last_space) {
                    lm_inline_item it;
                    lm_memset_(&it, 0, sizeof(it));
                    it.node = tn;
                    it.space = 1;
                    it.w = lm_text_advance(" ", 1, fs, ls, 0);
                    it.line_h = lm_style_line_height(&tn->st);
                    lm_inline_push(b, it);
                    b->last_space = 1;
                }
            }
            i += adv;
            continue;
        }
        if (cp == ' ' || cp == '\t') {
            if (preserve) {
                lm_inline_item it;
                lm_memset_(&it, 0, sizeof(it));
                it.node = tn;
                it.space = 1;
                it.start = i;
                it.len = adv;
                it.w = lm_text_advance(s + i, adv, fs, ls, 1);
                it.line_h = lm_style_line_height(&tn->st);
                lm_inline_push(b, it);
                b->last_space = 0;
            } else if (!b->last_space) {
                lm_inline_item it;
                lm_memset_(&it, 0, sizeof(it));
                it.node = tn;
                it.space = 1;
                it.w = lm_text_advance(" ", 1, fs, ls, 0);
                it.line_h = lm_style_line_height(&tn->st);
                lm_inline_push(b, it);
                b->last_space = 1;
            }
            i += adv;
            continue;
        }
        int start = i;
        int cjk = (cp >= 0x2E80);
        while (i < len) {
            uint32_t cp2 = 0;
            int adv2 = lm_utf8_decode(s + i, len - i, &cp2);
            if (cp2 == ' ' || cp2 == '\t' || cp2 == '\n' || cp2 == '\r') break;
            if (cjk && i > start) break;
            i += adv2;
            if (cjk) break;
        }
        if (i <= start) i += adv;
        lm_inline_item it;
        lm_memset_(&it, 0, sizeof(it));
        it.node = tn;
        it.start = start;
        it.len = i - start;
        it.w = lm_text_advance(s + start, i - start, fs, ls, 1);
        it.line_h = lm_style_line_height(&tn->st);
        lm_inline_push(b, it);
        b->last_space = 0;
    }
}

static void lm_inline_flatten(lm_ctx* c, lm_node* n, lm_inline_builder* b,
                              float avail_w, int depth) {
    if (!n || depth > 24) return;
    if (n->type == BG_NODE_TEXT) {
        lm_inline_add_text(c, n, b);
        return;
    }
    if (n->type != BG_NODE_ELEMENT) return;
    if (n->st.display == BG_DISPLAY_NONE) return;
    if (n->st.position == BG_POS_ABSOLUTE || n->st.position == BG_POS_FIXED) return;
    if (n->tag == BG_TAG_BR) {
        lm_inline_item it;
        lm_memset_(&it, 0, sizeof(it));
        it.node = n;
        it.br = 1;
        it.line_h = lm_style_line_height(&n->st);
        lm_inline_push(b, it);
        return;
    }
    if (n->tag == BG_TAG_OPTION) return;
    if (n->st.display == BG_DISPLAY_INLINE) {
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            lm_inline_flatten(c, ch, b, avail_w, depth + 1);
        }
        return;
    }
    /* atomic inline-block */
    lm_inline_item it;
    lm_memset_(&it, 0, sizeof(it));
    it.node = n;
    it.atomic = 1;
    float w = lm_intrinsic_width(c, n, avail_w, 0);
    float ml = lm_resolve_len(c, n->st.margin[3], avail_w, n->st.font_size);
    float mr = lm_resolve_len(c, n->st.margin[1], avail_w, n->st.font_size);
    if (!lm_len_is_auto(n->st.width)) {
        if (n->st.width.unit != BG_UNIT_PCT) w = lm_resolve_len(c, n->st.width, avail_w, n->st.font_size);
    }
    if (w > avail_w && avail_w > 0.0f) w = avail_w;
    it.w = w + ml + mr;
    it.h = lm_intrinsic_height(c, n, w, 0);
    it.line_h = LM_MAX(it.h, lm_style_line_height(&n->st));
    it.line_h = LM_MAX(it.h, it.line_h);
    lm_inline_push(b, it);
}

static void lm_text_add_run(lm_ctx* c, lm_node* tn, float x, float y,
                            int start, int len, float w, float line_h) {
    if (!tn) return;
    if (tn->run_count >= tn->run_cap) {
        int newcap = tn->run_cap ? tn->run_cap * 2 : 4;
        lm_text_run* arr = (lm_text_run*)lm_arena_alloc(&c->lay,
                               sizeof(lm_text_run) * (size_t)newcap);
        if (!arr) return;
        if (tn->runs) lm_memcpy_(arr, tn->runs, sizeof(lm_text_run) * (size_t)tn->run_count);
        tn->runs = arr;
        tn->run_cap = newcap;
    }
    lm_text_run* r = &tn->runs[tn->run_count++];
    r->x = x;
    r->y = y;
    r->w = w;
    r->line_h = line_h;
    r->start = start;
    r->len = len;
    r->flags = (uint8_t)((tn->st.underline ? 1 : 0) | (tn->st.strike ? 2 : 0));
}

static float lm_layout_node(lm_ctx* c, lm_node* n, float x, float y,
                            float avail_w, float avail_h, int h_definite,
                            float force_w, float force_h, int shrink);

static float lm_layout_inline_range(lm_ctx* c, lm_node* container,
                                    lm_node* first, lm_node* end,
                                    float cw, float y0) {
    lm_inline_builder b;
    lm_memset_(&b, 0, sizeof(b));
    b.arena = &c->lay;
    b.wrap = (container->st.white_space != BG_WS_NOWRAP);
    for (lm_node* ch = first; ch != end; ch = ch->next) {
        lm_inline_flatten(c, ch, &b, cw, 0);
    }
    if (b.count == 0) return 0.0f;
    float y = y0;
    int i = 0;
    float container_lh = lm_style_line_height(&container->st);
    while (i < b.count) {
        while (i < b.count && b.items[i].space) i++;
        if (i >= b.count) break;
        int start = i;
        float line_w = 0.0f;
        float line_h = container_lh;
        int last_non_space = -1;
        while (i < b.count) {
            lm_inline_item* it = &b.items[i];
            if (it->br) { i++; break; }
            if (it->space) {
                line_w += it->w;
                i++;
                continue;
            }
            int nowrap = it->node && it->node->st.white_space == BG_WS_NOWRAP;
            if (b.wrap && !nowrap && line_w + it->w > cw + 0.01f &&
                last_non_space >= start) {
                break;
            }
            line_w += it->w;
            last_non_space = i;
            if (it->line_h > line_h) line_h = it->line_h;
            i++;
            if (!b.wrap || nowrap) {
                /* keep absorbing when not wrapping */
            }
        }
        int line_end = i;
        float content_w = 0.0f;
        for (int k = start; k <= last_non_space && k < line_end; k++) {
            if (!b.items[k].br) content_w += b.items[k].w;
        }
        float offset = 0.0f;
        if (container->st.text_align == BG_TEXT_CENTER) offset = (cw - content_w) * 0.5f;
        else if (container->st.text_align == BG_TEXT_RIGHT) offset = cw - content_w;
        if (offset < 0.0f) offset = 0.0f;
        float px = container->content.x + offset;
        float top = y;
        for (int k = start; k < line_end; k++) {
            lm_inline_item* it = &b.items[k];
            if (it->br) continue;
            if (it->space) {
                if (it->start >= 0 && it->len > 0 && it->node) {
                    /* preserve painted width of pre whitespace */
                }
                px += it->w;
                continue;
            }
            if (it->atomic) {
                lm_node* an = it->node;
                float ml = lm_resolve_len(c, an->st.margin[3], cw, an->st.font_size);
                float mr = lm_resolve_len(c, an->st.margin[1], cw, an->st.font_size);
                float mt = lm_resolve_len(c, an->st.margin[0], cw, an->st.font_size);
                float ay = top + (line_h - it->h) * 0.5f;
                lm_layout_node(c, an, px + ml, ay + mt,
                               LM_MAX(0.0f, it->w - ml - mr), BG_INF, 0,
                               LM_MAX(0.0f, it->w - ml - mr), -1.0f, 1);
                px += it->w;
                continue;
            }
            lm_node* tn = it->node;
            float fs = tn->st.font_size;
            float text_y = top + (line_h - fs) * 0.5f;
            lm_text_add_run(c, tn, px, text_y, it->start, it->len, it->w, line_h);
            px += it->w;
        }
        (void)top;
        y += line_h;
        if (i == start) i++;
    }
    return y - y0;
}

/* ---- Block flow ------------------------------------------------------- */
static int lm_child_in_flow(lm_node* parent, lm_node* ch) {
    if (!ch) return 0;
    if (ch->type == BG_NODE_COMMENT) return 0;
    if (ch->type == BG_NODE_ELEMENT) {
        if (ch->st.display == BG_DISPLAY_NONE) return 0;
        if (ch->st.position == BG_POS_ABSOLUTE || ch->st.position == BG_POS_FIXED) return 0;
        if (ch->tag == BG_TAG_OPTION) return 0;
        if (ch->tag == BG_TAG_DIALOG && !(ch->flags & BG_NF_OPEN)) return 0;
        if (parent->tag == BG_TAG_DETAILS && !(parent->flags & BG_NF_OPEN) &&
            ch->tag != BG_TAG_SUMMARY) return 0;
    }
    if (ch->type == BG_NODE_TEXT) {
        if (!ch->text || !ch->text[0]) return 0;
    }
    return 1;
}

static float lm_layout_block_content(lm_ctx* c, lm_node* n, float cw, float ch,
                                     int h_definite) {
    float y = 0.0f;
    lm_node* child = n->first;
    while (child) {
        if (!lm_child_in_flow(n, child)) {
            child = child->next;
            continue;
        }
        if (lm_node_is_inline_level(child)) {
            lm_node* end = child;
            while (end && lm_node_is_inline_level(end) && lm_child_in_flow(n, end)) {
                end = end->next;
            }
            y += lm_layout_inline_range(c, n, child, end, cw, n->content.y + y);
            child = end;
        } else {
            y += lm_layout_node(c, child, n->content.x, n->content.y + y,
                                cw, ch, h_definite, -1.0f, -1.0f, 0);
            child = child->next;
        }
    }
    return y;
}

/* ---- Flex --------------------------------------------------------------- */
typedef struct lm_flex_item {
    lm_node* node;
    float    base;
    float    main;
    float    cross;
    float    ml, mr, mt, mb;
    float    outer_main;
    float    outer_cross;
} lm_flex_item;

static float lm_layout_node(lm_ctx* c, lm_node* n, float x, float y,
                            float avail_w, float avail_h, int h_definite,
                            float force_w, float force_h, int shrink);

static int lm_flex_collect(lm_node* n, lm_flex_item* items, int cap) {
    int count = 0;
    for (lm_node* ch = n->first; ch && count < cap; ch = ch->next) {
        if (ch->type != BG_NODE_ELEMENT) {
            if (ch->type == BG_NODE_TEXT && ch->text && lm_strlen_(ch->text) > 0) {
                /* text directly as anonymous flex item: skip, simplified handling */
            }
            continue;
        }
        if (!lm_child_in_flow(n, ch)) continue;
        items[count].node = ch;
        items[count].base = 0;
        items[count].main = 0;
        items[count].cross = 0;
        items[count].outer_main = 0;
        items[count].outer_cross = 0;
        count++;
    }
    /* stable sort by order */
    for (int i = 1; i < count; i++) {
        lm_flex_item key = items[i];
        int j = i - 1;
        while (j >= 0 && items[j].node->st.order > key.node->st.order) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = key;
    }
    return count;
}

static void lm_flex_resolve_margins(lm_ctx* c, lm_flex_item* it, float base) {
    lm_style* s = &it->node->st;
    it->ml = lm_resolve_len(c, s->margin[3], base, s->font_size);
    it->mr = lm_resolve_len(c, s->margin[1], base, s->font_size);
    it->mt = lm_resolve_len(c, s->margin[0], base, s->font_size);
    it->mb = lm_resolve_len(c, s->margin[2], base, s->font_size);
}

static float lm_flex_layout_row(lm_ctx* c, lm_node* n, float cw, float ch, int h_definite) {
    lm_flex_item items[256];
    int count = lm_flex_collect(n, items, 256);
    float gap = lm_resolve_len(c, n->st.gap, cw, n->st.font_size);
    int reverse = n->st.flex_dir == BG_FLEX_ROW_REVERSE;
    float content_x = n->content.x;
    float content_y = n->content.y;
    for (int i = 0; i < count; i++) {
        lm_node* it = items[i].node;
        lm_flex_resolve_margins(c, &items[i], cw);
        float basis = -1.0f;
        if (!lm_len_is_auto(it->st.flex_basis)) {
            basis = lm_resolve_len(c, it->st.flex_basis, cw, it->st.font_size);
            if (it->st.flex_basis.unit == BG_UNIT_PCT) basis = cw * it->st.flex_basis.v / 100.0f;
        } else if (!lm_len_is_auto(it->st.width)) {
            basis = lm_resolve_len(c, it->st.width, cw, it->st.font_size);
        } else {
            basis = lm_intrinsic_width(c, it, cw, 0);
        }
        if (basis < 0.0f) basis = 0.0f;
        items[i].base = basis;
        items[i].outer_main = basis + items[i].ml + items[i].mr;
    }
    /* line breaking */
    int line_start[64];
    int line_count[64];
    int lines = 0;
    int line_used = 0;
    float used = 0.0f;
    line_start[0] = 0;
    line_used = 0;
    for (int i = 0; i < count; i++) {
        float add = items[i].outer_main + (line_used > 0 ? gap : 0.0f);
        if (n->st.flex_wrap && line_used > 0 && used + add > cw + 0.01f) {
            line_count[lines] = line_used;
            lines++;
            if (lines >= 64) { lines = 63; line_count[lines] = 0; break; }
            line_start[lines] = i;
            line_used = 0;
            used = 0.0f;
            add = items[i].outer_main;
        }
        used += add;
        line_used++;
    }
    line_count[lines] = line_used;
    lines++;

    float line_y = 0.0f;
    for (int li = 0; li < lines; li++) {
        int s0 = line_start[li];
        int cnt = line_count[li];
        if (cnt <= 0) continue;
        float total = 0.0f;
        float total_grow = 0.0f;
        float total_shrink = 0.0f;
        for (int i = s0; i < s0 + cnt; i++) {
            total += items[i].outer_main;
            total_grow += items[i].node->st.flex_grow;
            total_shrink += items[i].node->st.flex_shrink * items[i].base;
            if (i > s0) total += gap;
        }
        float free = cw - total;
        if (free > 0.0f && total_grow > 0.0f) {
            for (int i = s0; i < s0 + cnt; i++) {
                float g = items[i].node->st.flex_grow;
                if (g > 0.0f) items[i].main = items[i].base + free * g / total_grow;
                else items[i].main = items[i].base;
            }
        } else if (free < 0.0f && total_shrink > 0.0f) {
            for (int i = s0; i < s0 + cnt; i++) {
                float s = items[i].node->st.flex_shrink * items[i].base;
                items[i].main = items[i].base + free * (s / total_shrink);
                if (items[i].main < 0.0f) items[i].main = 0.0f;
            }
        } else {
            for (int i = s0; i < s0 + cnt; i++) items[i].main = items[i].base;
        }
        float line_main_total = 0.0f;
        for (int i = s0; i < s0 + cnt; i++) {
            line_main_total += items[i].main + items[i].ml + items[i].mr;
            if (i > s0) line_main_total += gap;
        }
        float leftover = cw - line_main_total;
        float offset = 0.0f;
        float extra_gap = 0.0f;
        int just = n->st.justify;
        if (just == BG_ALIGN_CENTER) offset = leftover * 0.5f;
        else if (just == BG_ALIGN_END) offset = leftover;
        else if (just == BG_ALIGN_SPACE_BETWEEN && cnt > 1) extra_gap = leftover / (float)(cnt - 1);
        else if (just == BG_ALIGN_SPACE_AROUND && cnt > 0) {
            extra_gap = leftover / (float)cnt;
            offset = extra_gap * 0.5f;
        } else if (just == BG_ALIGN_SPACE_EVENLY && cnt > 0) {
            extra_gap = leftover / (float)(cnt + 1);
            offset = extra_gap;
        }
        if (offset < 0.0f) offset = 0.0f;
        if (extra_gap < 0.0f) extra_gap = 0.0f;
        /* measure height first */
        float line_cross = 0.0f;
        for (int i = s0; i < s0 + cnt; i++) {
            float h = lm_intrinsic_height(c, items[i].node, items[i].main, 0);
            items[i].outer_cross = h + items[i].mt + items[i].mb;
            if (items[i].outer_cross > line_cross) line_cross = items[i].outer_cross;
        }
        /* single line and container height known: line-box height is the container content height:
         * overflow handles extra content instead of growing the flex container. */
        if (h_definite && lines == 1) {
            line_cross = ch;
        }
        /* placement */
        float cursor = content_x + offset;
        int first = s0;
        int last = s0 + cnt - 1;
        if (reverse) {
            cursor = content_x + offset + leftover;
        }
        for (int idx = 0; idx < cnt; idx++) {
            int i = reverse ? (last - idx) : (first + idx);
            lm_node* it = items[i].node;
            float mx = cursor + items[i].ml;
            float my = line_y + items[i].mt;
            float align = n->st.align_items;
            if (it->st.align_self != BG_ALIGN_STRETCH) align = it->st.align_self;
            float fh = -1.0f;
            if (align == BG_ALIGN_CENTER) {
                my = line_y + (line_cross - items[i].outer_cross) * 0.5f + items[i].mt;
            } else if (align == BG_ALIGN_END) {
                my = line_y + (line_cross - items[i].outer_cross) + items[i].mt;
            } else if (align == BG_ALIGN_STRETCH) {
                fh = line_cross - items[i].mt - items[i].mb;
                if (fh < 0.0f) fh = 0.0f;
            }
            float used_h = lm_layout_node(c, it, mx, content_y + my,
                                          items[i].main, BG_INF, 0,
                                          items[i].main, fh, 1);
            (void)used_h;
            cursor += (reverse ? -(items[i].main + items[i].ml + items[i].mr + gap + extra_gap)
                               : (items[i].main + items[i].ml + items[i].mr + gap + extra_gap));
            if (reverse) cursor += 0.0f;
        }
        line_y += line_cross;
    }
    return line_y;
}

static float lm_flex_layout_col(lm_ctx* c, lm_node* n, float cw, float ch, int h_definite) {
    lm_flex_item items[256];
    int count = lm_flex_collect(n, items, 256);
    float gap = lm_resolve_len(c, n->st.gap, cw, n->st.font_size);
    int reverse = n->st.flex_dir == BG_FLEX_COLUMN_REVERSE;
    float content_x = n->content.x;
    float content_y = n->content.y;
    float available_h = h_definite ? ch : 0.0f;
    float basis_sum = 0.0f;
    float total_grow = 0.0f;
    for (int i = 0; i < count; i++) {
        lm_node* it = items[i].node;
        lm_flex_resolve_margins(c, &items[i], cw);
        float basis;
        if (!lm_len_is_auto(it->st.flex_basis)) {
            basis = lm_resolve_len(c, it->st.flex_basis, available_h, it->st.font_size);
        } else if (!lm_len_is_auto(it->st.height)) {
            basis = lm_resolve_len(c, it->st.height, available_h, it->st.font_size);
        } else {
            basis = lm_intrinsic_height(c, it, cw, 0);
        }
        items[i].base = LM_MAX(0.0f, basis);
        items[i].outer_main = items[i].base + items[i].mt + items[i].mb;
        basis_sum += items[i].outer_main + (i > 0 ? gap : 0.0f);
        total_grow += it->st.flex_grow;
        items[i].main = items[i].base;
    }
    float free = h_definite ? (available_h - basis_sum) : 0.0f;
    if (free > 0.0f && total_grow > 0.0f) {
        for (int i = 0; i < count; i++) {
            float g = items[i].node->st.flex_grow;
            items[i].main += free * g / total_grow;
        }
    } else if (free < 0.0f) {
        float total_shrink = 0.0f;
        for (int i = 0; i < count; i++) total_shrink += items[i].node->st.flex_shrink * items[i].base;
        if (total_shrink > 0.0f) {
            for (int i = 0; i < count; i++) {
                float s = items[i].node->st.flex_shrink * items[i].base;
                items[i].main += free * (s / total_shrink);
                if (items[i].main < 0.0f) items[i].main = 0.0f;
            }
        }
    }
    float total_used = 0.0f;
    for (int i = 0; i < count; i++) {
        total_used += items[i].main + items[i].mt + items[i].mb + (i > 0 ? gap : 0.0f);
    }
    float leftover = available_h - total_used;
    float offset = 0.0f;
    float extra_gap = 0.0f;
    int just = n->st.justify;
    if (available_h <= 0.0f) leftover = 0.0f;
    if (just == BG_ALIGN_CENTER) offset = leftover * 0.5f;
    else if (just == BG_ALIGN_END) offset = leftover;
    else if (just == BG_ALIGN_SPACE_BETWEEN && count > 1) extra_gap = leftover / (float)(count - 1);
    else if (just == BG_ALIGN_SPACE_AROUND && count > 0) {
        extra_gap = leftover / (float)count;
        offset = extra_gap * 0.5f;
    } else if (just == BG_ALIGN_SPACE_EVENLY && count > 0) {
        extra_gap = leftover / (float)(count + 1);
        offset = extra_gap;
    }
    if (offset < 0.0f) offset = 0.0f;
    if (extra_gap < 0.0f) extra_gap = 0.0f;
    float cursor = content_y + offset;
    int start_idx = reverse ? count - 1 : 0;
    int step = reverse ? -1 : 1;
    for (int k = 0, idx = start_idx; k < count; k++, idx += step) {
        lm_node* it = items[idx].node;
        float my = cursor + items[idx].mt;
        float align = n->st.align_items;
        if (it->st.align_self != BG_ALIGN_STRETCH) align = it->st.align_self;
        float fw = -1.0f;
        float mx = content_x + lm_resolve_len(c, it->st.margin[3], cw, it->st.font_size);
        if (align == BG_ALIGN_STRETCH) {
            fw = cw - items[idx].ml - items[idx].mr;
            if (fw < 0.0f) fw = 0.0f;
        } else if (align == BG_ALIGN_CENTER) {
            float w = lm_intrinsic_width(c, it, cw, 0);
            mx = content_x + (cw - w) * 0.5f;
        } else if (align == BG_ALIGN_END) {
            float w = lm_intrinsic_width(c, it, cw, 0);
            mx = content_x + cw - w;
        }
        float used_h = lm_layout_node(c, it, mx, my, cw, items[idx].main, 1,
                                      fw, items[idx].main, 1);
        (void)used_h;
        cursor += items[idx].main + items[idx].mt + items[idx].mb + gap + extra_gap;
    }
    float result_h = total_used;
    for (int i = 0; i < count; i++) {
        /* use actual layout height */
    }
    return result_h < 0.0f ? 0.0f : result_h;
}

/* ---- Grid --------------------------------------------------------------- */
typedef struct lm_grid_track { uint8_t kind; float v; } lm_grid_track;

static int lm_parse_grid_tracks(const char* tpl, lm_grid_track* tracks, int cap) {
    int n = 0;
    if (!tpl) return 0;
    const char* p = tpl;
    while (*p && n < cap) {
        while (*p && lm_is_space((unsigned char)*p)) p++;
        if (!*p) break;
        if (lm_strne_(p, "repeat", 6)) {
            const char* lp = p;
            while (*lp && *lp != '(') lp++;
            if (*lp == '(') {
                lp++;
                int reps = lm_atoi_(lp);
                while (*lp && *lp != ',') lp++;
                if (*lp == ',') lp++;
                const char* inner = lp;
                while (*lp && *lp != ')') lp++;
                char buf[128];
                int len = (int)(lp - inner);
                if (len > 127) len = 127;
                lm_memcpy_(buf, inner, (size_t)len);
                buf[len] = 0;
                char* s = lm_trim(buf);
                for (int r = 0; r < reps && n < cap; r++) {
                    if (lm_strne_(s, "1fr", 3)) {
                        tracks[n].kind = 2;
                        tracks[n].v = 1.0f;
                    } else {
                        lm_len l;
                        if (lm_parse_len(s, &l)) {
                            tracks[n].kind = (l.unit == BG_UNIT_PCT) ? 1 : 0;
                            tracks[n].v = l.v;
                        }
                    }
                    n++;
                }
                p = lp;
                if (*p == ')') p++;
                continue;
            }
        }
        char tok[64];
        int k = 0;
        while (*p && !lm_is_space((unsigned char)*p) && k < 63) tok[k++] = *p++;
        tok[k] = 0;
        if (lm_strne_(tok, "auto", 4)) {
            tracks[n].kind = 3;
            tracks[n].v = 0;
        } else if (lm_strstr_(tok, "fr")) {
            tracks[n].kind = 2;
            tracks[n].v = lm_parse_number_simple(tok);
        } else if (lm_strstr_(tok, "%")) {
            tracks[n].kind = 1;
            tracks[n].v = lm_parse_number_simple(tok);
        } else {
            tracks[n].kind = 0;
            tracks[n].v = lm_parse_number_simple(tok);
        }
        n++;
    }
    if (n == 0) {
        tracks[0].kind = 2;
        tracks[0].v = 1.0f;
        n = 1;
    }
    return n;
}

static float lm_layout_grid_content(lm_ctx* c, lm_node* n, float cw, float ch, int h_definite) {
    lm_grid_track tracks[32];
    int cols = lm_parse_grid_tracks(n->st.grid_template, tracks, 32);
    float gap = lm_resolve_len(c, n->st.gap, cw, n->st.font_size);
    float gap_cross = lm_resolve_len(c, n->st.gap_cross, cw, n->st.font_size);
    if (gap_cross <= 0.0f) gap_cross = gap;
    float widths[32];
    float used = 0.0f;
    float fr_sum = 0.0f;
    for (int i = 0; i < cols; i++) {
        widths[i] = 0.0f;
        if (tracks[i].kind == 0) widths[i] = tracks[i].v;
        else if (tracks[i].kind == 1) widths[i] = cw * tracks[i].v / 100.0f;
        else if (tracks[i].kind == 2) fr_sum += tracks[i].v;
        used += widths[i];
    }
    used += gap * (float)(cols - 1);
    float fr_space = cw - used;
    if (fr_space < 0.0f) fr_space = 0.0f;
    for (int i = 0; i < cols; i++) {
        if (tracks[i].kind == 2 && fr_sum > 0.0f) widths[i] = fr_space * tracks[i].v / fr_sum;
        if (tracks[i].kind == 3) widths[i] = fr_space / (float)cols;
    }
    float y = 0.0f;
    int idx = 0;
    for (lm_node* child = n->first; child; child = child->next) {
        if (child->type != BG_NODE_ELEMENT) continue;
        if (!lm_child_in_flow(n, child)) continue;
        int col = idx % cols;
        int row = idx / cols;
        float mx = n->content.x;
        for (int i = 0; i < col; i++) mx += widths[i] + gap;
        float my = n->content.y + y;
        if (row > 0) {
            /* line height is the max of the previous line */
        }
        float w = widths[col];
        float used_h = lm_layout_node(c, child, mx, my, w, BG_INF, 0,
                                      w, -1.0f, 1);
        if (used_h > 0.0f && col == cols - 1) {
            y += used_h + (row >= 0 ? 0.0f : 0.0f);
        } else if (col == cols - 1) {
            y += used_h;
        }
        idx++;
    }
    /* simplified: accumulate by per-line max height */
    y = 0.0f;
    int i2 = 0;
    int total = idx;
    while (i2 < total) {
        int rowcount = total - i2 < cols ? total - i2 : cols;
        float row_h = 0.0f;
        for (int k = 0; k < rowcount; k++) {
            lm_node* child = NULL;
            int seen = 0;
            for (lm_node* ch = n->first; ch; ch = ch->next) {
                if (ch->type != BG_NODE_ELEMENT || !lm_child_in_flow(n, ch)) continue;
                if (seen == i2 + k) { child = ch; break; }
                seen++;
            }
            if (child) {
                float h = child->box.h + child->m[0] + child->m[2];
                if (h > row_h) row_h = h;
            }
        }
        if (row_h <= 0.0f) row_h = 10.0f;
        /* reposition children of this line */
        int seen = 0;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type != BG_NODE_ELEMENT || !lm_child_in_flow(n, ch)) continue;
            if (seen >= i2 && seen < i2 + rowcount) {
                float dy = y - (ch->box.y - ch->m[0] - n->content.y);
                if (lm_absf(dy) > 0.001f) {
                    /* translate the entire subtree */
                    lm_node* stack[512];
                    int sp = 0;
                    stack[sp++] = ch;
                    while (sp > 0) {
                        lm_node* nn = stack[--sp];
                        nn->box.y += dy;
                        nn->content.y += dy;
                        for (lm_node* cc = nn->first; cc && sp < 512; cc = cc->next) stack[sp++] = cc;
                    }
                }
            }
            seen++;
        }
        y += row_h + gap_cross;
        i2 += rowcount;
    }
    if (y > 0.0f) y -= gap_cross;
    return y;
}

/* ---- Absolute positioning --------------------------------------------- */
static void lm_offset_subtree(lm_node* n, float dx, float dy) {
    if (!n) return;
    lm_node* stack[512];
    int sp = 0;
    stack[sp++] = n;
    while (sp > 0) {
        lm_node* nn = stack[--sp];
        nn->box.x += dx;
        nn->box.y += dy;
        nn->content.x += dx;
        nn->content.y += dy;
        for (lm_node* cc = nn->first; cc && sp < 512; cc = cc->next) stack[sp++] = cc;
    }
}

static void lm_layout_absolute(lm_ctx* c, lm_node* n, lm_rect cb) {
    lm_style* s = &n->st;
    float ml = lm_resolve_len(c, s->margin[3], cb.w, s->font_size);
    float mr = lm_resolve_len(c, s->margin[1], cb.w, s->font_size);
    float mt = lm_resolve_len(c, s->margin[0], cb.w, s->font_size);
    float mb = lm_resolve_len(c, s->margin[2], cb.w, s->font_size);
    int has_left = !lm_len_is_auto(s->left);
    int has_right = !lm_len_is_auto(s->right);
    int has_top = !lm_len_is_auto(s->top);
    int has_bottom = !lm_len_is_auto(s->bottom);
    float left = has_left ? lm_resolve_len(c, s->left, cb.w, s->font_size) : 0.0f;
    float right = has_right ? lm_resolve_len(c, s->right, cb.w, s->font_size) : 0.0f;
    float top = has_top ? lm_resolve_len(c, s->top, cb.h, s->font_size) : 0.0f;
    float bottom = has_bottom ? lm_resolve_len(c, s->bottom, cb.h, s->font_size) : 0.0f;
    int is_dialog = (n->tag == BG_TAG_DIALOG);
    float fw = -1.0f;
    float fh = -1.0f;
    if (!lm_len_is_auto(s->width)) {
        fw = lm_resolve_len(c, s->width, cb.w, s->font_size);
    } else if (has_left && has_right) {
        fw = cb.w - left - right - ml - mr;
    }
    if (!lm_len_is_auto(s->height)) {
        fh = lm_resolve_len(c, s->height, cb.h, s->font_size);
    } else if (has_top && has_bottom && !is_dialog) {
        fh = cb.h - top - bottom - mt - mb;
    }
    float px = cb.x;
    if (is_dialog) {
        float w = fw >= 0.0f ? fw : lm_intrinsic_width(c, n, cb.w, 0);
        px = cb.x + (cb.w - w) * 0.5f;
    } else if (has_left) {
        px = cb.x + left + ml;
    } else if (has_right) {
        px = cb.x + cb.w - right - mr;
    } else {
        px = cb.x + ml;
    }
    float py;
    if (is_dialog) {
        float h = fh >= 0.0f ? fh : lm_intrinsic_height(c, n, fw > 0 ? fw : cb.w, 0);
        py = cb.y + (cb.h - h) * 0.5f;
    } else if (has_top) {
        py = cb.y + top + mt;
    } else if (has_bottom) {
        py = cb.y + cb.h - bottom - mb;
    } else {
        py = cb.y + mt;
    }
    lm_layout_node(c, n, px, py, cb.w, cb.h, 1, fw, fh, 0);
    /* fall back to actual size when anchored right/bottom */
    if (!is_dialog && has_right && !has_left && fw < 0.0f) {
        float actual_w = n->box.w + ml + mr;
        float target = cb.x + cb.w - right - actual_w;
        if (lm_absf(target - n->box.x) > 0.01f) lm_offset_subtree(n, target - n->box.x, 0);
    }
    if (!is_dialog && has_bottom && !has_top && fh < 0.0f) {
        float actual_h = n->box.h + mt + mb;
        float target = cb.y + cb.h - bottom - actual_h;
        if (lm_absf(target - n->box.y) > 0.01f) lm_offset_subtree(n, 0, target - n->box.y);
    }
}

/* ---- Main layout function --------------------------------------------- */
static void lm_layout_node_children(lm_ctx* c, lm_node* n, float cw, float ch, int h_definite,
                                    float* out_h) {
    float measured = 0.0f;
    if (n->st.display == BG_DISPLAY_FLEX) {
        if (n->st.flex_dir == BG_FLEX_COLUMN || n->st.flex_dir == BG_FLEX_COLUMN_REVERSE) {
            measured = lm_flex_layout_col(c, n, cw, ch, h_definite);
        } else {
            measured = lm_flex_layout_row(c, n, cw, ch, h_definite);
        }
    } else if (n->st.display == BG_DISPLAY_GRID) {
        measured = lm_layout_grid_content(c, n, cw, ch, h_definite);
    } else if (n->st.display == BG_DISPLAY_INLINE && n->tag != BG_TAG_SPAN) {
        measured = lm_layout_block_content(c, n, cw, ch, h_definite);
    } else {
        measured = lm_layout_block_content(c, n, cw, ch, h_definite);
    }
    *out_h = measured;
    /* absolute / fixed children */
    lm_rect cb;
    cb.x = n->box.x + n->bw[3];
    cb.y = n->box.y + n->bw[0];
    cb.w = LM_MAX(0.0f, n->box.w - n->bw[1] - n->bw[3]);
    cb.h = LM_MAX(0.0f, n->box.h - n->bw[0] - n->bw[2]);
    for (lm_node* child = n->first; child; child = child->next) {
        if (child->type != BG_NODE_ELEMENT) continue;
        if (child->st.display == BG_DISPLAY_NONE) continue;
        if (child->st.position == BG_POS_ABSOLUTE) {
            lm_layout_absolute(c, child, cb);
        } else if (child->st.position == BG_POS_FIXED) {
            lm_rect vp;
            vp.x = 0;
            vp.y = 0;
            vp.w = (float)c->viewport_w;
            vp.h = (float)c->viewport_h;
            lm_layout_absolute(c, child, vp);
        }
    }
}

static float lm_layout_node(lm_ctx* c, lm_node* n, float x, float y,
                            float avail_w, float avail_h, int h_definite,
                            float force_w, float force_h, int shrink) {
    if (!n) return 0.0f;
    if (n->type == BG_NODE_TEXT) {
        return lm_style_line_height(&n->st);
    }
    if (n->type == BG_NODE_COMMENT) return 0.0f;
    lm_style* s = &n->st;
    if (s->display == BG_DISPLAY_NONE) {
        n->box.x = n->box.y = n->box.w = n->box.h = 0.0f;
        n->content = n->box;
        return 0.0f;
    }
    if (n->tag == BG_TAG_DIALOG && !(n->flags & BG_NF_OPEN)) {
        n->box.x = n->box.y = n->box.w = n->box.h = 0.0f;
        n->content = n->box;
        return 0.0f;
    }
    if (n->tag == BG_TAG_OPTION) return 0.0f;
    if (c->in_layout > 200) return 0.0f;
    c->in_layout++;

    float fs = s->font_size;
    float base_w = avail_w > 0.0f ? avail_w : (float)c->viewport_w;
    float em = fs;
    float ml = lm_resolve_len(c, s->margin[3], base_w, em);
    float mr = lm_resolve_len(c, s->margin[1], base_w, em);
    float mt = lm_resolve_len(c, s->margin[0], base_w, em);
    float mb = lm_resolve_len(c, s->margin[2], base_w, em);
    if (s->margin[3].unit == BG_UNIT_AUTO) ml = 0.0f;
    if (s->margin[1].unit == BG_UNIT_AUTO) mr = 0.0f;
    n->m[0] = mt; n->m[1] = mr; n->m[2] = mb; n->m[3] = ml;
    n->p[0] = lm_resolve_len(c, s->padding[0], base_w, em);
    n->p[1] = lm_resolve_len(c, s->padding[1], base_w, em);
    n->p[2] = lm_resolve_len(c, s->padding[2], base_w, em);
    n->p[3] = lm_resolve_len(c, s->padding[3], base_w, em);
    n->bw[0] = s->border_w[0];
    n->bw[1] = s->border_w[1];
    n->bw[2] = s->border_w[2];
    n->bw[3] = s->border_w[3];
    float extra_w = n->p[1] + n->p[3] + n->bw[1] + n->bw[3];
    float extra_h = n->p[0] + n->p[2] + n->bw[0] + n->bw[2];

    float content_w;
    if (force_w >= 0.0f) {
        content_w = force_w - extra_w;
    } else if (!lm_len_is_auto(s->width)) {
        float w = lm_resolve_len(c, s->width, base_w, em);
        content_w = s->box_sizing ? w - extra_w : w;
    } else if (shrink) {
        float intrinsic = lm_intrinsic_width(c, n, base_w, 0);
        content_w = intrinsic - extra_w;
    } else {
        content_w = base_w - ml - mr - extra_w;
    }
    if (content_w < 0.0f) content_w = 0.0f;
    /* min/max width */
    if (!lm_len_is_auto(s->max_w)) {
        float mx = lm_resolve_len(c, s->max_w, base_w, em);
        if (mx > 0.0f && content_w > mx) content_w = mx;
    }
    if (!lm_len_is_auto(s->min_w)) {
        float mn = lm_resolve_len(c, s->min_w, base_w, em);
        if (content_w < mn) content_w = mn;
    }
    if (shrink && force_w < 0.0f && !lm_len_is_auto(s->max_w) && content_w > base_w) {
        content_w = base_w;
    }

    float content_h;
    int definite_h = 0;
    if (force_h >= 0.0f) {
        content_h = force_h - extra_h;
        if (content_h < 0.0f) content_h = 0.0f;
        definite_h = 1;
    } else if (!lm_len_is_auto(s->height)) {
        if (s->height.unit == BG_UNIT_PCT && !h_definite) {
            content_h = -1.0f;
        } else {
            float h = lm_resolve_len(c, s->height, avail_h, em);
            content_h = s->box_sizing ? h - extra_h : h;
            if (content_h < 0.0f) content_h = 0.0f;
            definite_h = 1;
        }
    } else if (!lm_len_is_auto(s->min_h) && s->min_h.unit == BG_UNIT_PCT &&
               h_definite) {
        /* percentage min-height can be resolved early when parent height is known, aiding flex-child stretching */
        float mn = avail_h * s->min_h.v / 100.0f;
        content_h = mn > 0.0f ? mn : 0.0f;
        definite_h = 1;
    } else {
        content_h = -1.0f;
    }

    float px = x + ml;
    float py = y + mt;
    /* relative positioning offset */
    if (s->position == BG_POS_RELATIVE) {
        if (!lm_len_is_auto(s->left)) px += lm_resolve_len(c, s->left, base_w, em);
        else if (!lm_len_is_auto(s->right)) px -= lm_resolve_len(c, s->right, base_w, em);
        if (!lm_len_is_auto(s->top)) py += lm_resolve_len(c, s->top, avail_h, em);
        else if (!lm_len_is_auto(s->bottom)) py -= lm_resolve_len(c, s->bottom, avail_h, em);
    }
    if (s->position == BG_POS_ABSOLUTE || s->position == BG_POS_FIXED) {
        px = x;
        py = y;
        ml = mr = mt = mb = 0.0f;
    }
    n->box.x = px;
    n->box.y = py;
    n->box.w = content_w + extra_w;
    n->box.h = content_h >= 0.0f ? content_h + extra_h : extra_h;
    n->content.x = n->box.x + n->bw[3] + n->p[3];
    n->content.y = n->box.y + n->bw[0] + n->p[0] - n->scroll_y;
    n->content.w = content_w;
    n->content.h = content_h >= 0.0f ? content_h : 0.0f;
    n->scroll_content_w = content_w;
    n->scroll_content_h = content_h >= 0.0f ? content_h : 0.0f;

    float measured = 0.0f;
    int children_h_definite = definite_h;
    float child_avail_h = content_h >= 0.0f ? content_h : avail_h;
    if (n->tag == BG_TAG_INPUT || n->tag == BG_TAG_TEXTAREA ||
        n->tag == BG_TAG_SELECT || n->tag == BG_TAG_PROGRESS ||
        n->tag == BG_TAG_METER || n->tag == BG_TAG_SWITCH ||
        n->tag == BG_TAG_ICON || n->tag == BG_TAG_SPINNER ||
        n->tag == BG_TAG_CHART || n->tag == BG_TAG_GAUGE ||
        n->tag == BG_TAG_RATING || n->tag == BG_TAG_AVATAR ||
        n->tag == BG_TAG_SKELETON || n->tag == BG_TAG_IMG ||
        n->tag == BG_TAG_TITLE) {
        measured = 0.0f;
    } else if (n->tag == BG_TAG_DETAILS && !(n->flags & BG_NF_OPEN)) {
        /* only lay out summary */
        float y2 = 0.0f;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type != BG_NODE_ELEMENT || ch->tag != BG_TAG_SUMMARY) continue;
            y2 += lm_layout_node(c, ch, n->content.x, n->content.y + y2,
                                 content_w, child_avail_h, children_h_definite,
                                 -1.0f, -1.0f, 0);
        }
        measured = y2;
    } else {
        lm_layout_node_children(c, n, content_w, child_avail_h, children_h_definite, &measured);
    }
    n->scroll_content_h = LM_MAX(measured, content_h >= 0.0f ? content_h : 0.0f);
    if (content_h < 0.0f) {
        content_h = measured;
        if (!lm_len_is_auto(s->min_h)) {
            float mn = lm_resolve_len(c, s->min_h, avail_h, em);
            if (content_h < mn) content_h = mn;
        }
        if (!lm_len_is_auto(s->max_h)) {
            float mx = lm_resolve_len(c, s->max_h, avail_h, em);
            if (mx > 0.0f && content_h > mx) content_h = mx;
        }
        n->content.h = content_h;
        n->box.h = content_h + extra_h;
    }
    /* scroll range & constraints */
    if (s->overflow == BG_OVERFLOW_AUTO || s->overflow == BG_OVERFLOW_SCROLL) {
        float max_scroll = n->scroll_content_h - n->content.h;
        if (max_scroll < 0.0f) max_scroll = 0.0f;
        if (n->scroll_y > max_scroll) n->scroll_y = max_scroll;
        if (n->scroll_y < 0.0f) n->scroll_y = 0.0f;
    } else if (s->overflow == BG_OVERFLOW_HIDDEN) {
        n->scroll_y = 0.0f;
        n->scroll_x = 0.0f;
    }
    float outer_h = n->box.h + mt + mb;
    c->in_layout--;
    (void)outer_h;
    return n->box.h + mt + mb;
}

/* clear text runs */
static void lm_reset_runs(lm_ctx* c) {
    if (!c->doc) return;
    lm_node* n = c->doc;
    while (n) {
        n->run_count = 0;
        n->run_cap = 0;
        n->runs = NULL;
        n = lm_node_next_in_tree(n);
    }
}

static void lm_layout_document(lm_ctx* c) {
    if (!c->doc) return;
    lm_arena_reset(&c->lay);
    c->in_layout = 0;
    lm_reset_runs(c);
    if (c->style_dirty) lm_compute_styles(c);
    lm_node* html = c->html ? c->html : c->doc;
    float vw = (float)(c->viewport_w > 0 ? c->viewport_w : 800);
    float vh = (float)(c->viewport_h > 0 ? c->viewport_h : 600);
    if (c->body && lm_len_is_auto(c->body->st.min_h)) {
        c->body->st.min_h = lm_len_make(100, BG_UNIT_PCT);
    }
    html->st.width = lm_len_make(vw, BG_UNIT_PX);
    html->st.height = lm_len_make(vh, BG_UNIT_PX);
    lm_layout_node(c, html, 0, 0, vw, vh, 1, vw, vh, 0);
    c->layout_dirty = 0;
}

