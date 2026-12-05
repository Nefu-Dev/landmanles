/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 8 : HTML parser
 * ==========================================================================*/

static char* lm_decode_entities(lm_ctx* c, const char* s, int len) {
    char* out = (char*)lm_arena_alloc(&c->mem, (size_t)len * 4 + 8);
    if (!out) return NULL;
    int o = 0;
    int i = 0;
    while (i < len) {
        if (s[i] != '&') {
            out[o++] = s[i++];
            continue;
        }
        int j = i + 1;
        while (j < len && j - i < 12 && s[j] != ';' && s[j] != '&' &&
               !lm_is_space((unsigned char)s[j])) {
            j++;
        }
        if (j >= len || s[j] != ';') {
            out[o++] = s[i++];
            continue;
        }
        char name[16];
        int n = j - i - 1;
        if (n <= 0 || n >= (int)sizeof(name)) {
            out[o++] = s[i++];
            continue;
        }
        lm_memcpy_(name, s + i + 1, (size_t)n);
        name[n] = 0;
        uint32_t cp = 0;
        int ok = 1;
        if (name[0] == '#') {
            int p = 1;
            int base = 10;
            if (name[1] == 'x' || name[1] == 'X') { base = 16; p = 2; }
            int value = 0;
            int any = 0;
            for (; name[p]; p++) {
                int ch = name[p];
                int d = -1;
                if (ch >= '0' && ch <= '9') d = ch - '0';
                else if (base == 16 && ch >= 'a' && ch <= 'f') d = 10 + ch - 'a';
                else if (base == 16 && ch >= 'A' && ch <= 'F') d = 10 + ch - 'A';
                if (d < 0) { ok = 0; break; }
                value = value * base + d;
                any = 1;
            }
            if (!any) ok = 0;
            cp = (uint32_t)value;
        } else if (lm_streq_(name, "amp")) cp = '&';
        else if (lm_streq_(name, "lt")) cp = '<';
        else if (lm_streq_(name, "gt")) cp = '>';
        else if (lm_streq_(name, "quot")) cp = '"';
        else if (lm_streq_(name, "apos")) cp = '\'';
        else if (lm_streq_(name, "nbsp")) cp = ' ';
        else if (lm_streq_(name, "copy")) cp = 0x00A9;
        else if (lm_streq_(name, "reg")) cp = 0x00AE;
        else if (lm_streq_(name, "trade")) cp = 0x2122;
        else if (lm_streq_(name, "hellip")) cp = 0x2026;
        else if (lm_streq_(name, "mdash")) cp = 0x2014;
        else if (lm_streq_(name, "ndash")) cp = 0x2013;
        else if (lm_streq_(name, "times")) cp = 0x00D7;
        else if (lm_streq_(name, "divide")) cp = 0x00F7;
        else if (lm_streq_(name, "laquo")) cp = 0x00AB;
        else if (lm_streq_(name, "raquo")) cp = 0x00BB;
        else if (lm_streq_(name, "middot")) cp = 0x00B7;
        else if (lm_streq_(name, "bull")) cp = 0x2022;
        else if (lm_streq_(name, "deg")) cp = 0x00B0;
        else if (lm_streq_(name, "plusmn")) cp = 0x00B1;
        else if (lm_streq_(name, "euro")) cp = 0x20AC;
        else if (lm_streq_(name, "pound")) cp = 0x00A3;
        else if (lm_streq_(name, "yen")) cp = 0x00A5;
        else if (lm_streq_(name, "cent")) cp = 0x00A2;
        else if (lm_streq_(name, "sect")) cp = 0x00A7;
        else if (lm_streq_(name, "para")) cp = 0x00B6;
        else if (lm_streq_(name, "larr")) cp = 0x2190;
        else if (lm_streq_(name, "rarr")) cp = 0x2192;
        else if (lm_streq_(name, "uarr")) cp = 0x2191;
        else if (lm_streq_(name, "darr")) cp = 0x2193;
        else if (lm_streq_(name, "check")) cp = 0x2713;
        else ok = 0;
        if (ok && cp > 0 && cp < 0x110000) {
            o += lm_utf8_encode(cp, out + o);
        } else {
            out[o++] = s[i];
        }
        i = j + 1;
    }
    out[o] = 0;
    return out;
}

static int lm_ci_find(const char* s, int start, int len, const char* needle) {
    int n = (int)lm_strlen_(needle);
    for (int i = start; i + n <= len; i++) {
        int match = 1;
        for (int j = 0; j < n; j++) {
            if (lm_tolower_((unsigned char)s[i + j]) !=
                lm_tolower_((unsigned char)needle[j])) {
                match = 0;
                break;
            }
        }
        if (match) return i;
    }
    return -1;
}

static int lm_input_type_id(const char* t) {
    if (!t) return 0;
    if (lm_streq_(t, "password")) return 1;
    if (lm_streq_(t, "number")) return 2;
    if (lm_streq_(t, "search")) return 3;
    if (lm_streq_(t, "checkbox")) return 4;
    if (lm_streq_(t, "radio")) return 5;
    if (lm_streq_(t, "range")) return 6;
    if (lm_streq_(t, "switch")) return 7;
    if (lm_streq_(t, "hidden")) return 8;
    return 0;
}

static void lm_widget_init_state(lm_ctx* c, lm_node* n) {
    const char* v = lm_attr_get(n, "value");
    if (n->tag == BG_TAG_INPUT) {
        n->input_type = (uint8_t)lm_input_type_id(lm_attr_get(n, "type"));
        n->vmin = lm_attr_float(n, "min", 0.0f);
        n->vmax = lm_attr_float(n, "max", 100.0f);
        n->vstep = lm_attr_float(n, "step", 1.0f);
        if (n->input_type == 6 || n->input_type == 7) {
            n->vvalue = v ? lm_atof_(v, NULL) : lm_attr_float(n, "value", n->vmin);
        }
        if (n->input_type == 4 || n->input_type == 5 || n->input_type == 7) {
            if (lm_attr_exists(n, "checked")) n->flags |= BG_NF_CHECKED;
        }
        if (n->input_type != 4 && n->input_type != 5 && n->input_type != 6 &&
            n->input_type != 7 && n->input_type != 8) {
            if (v) n->value = lm_arena_strdup(&c->mem, v);
        }
    } else if (n->tag == BG_TAG_TEXTAREA) {
        n->input_type = 9;
        n->value = n->text ? lm_arena_strdup(&c->mem, n->text) : NULL;
        if (v && !n->value) n->value = lm_arena_strdup(&c->mem, v);
    } else if (n->tag == BG_TAG_SWITCH) {
        if (lm_attr_exists(n, "checked")) n->flags |= BG_NF_CHECKED;
        n->vmin = 0;
        n->vmax = 1;
    } else if (n->tag == BG_TAG_PROGRESS || n->tag == BG_TAG_METER) {
        n->vvalue = lm_attr_float(n, "value", 0.0f);
        n->vmin = lm_attr_float(n, "min", 0.0f);
        n->vmax = lm_attr_float(n, "max", 100.0f);
    } else if (n->tag == BG_TAG_RATING) {
        n->vvalue = lm_attr_float(n, "value", 0.0f);
        n->vmax = lm_attr_float(n, "max", 5.0f);
    } else if (n->tag == BG_TAG_GAUGE) {
        n->vvalue = lm_attr_float(n, "value", 0.0f);
        n->vmin = lm_attr_float(n, "min", 0.0f);
        n->vmax = lm_attr_float(n, "max", 100.0f);
    } else if (n->tag == BG_TAG_DETAILS || n->tag == BG_TAG_DIALOG) {
        if (lm_attr_exists(n, "open")) n->flags |= BG_NF_OPEN;
    } else if (n->tag == BG_TAG_OPTION) {
        if (lm_attr_exists(n, "selected")) n->flags |= BG_NF_CHECKED;
    }
    if (lm_attr_exists(n, "disabled")) n->flags |= BG_NF_DISABLED;
    if (!n->value) n->value = NULL;
}

/* Initialize widget state in one pass after parsing: does not depend on explicit/self-closing tags. */
static void lm_widget_init_tree(lm_ctx* c, lm_node* root) {
    lm_node* n = root;
    while (n) {
        if (n->type == BG_NODE_ELEMENT &&
            n->tag != BG_TAG_HTML && n->tag != BG_TAG_BODY) {
            lm_widget_init_state(c, n);
        }
        n = lm_node_next_in_tree(n);
    }
}

typedef struct lm_html_parser {
    lm_ctx*     c;
    const char* s;
    int         len;
    int         pos;
    lm_node*    root;
    lm_node*    cur;
} lm_html_parser;

static void lm_html_flush_text(lm_html_parser* p, int start) {
    if (p->pos <= start) return;
    char* text = lm_decode_entities(p->c, p->s + start, p->pos - start);
    if (text && text[0]) {
        lm_node* t = lm_node_new(p->c, BG_NODE_TEXT);
        if (t) {
            t->text = text;
            lm_node_append(p->cur, t);
        }
    }
}

static int lm_html_read_name(const char* s, int len, int pos, char* out, int cap) {
    int n = 0;
    while (pos < len) {
        char ch = s[pos];
        if (lm_is_alnum((unsigned char)ch) || ch == '-' || ch == '_' ||
            ch == ':' || ch == '.') {
            if (n < cap - 1) out[n++] = (char)lm_tolower_((unsigned char)ch);
            pos++;
        } else {
            break;
        }
    }
    out[n] = 0;
    return n;
}

static int lm_html_autoclose(int open_tag, int new_tag) {
    if (open_tag == BG_TAG_LI && new_tag == BG_TAG_LI) return 1;
    if (open_tag == BG_TAG_OPTION && new_tag == BG_TAG_OPTION) return 1;
    if (open_tag == BG_TAG_TR && (new_tag == BG_TAG_TR || new_tag == BG_TAG_THEAD ||
                                  new_tag == BG_TAG_TBODY)) return 1;
    if ((open_tag == BG_TAG_TD || open_tag == BG_TAG_TH) &&
        (new_tag == BG_TAG_TD || new_tag == BG_TAG_TH || new_tag == BG_TAG_TR)) return 1;
    if (open_tag == BG_TAG_P) {
        switch (new_tag) {
        case BG_TAG_P: case BG_TAG_DIV: case BG_TAG_SECTION:
        case BG_TAG_ARTICLE: case BG_TAG_HEADER: case BG_TAG_FOOTER:
        case BG_TAG_MAIN: case BG_TAG_NAV: case BG_TAG_ASIDE:
        case BG_TAG_UL: case BG_TAG_OL: case BG_TAG_TABLE:
        case BG_TAG_FORM: case BG_TAG_H1: case BG_TAG_H2: case BG_TAG_H3:
        case BG_TAG_H4: case BG_TAG_H5: case BG_TAG_H6: case BG_TAG_PRE:
            return 1;
        default:
            break;
        }
    }
    if (open_tag == BG_TAG_SUMMARY && new_tag == BG_TAG_SUMMARY) return 1;
    return 0;
}

static void lm_html_parse_tag(lm_html_parser* p) {
    lm_ctx* c = p->c;
    const char* s = p->s;
    int len = p->len;
    int pos = p->pos; /* points to '<' */
    pos++;
    int closing = 0;
    if (pos < len && s[pos] == '/') { closing = 1; pos++; }
    char name[64];
    int n = lm_html_read_name(s, len, pos, name, sizeof(name));
    pos += n;
    if (n == 0) {
        /* not a tag, treat as plain text */
        p->pos = pos;
        return;
    }
    int tag = lm_tag_by_name(name);

    if (closing) {
        /* find ancestor with same name and close it */
        lm_node* node = p->cur;
        while (node && node != p->root) {
            if (node->type == BG_NODE_ELEMENT &&
                (lm_streq_(node->tag_name, name) || node->tag == tag)) {
                p->cur = node->parent ? node->parent : p->root;
                break;
            }
            node = node->parent;
        }
        while (pos < len && s[pos] != '>') pos++;
        p->pos = pos + 1;
        return;
    }

    /* attribute parsing */
    lm_attribute attrs[24];
    int attr_count = 0;
    int self_closing = 0;
    while (pos < len) {
        while (pos < len && lm_is_space((unsigned char)s[pos])) pos++;
        if (pos >= len) break;
        if (s[pos] == '>') { pos++; break; }
        if (s[pos] == '/' && pos + 1 < len && s[pos + 1] == '>') {
            self_closing = 1;
            pos += 2;
            break;
        }
        char aname[64];
        int an = lm_html_read_name(s, len, pos, aname, sizeof(aname));
        pos += an;
        if (an == 0) { pos++; continue; }
        while (pos < len && lm_is_space((unsigned char)s[pos])) pos++;
        char* avalue = NULL;
        if (pos < len && s[pos] == '=') {
            pos++;
            while (pos < len && lm_is_space((unsigned char)s[pos])) pos++;
            int start = pos;
            char quote = 0;
            if (pos < len && (s[pos] == '"' || s[pos] == '\'')) {
                quote = s[pos];
                pos++;
                start = pos;
                while (pos < len && s[pos] != quote) pos++;
            } else {
                while (pos < len && !lm_is_space((unsigned char)s[pos]) &&
                       s[pos] != '>') pos++;
            }
            avalue = lm_decode_entities(c, s + start, pos - start);
            if (quote && pos < len) pos++;
        }
        if (attr_count < BG_ARRAY_COUNT(attrs)) {
            attrs[attr_count].name = lm_arena_strdup(&c->mem, aname);
            attrs[attr_count].value = avalue;
            attr_count++;
        }
    }
    p->pos = pos;

    if (tag == BG_TAG_HTML) c->html = c->html; /* placeholder */

    /* implicit closing */
    while (p->cur && p->cur != p->root && p->cur->type == BG_NODE_ELEMENT &&
           lm_html_autoclose(p->cur->tag, tag)) {
        p->cur = p->cur->parent;
    }

    lm_node* el = lm_node_new(c, BG_NODE_ELEMENT);
    if (!el) return;
    el->tag = (uint16_t)tag;
    el->tag_name = lm_arena_strdup(&c->mem, name);
    for (int i = 0; i < attr_count; i++) {
        if (!attrs[i].name) continue;
        lm_attr_set(c, el, attrs[i].name, attrs[i].value);
        if (lm_streq_(attrs[i].name, "id")) lm_node_set_id(c, el, attrs[i].value);
        else if (lm_streq_(attrs[i].name, "class")) lm_node_set_class(c, el, attrs[i].value);
        else if (lm_streq_(attrs[i].name, "style")) {
            el->inline_css = attrs[i].value ? lm_arena_strdup(&c->mem, attrs[i].value) : NULL;
        }
    }
    lm_node_append(p->cur, el);

    if (tag == BG_TAG_HTML) c->html = el;
    else if (tag == BG_TAG_BODY) c->body = el;

    /* raw-text elements */
    if (tag == BG_TAG_STYLE || tag == BG_TAG_SCRIPT || tag == BG_TAG_TITLE ||
        tag == BG_TAG_TEXTAREA) {
        char closebuf[80];
        closebuf[0] = '<';
        closebuf[1] = '/';
        lm_strlcpy_(closebuf + 2, name, sizeof(closebuf) - 2);
        int end = lm_ci_find(s, p->pos, len, closebuf);
        int content_start = p->pos;
        int content_end = (end >= 0) ? end : len;
        if (tag == BG_TAG_STYLE || tag == BG_TAG_TITLE) {
            char* raw = lm_decode_entities(c, s + content_start, content_end - content_start);
            el->text = raw;
        } else if (tag == BG_TAG_TEXTAREA) {
            el->text = lm_decode_entities(c, s + content_start, content_end - content_start);
            lm_widget_init_state(c, el);
        }
        if (end >= 0) {
            int close_end = lm_ci_find(s, end, len, ">");
            p->pos = (close_end >= 0) ? close_end + 1 : len;
        } else {
            p->pos = len;
        }
        return;
    }

    if (tag == BG_TAG_INPUT || tag == BG_TAG_IMG || tag == BG_TAG_BR ||
        tag == BG_TAG_HR || tag == BG_TAG_META || tag == BG_TAG_LINK ||
        self_closing) {
        lm_widget_init_state(c, el);
        return;
    }
    if (lm_node_is_void_tag(tag)) {
        lm_widget_init_state(c, el);
        return;
    }
    p->cur = el;
}

static void lm_html_parse_run(lm_html_parser* p, int into_existing) {
    int text_start = p->pos;
    while (p->pos < p->len) {
        char ch = p->s[p->pos];
        if (ch != '<') { p->pos++; continue; }
        if (p->pos + 1 < p->len && p->s[p->pos + 1] == '!') {
            lm_html_flush_text(p, text_start);
            if (p->pos + 3 < p->len && p->s[p->pos + 2] == '-' &&
                p->s[p->pos + 3] == '-') {
                int end = lm_ci_find(p->s, p->pos + 4, p->len, "-->");
                p->pos = (end >= 0) ? end + 3 : p->len;
            } else {
                while (p->pos < p->len && p->s[p->pos] != '>') p->pos++;
                p->pos++;
            }
            text_start = p->pos;
            continue;
        }
        if (p->pos + 1 < p->len &&
            (lm_is_alpha((unsigned char)p->s[p->pos + 1]) ||
             p->s[p->pos + 1] == '/')) {
            lm_html_flush_text(p, text_start);
            lm_html_parse_tag(p);
            text_start = p->pos;
            continue;
        }
        p->pos++;
    }
    lm_html_flush_text(p, text_start);
    (void)into_existing;
}

static lm_node* lm_html_parse_document(lm_ctx* c, const char* html, int len) {
    lm_node* doc = lm_node_new(c, BG_NODE_DOCUMENT);
    if (!doc) return NULL;
    lm_html_parser p;
    lm_memset_(&p, 0, sizeof(p));
    p.c = c;
    p.s = html;
    p.len = len;
    p.pos = 0;
    p.root = doc;
    p.cur = doc;
    lm_html_parse_run(&p, 0);

    if (!c->html) {
        lm_node* h = lm_node_new(c, BG_NODE_ELEMENT);
        if (h) {
            h->tag = BG_TAG_HTML;
            h->tag_name = "html";
            h->flags |= BG_NF_DIRTY_STYLE;
            c->html = h;
        }
    }
    if (!c->body) {
        lm_node* b = lm_node_new(c, BG_NODE_ELEMENT);
        if (b) {
            b->tag = BG_TAG_BODY;
            b->tag_name = "body";
            b->flags |= BG_NF_DIRTY_STYLE;
            c->body = b;
            lm_node_append(c->html, b);
        }
        /* move other children of doc into body */
        lm_node* child = doc->first;
        while (child) {
            lm_node* next = child->next;
            if (child != c->html) {
                lm_node_detach(child);
                lm_node_append(c->body, child);
            }
            child = next;
        }
    }
    /* ensure html is a child of doc */
    if (c->html && c->html->parent != doc) {
        lm_node_detach(c->html);
        lm_node_append(doc, c->html);
    }
    if (c->body && c->body->parent != c->html) {
        lm_node_detach(c->body);
        lm_node_append(c->html, c->body);
    }
    lm_widget_init_tree(c, doc);
    c->doc = doc;
    return doc;
}

static void lm_html_parse_fragment(lm_ctx* c, lm_node* parent, const char* html, int len) {
    lm_node* temp = lm_node_new(c, BG_NODE_DOCUMENT);
    if (!temp) return;
    lm_html_parser p;
    lm_memset_(&p, 0, sizeof(p));
    p.c = c;
    p.s = html;
    p.len = len;
    p.pos = 0;
    p.root = temp;
    p.cur = temp;
    lm_html_parse_run(&p, 1);
    lm_node* child = temp->first;
    while (child) {
        lm_node* next = child->next;
        lm_widget_init_tree(c, child);
        lm_node_detach(child);
        lm_node_append(parent, child);
        child = next;
    }
}

