/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 14 : Context / public API implementation
 * ==========================================================================*/

void lm_input_begin(lm_input* in, int viewport_w, int viewport_h) {
    if (!in) return;
    lm_memset_(in, 0, sizeof(*in));
    in->viewport_w = viewport_w;
    in->viewport_h = viewport_h;
}
void lm_input_mouse(lm_input* in, float x, float y) {
    if (!in) return;
    in->mouse_x = x;
    in->mouse_y = y;
}
void lm_input_button(lm_input* in, int button, int down) {
    if (!in || button < 0 || button > 2) return;
    uint8_t bit = (uint8_t)(1u << button);
    if (down) {
        if (!(in->mouse_down & bit)) in->mouse_pressed |= bit;
        in->mouse_down |= bit;
    } else {
        if (in->mouse_down & bit) in->mouse_released |= bit;
        in->mouse_down &= (uint8_t)~bit;
    }
}
void lm_input_wheel(lm_input* in, float delta) {
    if (!in) return;
    in->wheel += delta;
}
void lm_input_key(lm_input* in, int key, uint8_t mods) {
    if (!in || in->key_count >= LM_MAX_INPUT_KEYS) return;
    lm_key_event* ev = &in->keys[in->key_count++];
    ev->key = key;
    ev->ch = 0;
    ev->mods = mods;
}
void lm_input_char(lm_input* in, uint32_t codepoint, uint8_t mods) {
    if (!in || in->key_count >= LM_MAX_INPUT_KEYS) return;
    lm_key_event* ev = &in->keys[in->key_count++];
    ev->key = BG_KEY_NONE;
    ev->ch = codepoint;
    ev->mods = mods;
}

float lm_attr_float(lm_node* n, const char* name, float fallback) {
    const char* v = lm_attr_get(n, name);
    if (!v || !*v) return fallback;
    const char* p = v;
    float f = lm_atof_(p, NULL);
    if (p[0] && (p[0] == 'a' || p[0] == 'A')) return fallback;
    return f;
}
int lm_attr_int(lm_node* n, const char* name, int fallback) {
    const char* v = lm_attr_get(n, name);
    if (!v || !*v) return fallback;
    return lm_atoi_(v);
}

static int lm_class_find(lm_ctx* c, const char* name) {
    for (int i = 0; i < c->class_count; i++) {
        if (lm_streq_(c->class_names[i], name)) return i;
    }
    return -1;
}

static void lm_context_init(lm_ctx* c) {
    c->viewport_w = 800;
    c->viewport_h = 600;
    c->time = 0.0f;
    c->dt = 0.016f;
    c->scrollbar_w = 8;
    c->select_hover = -1;
    c->theme_dark = 0;
    c->low_power = 1;   /* low-power renderer is on by default */
    c->ttf_count = 0;
    c->layout_dirty = 1;
    c->style_dirty = 1;
}

lm_ctx* lm_create(void* memory, size_t size) {
    uint8_t* base;
    size_t total;
    if (!memory) {
        base = lm__static_mem;
        total = sizeof(lm__static_mem);
    } else {
        base = (uint8_t*)memory;
        total = size;
    }
    uintptr_t addr = (uintptr_t)base;
    size_t misalign = (size_t)(addr & 15u);
    if (misalign) {
        base += 16u - misalign;
        if (total < 16u - misalign) return NULL;
        total -= 16u - misalign;
    }
    if (total < sizeof(lm_ctx) + 4096u) return NULL;
    lm_ctx* c = (lm_ctx*)base;
    lm_memset_(c, 0, sizeof(*c));
    size_t ctx_size = (sizeof(lm_ctx) + 15u) & ~(size_t)15u;
    size_t remaining = total - ctx_size;
    size_t doc_bytes;
    uint8_t* lay_base;
    size_t lay_bytes;
    if (!memory) {
        doc_bytes = remaining;
        lay_base = lm__layout_mem;
        lay_bytes = sizeof(lm__layout_mem);
    } else {
        doc_bytes = remaining * 3u / 4u;
        lay_base = base + ctx_size + doc_bytes;
        lay_bytes = remaining - doc_bytes;
    }
    lm_arena_init(&c->mem, base + ctx_size, doc_bytes);
    lm_arena_init(&c->lay, lay_base, lay_bytes);
    lm_context_init(c);
    return c;
}

void lm_destroy(lm_ctx* ctx) {
    if (!ctx) return;
    lm_memset_(ctx, 0, sizeof(*ctx));
}


void lm_mark_dirty(lm_ctx* ctx) {
    if (!ctx) return;
    ctx->style_dirty = 1;
    ctx->layout_dirty = 1;
}

void lm_set_viewport(lm_ctx* ctx, int w, int h) {
    if (!ctx) return;
    ctx->viewport_w = w;
    ctx->viewport_h = h;
    ctx->layout_dirty = 1;
}

static void lm_reset_document_state(lm_ctx* c) {
    c->doc = NULL;
    c->html = NULL;
    c->body = NULL;
    c->node_count = 0;
    c->class_count = 0;
    c->rule_count = 0;
    c->rule_cap = 0;
    c->rules = NULL;
    c->var_count = 0;
    c->layout_dirty = 1;
    c->style_dirty = 1;
    c->hover = NULL;
    c->hover_element = NULL;
    c->active_node = NULL;
    c->focus = NULL;
    c->capture = NULL;
    c->press_target = NULL;
    c->drag_node = NULL;
    c->drag_kind = 0;
    c->open_select = NULL;
    c->select_hover = -1;
    c->select_pressed = -1;
    c->modal_count = 0;
    c->tooltip_node = NULL;
    c->hover_time = 0.0f;
    c->tab_focus_active = 0;
    for (int i = 0; i < LM_MAX_TOASTS; i++) {
        c->toasts[i].text = NULL;
        c->toasts[i].life = 0.0f;
        c->toasts[i].age = 0.0f;
    }
}

int lm_load(lm_ctx* ctx, const char* html, const char* css) {
    if (!ctx || !html) return 0;
    lm_arena_reset(&ctx->mem);
    lm_arena_reset(&ctx->lay);
    lm_reset_document_state(ctx);
    ctx->user_css = css;
    ctx->user_css_len = css ? (int)lm_strlen_(css) : 0;
    int len = (int)lm_strlen_(html);
    lm_node* doc = lm_html_parse_document(ctx, html, len);
    if (!doc) return 0;
    lm_rebuild_styles(ctx);
    /* initialize select value and list selected item */
    lm_node* n = doc;
    while (n) {
        if (n->type == BG_NODE_ELEMENT && n->tag == BG_TAG_SELECT) {
            int any = 0;
            for (lm_node* ch = n->first; ch; ch = ch->next) {
                if (ch->type == BG_NODE_ELEMENT && ch->tag == BG_TAG_OPTION &&
                    (ch->flags & BG_NF_CHECKED)) any = 1;
            }
            if (!any) {
                lm_node* first = lm_option_at(n, 0);
                if (first) first->flags |= BG_NF_CHECKED;
            }
            char buf[256];
            lm_selected_option(n, buf, sizeof(buf));
            lm_value_set_internal(ctx, n, buf);
        }
        n = lm_node_next_in_tree(n);
    }
    ctx->layout_dirty = 1;
    return 1;
}

lm_node* lm_by_id(lm_ctx* ctx, const char* id) {
    if (!ctx || !ctx->doc) return NULL;
    return lm_node_find_id(ctx->doc, id);
}

const char* lm_tag_name(lm_node* n) {
    if (!n) return "";
    return n->tag_name ? n->tag_name : lm_tag_to_name(n->tag);
}

const char* lm_attr(lm_node* n, const char* name) { return lm_attr_get(n, name); }
int lm_has_attr(lm_node* n, const char* name) { return lm_attr_exists(n, name); }

void lm_set_attr(lm_ctx* ctx, lm_node* n, const char* name, const char* value) {
    if (!ctx || !n || !name) return;
    lm_attr_set(ctx, n, name, value);
    if (lm_streq_(name, "id")) lm_node_set_id(ctx, n, value);
    else if (lm_streq_(name, "class")) lm_node_set_class(ctx, n, value);
    else if (lm_streq_(name, "style")) n->inline_css = value ? lm_arena_strdup(&ctx->mem, value) : NULL;
    else if (lm_streq_(name, "checked")) {
        if (value) n->flags |= BG_NF_CHECKED;
        else n->flags &= ~BG_NF_CHECKED;
    } else if (lm_streq_(name, "disabled")) {
        if (value) n->flags |= BG_NF_DISABLED;
        else n->flags &= ~BG_NF_DISABLED;
    } else if (lm_streq_(name, "open")) {
        if (value) n->flags |= BG_NF_OPEN;
        else n->flags &= ~BG_NF_OPEN;
    }
    lm_widget_init_state(ctx, n);
    lm_node_touch(ctx, n);
}

void lm_del_attr(lm_ctx* ctx, lm_node* n, const char* name) {
    if (!ctx || !n || !name) return;
    if (lm_streq_(name, "checked")) n->flags &= ~BG_NF_CHECKED;
    if (lm_streq_(name, "disabled")) n->flags &= ~BG_NF_DISABLED;
    lm_attr_remove(ctx, n, name);
    lm_node_touch(ctx, n);
}

const char* lm_text(lm_node* n) {
    if (!n) return "";
    if (n->tag == BG_TAG_SELECT) return n->value ? n->value : "";
    if (n->tag == BG_TAG_INPUT || n->tag == BG_TAG_TEXTAREA) return n->value ? n->value : "";
    if (n->type == BG_NODE_TEXT) return n->text ? n->text : "";
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_TEXT && ch->text) return ch->text;
    }
    return "";
}

void lm_set_text(lm_ctx* ctx, lm_node* n, const char* utf8) {
    if (!ctx || !n) return;
    if (n->type == BG_NODE_TEXT) {
        n->text = utf8 ? lm_arena_strdup(&ctx->mem, utf8) : NULL;
        lm_node_touch(ctx, n);
        return;
    }
    if (n->tag == BG_TAG_INPUT || n->tag == BG_TAG_TEXTAREA) {
        lm_value_set_internal(ctx, n, utf8);
        lm_node_touch(ctx, n);
        return;
    }
    lm_node_clear_children(ctx, n);
    if (utf8 && *utf8) {
        lm_node* t = lm_node_new(ctx, BG_NODE_TEXT);
        if (t) {
            t->text = lm_arena_strdup(&ctx->mem, utf8);
            lm_node_append(n, t);
        }
    }
    lm_node_touch(ctx, n);
}

void lm_set_html(lm_ctx* ctx, lm_node* n, const char* html) {
    if (!ctx || !n || !html) return;
    lm_node_clear_children(ctx, n);
    lm_html_parse_fragment(ctx, n, html, (int)lm_strlen_(html));
    lm_node_touch(ctx, n);
}

void lm_append_html(lm_ctx* ctx, lm_node* n, const char* html) {
    if (!ctx || !n || !html) return;
    lm_html_parse_fragment(ctx, n, html, (int)lm_strlen_(html));
    lm_node_touch(ctx, n);
}

static void lm_classlist_add(char* out, int cap, const char* list, const char* cls) {
    out[0] = 0;
    if (list && *list) lm_strlcpy_(out, list, (size_t)cap);
    if (cls && *cls) {
        size_t len = lm_strlen_(out);
        if (len > 0) {
            if (len + 1 < (size_t)cap) {
                out[len++] = ' ';
                out[len] = 0;
            }
        }
        lm_strlcpy_(out + len, cls, (size_t)cap - len);
    }
}

static void lm_classlist_remove(char* out, int cap, const char* list, const char* cls) {
    out[0] = 0;
    if (!list) return;
    int i = 0;
    int o = 0;
    int clen = (int)lm_strlen_(cls);
    while (list[i]) {
        while (list[i] == ' ') i++;
        int start = i;
        while (list[i] && list[i] != ' ') i++;
        int n = i - start;
        if (n == clen && lm_strne_(list + start, cls, (size_t)n)) continue;
        if (o > 0 && o < cap - 1) out[o++] = ' ';
        for (int k = 0; k < n && o < cap - 1; k++) out[o++] = list[start + k];
    }
    out[o] = 0;
}

void lm_add_class(lm_ctx* ctx, lm_node* n, const char* cls) {
    if (!ctx || !n || !cls) return;
    if (lm_has_class(n, cls)) return;
    char buf[512];
    lm_classlist_add(buf, sizeof(buf), n->classes, cls);
    lm_node_set_class(ctx, n, buf);
    lm_node_touch(ctx, n);
}
void lm_remove_class(lm_ctx* ctx, lm_node* n, const char* cls) {
    if (!ctx || !n || !cls) return;
    char buf[512];
    lm_classlist_remove(buf, sizeof(buf), n->classes, cls);
    lm_node_set_class(ctx, n, buf);
    lm_node_touch(ctx, n);
}
void lm_toggle_class(lm_ctx* ctx, lm_node* n, const char* cls, int on) {
    if (on) lm_add_class(ctx, n, cls);
    else lm_remove_class(ctx, n, cls);
}
int lm_has_class(lm_node* n, const char* cls) {
    if (!n || !cls) return 0;
    (void)cls;
    if (!n->classes) return 0;
    int clen = (int)lm_strlen_(cls);
    int i = 0;
    while (n->classes[i]) {
        while (n->classes[i] == ' ') i++;
        int start = i;
        while (n->classes[i] && n->classes[i] != ' ') i++;
        if (i - start == clen && lm_strne_(n->classes + start, cls, (size_t)clen)) return 1;
    }
    return 0;
}

lm_node* lm_create_node(lm_ctx* ctx, lm_node* parent, const char* tag) {
    if (!ctx || !tag) return NULL;
    lm_node* n = lm_node_new(ctx, BG_NODE_ELEMENT);
    if (!n) return NULL;
    n->tag = (uint16_t)lm_tag_by_name(tag);
    n->tag_name = lm_arena_strdup(&ctx->mem, tag);
    lm_widget_init_state(ctx, n);
    if (parent) lm_node_append(parent, n);
    lm_node_touch(ctx, n);
    return n;
}

void lm_remove_node(lm_ctx* ctx, lm_node* n) {
    if (!ctx || !n) return;
    if (ctx->focus == n) ctx->focus = NULL;
    if (ctx->hover_element == n) ctx->hover_element = NULL;
    if (ctx->open_select == n) ctx->open_select = NULL;
    lm_node_detach(n);
    ctx->layout_dirty = 1;
    ctx->style_dirty = 1;
}

void lm_set_inline_style(lm_ctx* ctx, lm_node* n, const char* css) {
    if (!ctx || !n) return;
    n->inline_css = css ? lm_arena_strdup(&ctx->mem, css) : NULL;
    lm_node_touch(ctx, n);
}

const char* lm_value(lm_node* n) {
    if (!n) return "";
    if (n->tag == BG_TAG_SELECT) return n->value ? n->value : "";
    if (n->tag == BG_TAG_INPUT || n->tag == BG_TAG_TEXTAREA) return n->value ? n->value : "";
    if (n->tag == BG_TAG_OPTION) {
        static char buf[256];
        return lm_option_text(n, buf, sizeof(buf));
    }
    return n->value ? n->value : "";
}

void lm_set_value(lm_ctx* ctx, lm_node* n, const char* value) {
    if (!ctx || !n) return;
    if (n->tag == BG_TAG_SELECT) {
        int i = 0;
        int found = -1;
        for (lm_node* ch = n->first; ch; ch = ch->next) {
            if (ch->type != BG_NODE_ELEMENT || ch->tag != BG_TAG_OPTION) continue;
            char buf[256];
            lm_option_text(ch, buf, sizeof(buf));
            const char* val = lm_attr_get(ch, "value");
            if ((val && value && lm_streq_(val, value)) ||
                (value && lm_streq_(buf, value))) {
                found = i;
                break;
            }
            i++;
        }
        if (found >= 0) lm_select_choose(ctx, n, found);
        return;
    }
    if (n->tag == BG_TAG_INPUT && n->input_type == 6) {
        n->vvalue = lm_atof_(value, NULL);
        n->vvalue = lm_clampf(n->vvalue, n->vmin, n->vmax);
        ctx->layout_dirty = 1;
        return;
    }
    if (n->tag == BG_TAG_PROGRESS || n->tag == BG_TAG_METER ||
        n->tag == BG_TAG_GAUGE || n->tag == BG_TAG_RATING) {
        n->vvalue = lm_atof_(value, NULL);
        ctx->layout_dirty = 1;
        return;
    }
    lm_value_set_internal(ctx, n, value);
    lm_node_touch(ctx, n);
}

int lm_is_checked(lm_node* n) { return n && (n->flags & BG_NF_CHECKED); }
void lm_set_checked(lm_ctx* ctx, lm_node* n, int checked) {
    if (!ctx || !n) return;
    if (checked) n->flags |= BG_NF_CHECKED;
    else n->flags &= ~BG_NF_CHECKED;
    if (checked && n->tag == BG_TAG_INPUT && n->input_type == 5) lm_radio_group(ctx, n);
    lm_node_touch(ctx, n);
}
float lm_node_value(lm_node* n) { return n ? n->vvalue : 0.0f; }
void lm_set_node_value(lm_ctx* ctx, lm_node* n, float value) {
    if (!ctx || !n) return;
    n->vvalue = value;
    ctx->layout_dirty = 1;
}

void lm_focus(lm_ctx* ctx, lm_node* n) { if (ctx) lm_set_focus(ctx, n, 0); }
void lm_blur(lm_ctx* ctx) { if (ctx) lm_set_focus(ctx, NULL, 0); }
lm_node* lm_focused(lm_ctx* ctx) { return ctx ? ctx->focus : NULL; }
lm_node* lm_hovered(lm_ctx* ctx) { return ctx ? ctx->hover_element : NULL; }

void lm_modal(lm_ctx* c, lm_node* n, int open) {
    if (!c || !n) return;
    if (open) {
        int found = -1;
        for (int i = 0; i < c->modal_count; i++) {
            if (c->modal_stack[i] == n) { found = i; break; }
        }
        n->flags |= BG_NF_OPEN;
        if (found < 0 && c->modal_count < LM_MAX_STACK) {
            c->modal_stack[c->modal_count++] = n;
        }
        lm_set_focus(c, n, 0);
    } else {
        n->flags &= ~BG_NF_OPEN;
        for (int i = 0; i < c->modal_count; i++) {
            if (c->modal_stack[i] == n) {
                for (int j = i; j < c->modal_count - 1; j++) {
                    c->modal_stack[j] = c->modal_stack[j + 1];
                }
                c->modal_count--;
                break;
            }
        }
        if (c->focus == n) lm_set_focus(c, NULL, 0);
    }
    c->layout_dirty = 1;
    c->style_dirty = 1;
}

void lm_close_modals(lm_ctx* c) {
    if (!c) return;
    while (c->modal_count > 0) {
        lm_modal(c, c->modal_stack[c->modal_count - 1], 0);
    }
}

void lm_toast(lm_ctx* c, const char* text) {
    if (!c || !text) return;
    int slot = -1;
    for (int i = 0; i < LM_MAX_TOASTS; i++) {
        if (!c->toasts[i].text || c->toasts[i].life <= 0.0f) { slot = i; break; }
    }
    if (slot < 0) {
        slot = 0;
        float oldest = 1e9f;
        for (int i = 0; i < LM_MAX_TOASTS; i++) {
            if (c->toasts[i].age < oldest) { oldest = c->toasts[i].age; slot = i; }
        }
    }
    int n = 0;
    while (text[n] && n < (int)sizeof(c->toasts[slot].buf) - 1) {
        c->toasts[slot].buf[n] = text[n];
        n++;
    }
    c->toasts[slot].buf[n] = 0;
    c->toasts[slot].text = c->toasts[slot].buf;
    c->toasts[slot].life = 3.2f;
    c->toasts[slot].age = 0.0f;
}

void lm_on(lm_ctx* c, const char* action, lm_action_fn fn, void* user) {
    if (!c || !action) return;
    for (int i = 0; i < c->action_count; i++) {
        if (lm_streq_(c->actions[i].name, action)) {
            c->actions[i].fn = fn;
            c->actions[i].user = user;
            return;
        }
    }
    if (c->action_count >= LM_MAX_ACTIONS) return;
    c->actions[c->action_count].name = lm_arena_strdup(&c->mem, action);
    c->actions[c->action_count].fn = fn;
    c->actions[c->action_count].user = user;
    c->action_count++;
}

void lm_emit(lm_ctx* c, lm_node* n, const char* action) {
    if (!c || !action) return;
    lm_call_named_action(c, n, action);
}

void lm_set_var(lm_ctx* c, const char* name, const char* value) {
    if (!c || !name || !value) return;
    for (int i = 0; i < c->var_count; i++) {
        if (lm_streq_(c->vars[i].name, name)) {
            c->vars[i].value = lm_arena_strdup(&c->mem, value);
            c->style_dirty = 1;
            c->layout_dirty = 1;
            return;
        }
    }
    if (c->var_count < LM_MAX_VARS) {
        c->vars[c->var_count].name = lm_arena_strdup(&c->mem, name);
        c->vars[c->var_count].value = lm_arena_strdup(&c->mem, value);
        c->var_count++;
        c->style_dirty = 1;
        c->layout_dirty = 1;
    }
}

void lm_set_theme_dark(lm_ctx* c, int dark) {
    if (!c) return;
    c->theme_dark = dark;
    if (dark) {
        lm_set_var(c, "--bg", "#0b1220");
        lm_set_var(c, "--surface", "#111a2e");
        lm_set_var(c, "--surface-2", "#17233b");
        lm_set_var(c, "--text", "#e2e8f0");
        lm_set_var(c, "--muted", "#94a3b8");
        lm_set_var(c, "--border", "#243044");
    } else {
        lm_set_var(c, "--bg", "#f6f7fb");
        lm_set_var(c, "--surface", "#ffffff");
        lm_set_var(c, "--surface-2", "#f8fafc");
        lm_set_var(c, "--text", "#0f172a");
        lm_set_var(c, "--muted", "#64748b");
        lm_set_var(c, "--border", "#e2e8f0");
    }
}


lm_rect lm_rect_of(lm_node* n) {
    if (!n) return (lm_rect){0, 0, 0, 0};
    return n->box;}
int lm_node_visible(lm_node* n) {
    if (!n) return 0;
    if (n->type == BG_NODE_ELEMENT && n->st.display == BG_DISPLAY_NONE) return 0;
    return 1;
}
float lm_time(lm_ctx* c) { return c ? c->time : 0.0f; }

static void lm_run_layout(lm_ctx* c) {
    if (!c->doc) return;
    lm_layout_document(c);
    lm_finalize_text_boxes(c);
    lm_finalize_inline_boxes(c);
}

void lm_frame(lm_ctx* ctx, const lm_input* in, float dt,
              uint32_t* pixels, int w, int h, int stride_px) {
    if (!ctx) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    ctx->dt = dt;
    ctx->time += dt;
    ctx->viewport_w = w;
    ctx->viewport_h = h;
    if (in) {
        ctx->input = *in;
    } else {
        lm_memset_(&ctx->input, 0, sizeof(ctx->input));
    }
    /* lay out first (dirty flags from previous frame), then process input, which may trigger layout again */
    if (ctx->layout_dirty || ctx->style_dirty) lm_run_layout(ctx);
    lm_process_input(ctx);
    if (ctx->layout_dirty || ctx->style_dirty) lm_run_layout(ctx);
    if (ctx->tooltip_node && ctx->hover_element == ctx->tooltip_node) {
        ctx->hover_time += dt;
    }
    for (int i = 0; i < LM_MAX_TOASTS; i++) {
        if (ctx->toasts[i].text && ctx->toasts[i].life > 0.0f) {
            ctx->toasts[i].life -= dt;
            ctx->toasts[i].age += dt;
        }
    }
    lm_canvas_init(&ctx->canvas, pixels, w, h, stride_px);
    lm_paint(ctx);
    ctx->prev_input = ctx->input;
    ctx->initialized = 1;
}

void lm_dump(lm_ctx* ctx) {
#ifdef LANDMANLES_HOST
    if (!ctx || !ctx->doc) return;
    lm_node* n = ctx->html;
    while (n) {
        if (n->type == BG_NODE_ELEMENT) {
            for (int i = 0; i < (int)n->depth; i++) printf("  ");
            printf("<%s", lm_tag_name(n));
            if (n->id) printf(" id=%s", n->id);
            if (n->classes) printf(" class=%s", n->classes);
            printf("> box=(%.1f,%.1f %.1fx%.1f) display=%d\n",
                   (double)n->box.x, (double)n->box.y,
                   (double)n->box.w, (double)n->box.h, (int)n->st.display);
        } else if (n->type == BG_NODE_TEXT && n->text && n->text[0]) {
            for (int i = 0; i < (int)n->depth; i++) printf("  ");
            printf("\"%.32s\" runs=%d\n", n->text, n->run_count);
        }
        n = lm_node_next_in_tree(n);
    }
#else
    (void)ctx;
#endif
}


