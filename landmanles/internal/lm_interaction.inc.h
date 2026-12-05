/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 13 : Interaction, widget behavior & events
 * ==========================================================================*/

void lm_modal(lm_ctx* c, lm_node* n, int open);
void lm_toast(lm_ctx* c, const char* text);

static int lm_point_in_rect(float x, float y, lm_rect r) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

static int lm_node_has_clip(lm_node* n) {
    return n->type == BG_NODE_ELEMENT && n->st.overflow != BG_OVERFLOW_VISIBLE;
}

static lm_node* lm_hit_recurse(lm_ctx* c, lm_node* n, float x, float y, lm_rect clip) {
    if (!n) return NULL;
    if (n->type == BG_NODE_COMMENT) return NULL;
    if (n->type == BG_NODE_ELEMENT) {
        if (n->st.display == BG_DISPLAY_NONE) return NULL;
        if (n->st.visibility == 1) return NULL;
        if (n->st.pointer_events == 1) return NULL;
        if (n->tag == BG_TAG_OPTION) return NULL;
        if (n->tag == BG_TAG_DIALOG && !(n->flags & BG_NF_OPEN)) return NULL;
    }
    lm_rect c2 = clip;
    if (n->type == BG_NODE_ELEMENT && lm_node_has_clip(n)) {
        lm_rect inner;
        inner.x = n->box.x + n->bw[3];
        inner.y = n->box.y + n->bw[0];
        inner.w = n->box.w - n->bw[1] - n->bw[3];
        inner.h = n->box.h - n->bw[0] - n->bw[2];
        if (inner.x > c2.x) c2.x = inner.x;
        if (inner.y > c2.y) c2.y = inner.y;
        if (inner.x + inner.w < c2.x + c2.w) c2.w = inner.x + inner.w - c2.x;
        if (inner.y + inner.h < c2.y + c2.h) c2.h = inner.y + inner.h - c2.y;
        if (c2.w < 0) c2.w = 0;
        if (c2.h < 0) c2.h = 0;
    }
    if (!lm_point_in_rect(x, y, c2)) return NULL;
    /* iterate children in reverse (later-painted on top) */
    lm_node* children[512];
    int cc = 0;
    for (lm_node* ch = n->first; ch && cc < 512; ch = ch->next) children[cc++] = ch;
    for (int i = cc - 1; i >= 0; i--) {
        lm_node* r = lm_hit_recurse(c, children[i], x, y, c2);
        if (r) return r;
    }
    if (n->type == BG_NODE_TEXT) {
        if (n->run_count > 0) {
            for (int i = 0; i < n->run_count; i++) {
                lm_rect rr;
                rr.x = n->runs[i].x;
                rr.y = n->runs[i].y;
                rr.w = n->runs[i].w;
                rr.h = n->runs[i].line_h;
                if (lm_point_in_rect(x, y, rr)) return n;
            }
            return NULL;
        }
        return NULL;
    }
    if (n->type != BG_NODE_ELEMENT) return NULL;
    if (!lm_point_in_rect(x, y, n->box)) return NULL;
    return n;
}

static lm_node* lm_hit_test(lm_ctx* c, float x, float y) {
    if (c->modal_count > 0) {
        lm_node* d = c->modal_stack[c->modal_count - 1];
        if (d) return lm_hit_recurse(c, d, x, y, (lm_rect){0, 0, (float)c->viewport_w,
                                                          (float)c->viewport_h});
    }
    lm_rect clip;
    clip.x = 0;
    clip.y = 0;
    clip.w = (float)c->viewport_w;
    clip.h = (float)c->viewport_h;
    return lm_hit_recurse(c, c->html, x, y, clip);
}

static lm_node* lm_hit_element(lm_node* n) {
    while (n && n->type != BG_NODE_ELEMENT) n = n->parent;
    return n;
}

static void lm_finalize_text_boxes(lm_ctx* c) {
    if (!c->doc) return;
    lm_node* n = c->doc;
    while (n) {
        if (n->type == BG_NODE_TEXT && n->run_count > 0) {
            float minx = n->runs[0].x, miny = n->runs[0].y;
            float maxx = n->runs[0].x + n->runs[0].w;
            float maxy = n->runs[0].y + n->runs[0].line_h;
            for (int i = 1; i < n->run_count; i++) {
                float x0 = n->runs[i].x;
                float y0 = n->runs[i].y;
                float x1 = x0 + n->runs[i].w;
                float y1 = y0 + n->runs[i].line_h;
                if (x0 < minx) minx = x0;
                if (y0 < miny) miny = y0;
                if (x1 > maxx) maxx = x1;
                if (y1 > maxy) maxy = y1;
            }
            n->box.x = minx;
            n->box.y = miny;
            n->box.w = maxx - minx;
            n->box.h = maxy - miny;
            n->content = n->box;
        }
        n = lm_node_next_in_tree(n);
    }
}

/* Inline elements don't participate in box flow themselves; here we reconstruct their boxes
 * from the union of children / text runs, so painting, hit-testing and lm_rect_of() work for <span>/<a>/<b> etc. */
static void lm_finalize_inline_box_rec(lm_node* n) {
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_ELEMENT) lm_finalize_inline_box_rec(ch);
    }
    if (n->type != BG_NODE_ELEMENT) return;
    if (n->st.display != BG_DISPLAY_INLINE) return;
    if (n->tag == BG_TAG_BR) return;
    int any = 0;
    float minx = 0, miny = 0, maxx = 0, maxy = 0;
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_COMMENT) continue;
        if (ch->type == BG_NODE_ELEMENT) {
            if (ch->st.display == BG_DISPLAY_NONE) continue;
            if (ch->tag == BG_TAG_OPTION) continue;
        }
        if (!(ch->box.w > 0.0f) && !(ch->box.h > 0.0f)) continue;
        float x0 = ch->box.x, y0 = ch->box.y;
        float x1 = x0 + ch->box.w, y1 = y0 + ch->box.h;
        if (!any) {
            minx = x0; miny = y0; maxx = x1; maxy = y1;
            any = 1;
        } else {
            if (x0 < minx) minx = x0;
            if (y0 < miny) miny = y0;
            if (x1 > maxx) maxx = x1;
            if (y1 > maxy) maxy = y1;
        }
    }
    if (any) {
        n->box.x = minx;
        n->box.y = miny;
        n->box.w = maxx - minx;
        n->box.h = maxy - miny;
        n->content = n->box;
    }
}

static void lm_finalize_inline_boxes(lm_ctx* c) {
    if (!c->doc) return;
    lm_finalize_inline_box_rec(c->doc);
}

static void lm_clear_state_flags(lm_ctx* c, uint32_t flag) {
    if (!c->doc) return;
    lm_node* n = c->doc;
    while (n) {
        n->flags &= ~flag;
        n = lm_node_next_in_tree(n);
    }
}

static void lm_update_hover(lm_ctx* c) {
    lm_node* hit = lm_hit_test(c, c->input.mouse_x, c->input.mouse_y);
    lm_node* el = lm_hit_element(hit);
    int changed = (el != c->hover_element);
    if (!changed) {
        c->tooltip_node = el;
        return;
    }
    c->hover_element = el;
    c->tooltip_node = el;
    c->hover_time = 0.0f;
    lm_clear_state_flags(c, BG_NF_HOVER);
    for (lm_node* n = el; n; n = n->parent) {
        if (n->type == BG_NODE_ELEMENT) n->flags |= BG_NF_HOVER;
    }
    c->style_dirty = 1;
    c->layout_dirty = 1;
}

static int lm_is_focusable(lm_node* n) {
    if (!n || n->type != BG_NODE_ELEMENT) return 0;
    if (n->st.display == BG_DISPLAY_NONE || n->flags & BG_NF_DISABLED) return 0;
    if (n->tag == BG_TAG_INPUT) return n->input_type != 8;
    if (n->tag == BG_TAG_TEXTAREA || n->tag == BG_TAG_SELECT ||
        n->tag == BG_TAG_BUTTON || n->tag == BG_TAG_A) return 1;
    if (n->tag == BG_TAG_SUMMARY && n->parent && n->parent->tag == BG_TAG_DETAILS) return 1;
    if (lm_attr_exists(n, "tabindex")) return 1;
    return 0;
}

static void lm_set_focus(lm_ctx* c, lm_node* n, int via_keyboard) {
    if (c->focus && c->focus != n) c->focus->flags &= ~BG_NF_FOCUS;
    c->focus = n;
    if (n) {
        n->flags |= BG_NF_FOCUS;
        if (n->tag == BG_TAG_INPUT || n->tag == BG_TAG_TEXTAREA) {
            if (!n->value) n->value = lm_arena_strdup(&c->mem, "");
            n->caret = (int)lm_strlen_(n->value ? n->value : "");
            n->sel_anchor = n->caret;
        }
    }
    c->tab_focus_active = via_keyboard;
    c->style_dirty = 1;
    c->layout_dirty = 1;
}

static void lm_focus_next(lm_ctx* c, int backwards) {
    lm_node* list[512];
    int count = 0;
    lm_node* n = c->html;
    while (n && count < 512) {
        if (lm_is_focusable(n)) list[count++] = n;
        n = lm_node_next_in_tree(n);
    }
    if (count == 0) return;
    int cur = -1;
    for (int i = 0; i < count; i++) {
        if (list[i] == c->focus) { cur = i; break; }
    }
    int next;
    if (cur < 0) next = backwards ? count - 1 : 0;
    else next = (cur + (backwards ? -1 : 1) + count) % count;
    lm_set_focus(c, list[next], 1);
}

/* ---- Text editing ----------------------------------------------------- */
static void lm_value_set_internal(lm_ctx* c, lm_node* n, const char* text) {
    if (!text) text = "";
    int len = (int)lm_strlen_(text);
    if (len > LM_TEXT_MAX) len = LM_TEXT_MAX;
    char* copy = (char*)lm_arena_alloc(&c->mem, (size_t)len + 1);
    if (!copy) return;
    lm_memcpy_(copy, text, (size_t)len);
    copy[len] = 0;
    n->value = copy;
    if (n->caret > len) n->caret = len;
    if (n->sel_anchor > len) n->sel_anchor = len;
}

static void lm_emit_change(lm_ctx* c, lm_node* n, int input_event);

static void lm_edit_delete_range(lm_ctx* c, lm_node* n, int a, int b) {
    if (!n->value) return;
    if (a > b) { int t = a; a = b; b = t; }
    int len = (int)lm_strlen_(n->value);
    if (a < 0) a = 0;
    if (b > len) b = len;
    if (a >= b) return;
    char* out = (char*)lm_arena_alloc(&c->mem, (size_t)(len - (b - a)) + 1);
    if (!out) return;
    lm_memcpy_(out, n->value, (size_t)a);
    lm_memcpy_(out + a, n->value + b, (size_t)(len - b));
    out[len - (b - a)] = 0;
    n->value = out;
    n->caret = a;
    n->sel_anchor = a;
    lm_emit_change(c, n, 1);
}

static void lm_edit_insert(lm_ctx* c, lm_node* n, uint32_t cp) {
    if (!n->value) n->value = lm_arena_strdup(&c->mem, "");
    int len = (int)lm_strlen_(n->value);
    if (n->sel_anchor != n->caret) {
        lm_edit_delete_range(c, n, n->sel_anchor, n->caret);
        len = (int)lm_strlen_(n->value);
    }
    if (len >= LM_TEXT_MAX - 4) return;
    char enc[8];
    int nbytes = lm_utf8_encode(cp, enc);
    char* out = (char*)lm_arena_alloc(&c->mem, (size_t)len + (size_t)nbytes + 1);
    if (!out) return;
    int caret = n->caret;
    if (caret < 0) caret = 0;
    if (caret > len) caret = len;
    lm_memcpy_(out, n->value, (size_t)caret);
    lm_memcpy_(out + caret, enc, (size_t)nbytes);
    lm_memcpy_(out + caret + nbytes, n->value + caret, (size_t)(len - caret));
    out[len + nbytes] = 0;
    n->value = out;
    n->caret = caret + nbytes;
    n->sel_anchor = n->caret;
    lm_emit_change(c, n, 1);
}

static void lm_edit_backspace(lm_ctx* c, lm_node* n) {
    if (!n->value) return;
    if (n->sel_anchor != n->caret) {
        lm_edit_delete_range(c, n, n->sel_anchor, n->caret);
        return;
    }
    if (n->caret <= 0) return;
    int prev = lm_utf8_prev(n->value, n->caret);
    lm_edit_delete_range(c, n, prev, n->caret);
}

static void lm_edit_delete(lm_ctx* c, lm_node* n) {
    if (!n->value) return;
    if (n->sel_anchor != n->caret) {
        lm_edit_delete_range(c, n, n->sel_anchor, n->caret);
        return;
    }
    int len = (int)lm_strlen_(n->value);
    if (n->caret >= len) return;
    int next = lm_utf8_next(n->value, len, n->caret);
    lm_edit_delete_range(c, n, n->caret, next);
}

static int lm_caret_from_x(lm_node* n, float x) {
    if (!n->value) return 0;
    float start = n->content.x;
    float fs = n->st.font_size;
    int len = (int)lm_strlen_(n->value);
    int target = 0;
    if (x <= start) return 0;
    int i = 0;
    while (i < len) {
        int next = lm_utf8_next(n->value, len, i);
        float w = lm_text_advance(n->value, next, fs, 0, 1);
        if (start + w > x) {
            float w0 = lm_text_advance(n->value, i, fs, 0, 1);
            float mid = start + (w0 + w) * 0.5f;
            target = (x < mid) ? i : next;
            return target;
        }
        i = next;
    }
    return len;
}

/* ---- Event dispatch --------------------------------------------------- */
static void lm_call_named_action(lm_ctx* c, lm_node* n, const char* name) {
    if (!name || !*name) return;
    for (int i = 0; i < c->action_count; i++) {
        if (lm_streq_(c->actions[i].name, name)) {
            if (c->actions[i].fn) c->actions[i].fn(c, n, c->actions[i].user);
            return;
        }
    }
}

static void lm_emit_attr(lm_ctx* c, lm_node* n, const char* attr) {
    const char* name = lm_attr_get(n, attr);
    if (name) lm_call_named_action(c, n, name);
}

static void lm_emit_change(lm_ctx* c, lm_node* n, int input_event) {
    if (input_event) lm_emit_attr(c, n, "oninput");
    lm_emit_attr(c, n, "onchange");
}

static void lm_click_handlers(lm_ctx* c, lm_node* n) {
    lm_node* p = lm_hit_element(n);
    while (p && p != c->body) {
        lm_emit_attr(c, p, "onclick");
        p = p->parent;
    }
}

static void lm_radio_group(lm_ctx* c, lm_node* n) {
    const char* name = lm_attr_get(n, "name");
    if (!name) return;
    lm_node* root = n->parent;
    while (root && root->type != BG_NODE_ELEMENT) root = root->parent;
    if (!root) return;
    lm_node* it = root;
    while (it) {
        if (it->type == BG_NODE_ELEMENT && it->tag == BG_TAG_INPUT &&
            it->input_type == 5 && it != n) {
            const char* nm = lm_attr_get(it, "name");
            if (nm && lm_streq_(nm, name)) it->flags &= ~BG_NF_CHECKED;
        }
        it = lm_node_next_in_tree(it);
    }
    (void)c;
}

static void lm_activate(lm_ctx* c, lm_node* target) {
    lm_node* el = lm_hit_element(target);
    if (!el || el->flags & BG_NF_DISABLED) return;
    if (el->tag == BG_TAG_LABEL) {
        const char* forid = lm_attr_get(el, "for");
        if (forid) {
            lm_node* t = lm_node_find_id(c->doc, forid);
            if (t) { lm_activate(c, t); return; }
        }
    }
    if (el->tag == BG_TAG_INPUT) {
        if (el->input_type == 4) {
            el->flags ^= BG_NF_CHECKED;
            c->style_dirty = 1;
            lm_emit_change(c, el, 0);
        } else if (el->input_type == 5) {
            if (!(el->flags & BG_NF_CHECKED)) {
                lm_radio_group(c, el);
                el->flags |= BG_NF_CHECKED;
                c->style_dirty = 1;
                lm_emit_change(c, el, 0);
            }
        } else if (el->input_type == 7) {
            el->flags ^= BG_NF_CHECKED;
            c->style_dirty = 1;
            lm_emit_change(c, el, 0);
        }
    } else if (el->tag == BG_TAG_SWITCH) {
        el->flags ^= BG_NF_CHECKED;
        c->style_dirty = 1;
        lm_emit_change(c, el, 0);
    } else if (el->tag == BG_TAG_SELECT) {
        if (c->open_select == el) {
            c->open_select = NULL;
            c->select_hover = -1;
        } else {
            c->open_select = el;
            c->select_hover = -1;
        }
    } else if (el->tag == BG_TAG_SUMMARY) {
        lm_node* d = el->parent;
        if (d && d->tag == BG_TAG_DETAILS) {
            d->flags ^= BG_NF_OPEN;
            c->layout_dirty = 1;
        }
    }
    lm_click_handlers(c, el);
}

static void lm_activate_key(lm_ctx* c, lm_node* el) {
    if (!el) return;
    if (el->tag == BG_TAG_INPUT && (el->input_type == 4 || el->input_type == 5 ||
                                    el->input_type == 7)) {
        lm_activate(c, el);
        return;
    }
    if (el->tag == BG_TAG_SWITCH) { lm_activate(c, el); return; }
    if (el->tag == BG_TAG_BUTTON || el->tag == BG_TAG_A) {
        lm_click_handlers(c, el);
        return;
    }
    if (el->tag == BG_TAG_SUMMARY) { lm_activate(c, el); return; }
    if (el->tag == BG_TAG_INPUT) {
        lm_emit_attr(c, el, "onchange");
    }
}

static void lm_scroll_by(lm_ctx* c, lm_node* from, float dy) {
    lm_node* n = lm_hit_element(from);
    while (n) {
        lm_style* s = &n->st;
        if ((s->overflow == BG_OVERFLOW_AUTO || s->overflow == BG_OVERFLOW_SCROLL) &&
            n->scroll_content_h > n->content.h + 0.5f) {
            n->scroll_y += dy;
            float maxs = n->scroll_content_h - n->content.h;
            if (n->scroll_y > maxs) n->scroll_y = maxs;
            if (n->scroll_y < 0.0f) n->scroll_y = 0.0f;
            c->layout_dirty = 1;
            return;
        }
        n = n->parent;
    }
}

static void lm_select_popup_geom(lm_ctx* c, lm_node* sel, lm_rect* out,
                                 float* item_h, int* count) {
    int cnt = lm_option_count(sel);
    if (cnt > 8) cnt = 8;
    if (cnt < 1) cnt = 1;
    float ih = 34.0f;
    lm_rect box;
    box.x = sel->box.x;
    box.y = sel->box.y + sel->box.h + 4.0f;
    box.w = sel->box.w;
    box.h = ih * (float)cnt + 8.0f;
    if (box.y + box.h > (float)c->viewport_h) {
        box.y = sel->box.y - box.h - 4.0f;
    }
    *out = box;
    *item_h = ih;
    *count = cnt;
}

static void lm_select_choose(lm_ctx* c, lm_node* sel, int index) {
    int i = 0;
    for (lm_node* ch = sel->first; ch; ch = ch->next) {
        if (ch->type != BG_NODE_ELEMENT || ch->tag != BG_TAG_OPTION) continue;
        if (i == index) ch->flags |= BG_NF_CHECKED;
        else ch->flags &= ~BG_NF_CHECKED;
        i++;
    }
    char buf[256];
    lm_selected_option(sel, buf, sizeof(buf));
    lm_value_set_internal(c, sel, buf);
    lm_emit_change(c, sel, 0);
}

static void lm_range_set_from_x(lm_ctx* c, lm_node* n, float x) {
    float track_x = n->box.x + 8.0f;
    float track_w = n->box.w - 16.0f;
    if (track_w <= 1.0f) return;
    float t = (x - track_x) / track_w;
    t = lm_clampf(t, 0.0f, 1.0f);
    float span = n->vmax - n->vmin;
    float v = n->vmin + span * t;
    if (n->vstep > 0.0f) {
        v = n->vmin + lm_floorf((v - n->vmin) / n->vstep + 0.5f) * n->vstep;
    }
    if (v < n->vmin) v = n->vmin;
    if (v > n->vmax) v = n->vmax;
    if (v != n->vvalue) {
        n->vvalue = v;
        lm_emit_change(c, n, 1);
    }
}

static void lm_handle_text_key(lm_ctx* c, lm_node* f, const lm_key_event* ev) {
    int len = f->value ? (int)lm_strlen_(f->value) : 0;
    int ctrl = (ev->mods & BG_MOD_CTRL) != 0;
    int shift = (ev->mods & BG_MOD_SHIFT) != 0;
    if (ev->ch && !ctrl) {
        lm_edit_insert(c, f, ev->ch);
        return;
    }
    switch (ev->key) {
    case BG_KEY_BACKSPACE: lm_edit_backspace(c, f); break;
    case BG_KEY_DELETE: lm_edit_delete(c, f); break;
    case BG_KEY_LEFT:
        if (f->sel_anchor != f->caret && !shift) {
            f->caret = LM_MIN(f->sel_anchor, f->caret);
        } else {
            if (f->caret > 0) f->caret = lm_utf8_prev(f->value ? f->value : "", f->caret);
            if (!shift) f->sel_anchor = f->caret;
        }
        break;
    case BG_KEY_RIGHT:
        if (f->sel_anchor != f->caret && !shift) {
            f->caret = LM_MAX(f->sel_anchor, f->caret);
        } else {
            f->caret = lm_utf8_next(f->value ? f->value : "", len, f->caret);
            if (!shift) f->sel_anchor = f->caret;
        }
        break;
    case BG_KEY_HOME:
        f->caret = 0;
        if (!shift) f->sel_anchor = f->caret;
        break;
    case BG_KEY_END:
        f->caret = len;
        if (!shift) f->sel_anchor = f->caret;
        break;
    case BG_KEY_ENTER:
        lm_emit_attr(c, f, "onchange");
        if (f->tag == BG_TAG_TEXTAREA) lm_edit_insert(c, f, '\n');
        break;
    case BG_KEY_A:
        if (ctrl) {
            f->sel_anchor = 0;
            f->caret = len;
        }
        break;
    case BG_KEY_C:
        if (ctrl && f->value && f->sel_anchor != f->caret) {
            int a = LM_MIN(f->sel_anchor, f->caret);
            int b = LM_MAX(f->sel_anchor, f->caret);
            int n = b - a;
            if (n > (int)sizeof(c->clipboard) - 1) n = (int)sizeof(c->clipboard) - 1;
            lm_memcpy_(c->clipboard, f->value + a, (size_t)n);
            c->clipboard[n] = 0;
            c->clipboard_len = n;
        }
        break;
    case BG_KEY_X:
        if (ctrl && f->value && f->sel_anchor != f->caret) {
            int a = LM_MIN(f->sel_anchor, f->caret);
            int b = LM_MAX(f->sel_anchor, f->caret);
            int n = b - a;
            if (n > (int)sizeof(c->clipboard) - 1) n = (int)sizeof(c->clipboard) - 1;
            lm_memcpy_(c->clipboard, f->value + a, (size_t)n);
            c->clipboard[n] = 0;
            c->clipboard_len = n;
            lm_edit_delete_range(c, f, a, b);
        }
        break;
    case BG_KEY_V:
        if (ctrl && c->clipboard_len > 0) {
            for (int i = 0; i < c->clipboard_len;) {
                uint32_t cp;
                int adv = lm_utf8_decode(c->clipboard + i, c->clipboard_len - i, &cp);
                lm_edit_insert(c, f, cp);
                i += adv;
            }
        }
        break;
    case BG_KEY_ESCAPE:
        lm_set_focus(c, NULL, 0);
        break;
    case BG_KEY_TAB:
        lm_focus_next(c, shift);
        break;
    default:
        break;
    }
}

static void lm_process_keys(lm_ctx* c) {
    for (int i = 0; i < c->input.key_count; i++) {
        lm_key_event* ev = &c->input.keys[i];
        if (ev->key == BG_KEY_TAB && !(ev->mods & BG_MOD_SHIFT)) {
            lm_focus_next(c, 0);
            continue;
        }
        if (ev->key == BG_KEY_TAB) {
            lm_focus_next(c, 1);
            continue;
        }
        if (ev->key == BG_KEY_ESCAPE) {
            if (c->open_select) {
                c->open_select = NULL;
                c->select_hover = -1;
                continue;
            }
            if (c->modal_count > 0) {
                lm_modal(c, c->modal_stack[c->modal_count - 1], 0);
                continue;
            }
            if (c->focus) {
                lm_set_focus(c, NULL, 0);
                continue;
            }
        }
        lm_node* f = c->focus;
        if (f && (f->tag == BG_TAG_INPUT || f->tag == BG_TAG_TEXTAREA) &&
            !(f->tag == BG_TAG_INPUT && (f->input_type == 4 || f->input_type == 5 ||
                                         f->input_type == 6 || f->input_type == 7))) {
            lm_handle_text_key(c, f, ev);
            continue;
        }
        if (f && f->tag == BG_TAG_INPUT && f->input_type == 6) {
            float step = f->vstep > 0 ? f->vstep : 1.0f;
            if (ev->key == BG_KEY_LEFT || ev->key == BG_KEY_DOWN) {
                f->vvalue = LM_MAX(f->vmin, f->vvalue - step);
                lm_emit_change(c, f, 0);
            } else if (ev->key == BG_KEY_RIGHT || ev->key == BG_KEY_UP) {
                f->vvalue = LM_MIN(f->vmax, f->vvalue + step);
                lm_emit_change(c, f, 0);
            }
            continue;
        }
        if (f && (ev->key == BG_KEY_ENTER || ev->key == BG_KEY_SPACE)) {
            lm_activate_key(c, f);
        }
    }
    c->input.key_count = 0;
}

static void lm_mouse_down(lm_ctx* c, float mx, float my) {
    lm_node* hit = lm_hit_test(c, mx, my);
    c->press_target = hit;
    c->press_x = mx;
    c->press_y = my;
    c->select_pressed = -1;
    c->tab_focus_active = 0;
    lm_node* el = lm_hit_element(hit);
    /* currently open dropdown */
    if (c->open_select) {
        lm_node* sel = c->open_select;
        lm_rect box;
        float ih;
        int cnt;
        lm_select_popup_geom(c, sel, &box, &ih, &cnt);
        if (lm_point_in_rect(mx, my, box)) {
            int idx = (int)((my - box.y - 4.0f) / ih);
            if (idx >= 0 && idx < cnt) c->select_pressed = idx;
            return;
        }
        if (!lm_point_in_rect(mx, my, sel->box)) {
            c->open_select = NULL;
            c->select_hover = -1;
        }
        if (!hit) return;
    }
    /* modal closes on outside click */
    if (c->modal_count > 0) {
        lm_node* d = c->modal_stack[c->modal_count - 1];
        if (d && !lm_point_in_rect(mx, my, d->box)) {
            lm_modal(c, d, 0);
            return;
        }
    }
    if (!el) {
        if (c->focus && !(c->focus->tag == BG_TAG_INPUT || c->focus->tag == BG_TAG_TEXTAREA)) {
            lm_set_focus(c, NULL, 0);
        }
        return;
    }
    lm_clear_state_flags(c, BG_NF_ACTIVE);
    el->flags |= BG_NF_ACTIVE;
    c->active_node = el;
    c->style_dirty = 1;
    c->layout_dirty = 1;
    if (el->tag == BG_TAG_INPUT && el->input_type == 6) {
        lm_set_focus(c, el, 0);
        c->drag_node = el;
        c->drag_kind = 1;
        lm_range_set_from_x(c, el, mx);
        return;
    }
    if (el->tag == BG_TAG_INPUT &&
        !(el->input_type == 4 || el->input_type == 5 || el->input_type == 7)) {
        lm_set_focus(c, el, 0);
        int caret = lm_caret_from_x(el, mx);
        el->caret = caret;
        el->sel_anchor = caret;
        c->drag_node = el;
        c->drag_kind = 3;
        return;
    }
    if (el->tag == BG_TAG_TEXTAREA) {
        lm_set_focus(c, el, 0);
        c->drag_node = el;
        c->drag_kind = 3;
        return;
    }
    /* scrollbar drag detection */
    if ((el->st.overflow == BG_OVERFLOW_AUTO || el->st.overflow == BG_OVERFLOW_SCROLL) &&
        el->scroll_content_h > el->content.h + 0.5f) {
        float track_x = el->box.x + el->box.w - el->bw[1] - 7.0f;
        if (mx >= track_x) {
            c->drag_node = el;
            c->drag_kind = 2;
            c->drag_start_y = my;
            c->drag_start_scroll = el->scroll_y;
            return;
        }
    }
    (void)hit;
}

static void lm_mouse_up(lm_ctx* c, float mx, float my) {
    lm_node* hit = lm_hit_test(c, mx, my);
    if (c->drag_kind == 1 && c->drag_node) {
        lm_emit_change(c, c->drag_node, 0);
        c->drag_node = NULL;
        c->drag_kind = 0;
    } else if (c->drag_kind == 2) {
        c->drag_node = NULL;
        c->drag_kind = 0;
    } else if (c->drag_kind == 3) {
        c->drag_node = NULL;
        c->drag_kind = 0;
    }
    if (c->select_pressed >= 0 && c->open_select) {
        lm_node* sel = c->open_select;
        lm_rect box;
        float ih;
        int cnt;
        lm_select_popup_geom(c, sel, &box, &ih, &cnt);
        int idx = (int)((my - box.y - 4.0f) / ih);
        if (idx == c->select_pressed && idx >= 0 && idx < cnt) {
            lm_select_choose(c, sel, idx);
        }
        c->select_pressed = -1;
        c->open_select = NULL;
        c->select_hover = -1;
        lm_clear_state_flags(c, BG_NF_ACTIVE);
        c->active_node = NULL;
        return;
    }
    lm_node* press_el = lm_hit_element(c->press_target);
    lm_node* rel_el = lm_hit_element(hit);
    if (press_el && rel_el && (press_el == rel_el ||
        (press_el->parent == rel_el) || (rel_el->parent == press_el))) {
        if (!(press_el->flags & BG_NF_DISABLED)) lm_activate(c, rel_el);
    }
    lm_clear_state_flags(c, BG_NF_ACTIVE);
    c->active_node = NULL;
    c->press_target = NULL;
    c->style_dirty = 1;
    c->layout_dirty = 1;
}

static void lm_mouse_move(lm_ctx* c, float mx, float my) {
    if (c->drag_kind == 1 && c->drag_node) {
        lm_range_set_from_x(c, c->drag_node, mx);
    } else if (c->drag_kind == 2 && c->drag_node) {
        lm_node* n = c->drag_node;
        float track_h = n->box.h - n->bw[0] - n->bw[2] - 4.0f;
        float max_scroll = n->scroll_content_h - n->content.h;
        if (track_h > 1.0f && max_scroll > 0.0f) {
            float ratio = n->content.h / n->scroll_content_h;
            float thumb_h = track_h * ratio;
            float movable = track_h - thumb_h;
            if (movable > 1.0f) {
                n->scroll_y = c->drag_start_scroll +
                              (my - c->drag_start_y) / movable * max_scroll;
                n->scroll_y = lm_clampf(n->scroll_y, 0.0f, max_scroll);
                c->layout_dirty = 1;
            }
        }
    } else if (c->drag_kind == 3 && c->drag_node) {
        lm_node* n = c->drag_node;
        n->caret = lm_caret_from_x(n, mx);
        c->style_dirty = 1;
    }
    if (c->open_select) {
        lm_node* sel = c->open_select;
        lm_rect box;
        float ih;
        int cnt;
        lm_select_popup_geom(c, sel, &box, &ih, &cnt);
        int idx = (int)((my - box.y - 4.0f) / ih);
        if (lm_point_in_rect(mx, my, box) && idx >= 0 && idx < cnt) c->select_hover = idx;
        else c->select_hover = -1;
    }
}

static void lm_process_input(lm_ctx* c) {
    lm_input* in = &c->input;
    lm_input* prev = &c->prev_input;
    float mx = in->mouse_x;
    float my = in->mouse_y;
    int down = in->mouse_down & 1;
    int prev_down = prev->mouse_down & 1;
    int pressed = (down && !prev_down) || (in->mouse_pressed & 1);
    int released = (!down && prev_down) || (in->mouse_released & 1);
    if (pressed) {
        lm_mouse_down(c, mx, my);
        c->hover_time = 0.0f;
    }
    if (down) lm_mouse_move(c, mx, my);
    lm_update_hover(c);
    if (in->wheel != 0.0f) {
        lm_node* hit = lm_hit_test(c, mx, my);
        lm_scroll_by(c, hit, in->wheel * 44.0f);
        in->wheel = 0.0f;
    }
    if (released) lm_mouse_up(c, mx, my);
    lm_process_keys(c);
}

