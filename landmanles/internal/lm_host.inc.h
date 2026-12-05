/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 15 : Host tools (PPM / PNG output)
 *
 * These functions exist only when LANDMANLES_HOST is defined; used by desktop simulation, CI screenshots and examples.
 * They are not part of the bare-metal runtime path, so stdio is safe to use here.
 *
 * PNG uses a "stored (uncompressed) deflate" writer: no zlib dependency, only stored blocks,
 * output is large but the implementation is tiny - enough for regression screenshots.
 * ==========================================================================*/
#ifdef LANDMANLES_HOST

static uint32_t lm_host_crc_update_(uint32_t crc, const uint8_t* data, int len) {
    /* bit-wise CRC32, avoids a 256-entry static table; host-only, speed is not critical. */
    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int k = 0; k < 8; k++) {
            uint32_t mask = (uint32_t)(-(int32_t)(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return crc;
}

static uint32_t lm_host_adler32_(const uint8_t* data, int len) {
    uint32_t a = 1u;
    uint32_t b = 0u;
    int i = 0;
    while (i < len) {
        int chunk = len - i;
        if (chunk > 5552) chunk = 5552;
        for (int k = 0; k < chunk; k++) {
            a += data[i + k];
            b += a;
        }
        a %= 65521u;
        b %= 65521u;
        i += chunk;
    }
    return (b << 16) | a;
}

static void lm_host_put_u32be_(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xFF);
    p[1] = (uint8_t)((v >> 16) & 0xFF);
    p[2] = (uint8_t)((v >> 8) & 0xFF);
    p[3] = (uint8_t)(v & 0xFF);
}

static int lm_host_write_chunk_(FILE* f, const char* type,
                                const uint8_t* data, int len) {
    uint8_t head[8];
    lm_host_put_u32be_(head, (uint32_t)len);
    for (int i = 0; i < 4; i++) head[4 + i] = (uint8_t)type[i];
    if (fwrite(head, 1, 8, f) != 8) return 0;
    if (len > 0 && data) {
        if (fwrite(data, 1, (size_t)len, f) != (size_t)len) return 0;
    }
    uint32_t crc = 0xFFFFFFFFu;
    crc = lm_host_crc_update_(crc, (const uint8_t*)type, 4);
    if (len > 0 && data) crc = lm_host_crc_update_(crc, data, len);
    crc ^= 0xFFFFFFFFu;
    uint8_t tail[4];
    lm_host_put_u32be_(tail, crc);
    return fwrite(tail, 1, 4, f) == 4;
}

int lm_host_write_ppm(const char* path, const uint32_t* pixels, int w, int h) {
    if (!path || !pixels || w <= 0 || h <= 0) return 0;
    FILE* f = fopen(path, "wb");
    if (!f) return 0;
    char header[64];
    int n = snprintf(header, sizeof(header), "P6\n%d %d\n255\n", w, h);
    if (n <= 0) { fclose(f); return 0; }
    if (fwrite(header, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        return 0;
    }
    uint8_t row[3 * 4096];
    int cap = (int)(sizeof(row) / 3);
    int ok = 1;
    for (int y = 0; y < h && ok; y++) {
        const uint32_t* src = pixels + (size_t)y * (size_t)w;
        int x = 0;
        while (x < w) {
            int n2 = w - x;
            if (n2 > cap) n2 = cap;
            for (int i = 0; i < n2; i++) {
                uint32_t v = src[x + i];
                row[i * 3 + 0] = (uint8_t)((v >> 24) & 0xFF);
                row[i * 3 + 1] = (uint8_t)((v >> 16) & 0xFF);
                row[i * 3 + 2] = (uint8_t)((v >> 8) & 0xFF);
            }
            if (fwrite(row, 1, (size_t)n2 * 3u, f) != (size_t)n2 * 3u) {
                ok = 0;
                break;
            }
            x += n2;
        }
    }
    fclose(f);
    return ok;
}

int lm_host_write_png(const char* path, const uint32_t* pixels, int w, int h) {
    if (!path || !pixels || w <= 0 || h <= 0) return 0;
    int row_bytes = 1 + w * 4;
    int raw_bytes = row_bytes * h;
    uint8_t* raw = (uint8_t*)malloc((size_t)raw_bytes);
    if (!raw) return 0;
    for (int y = 0; y < h; y++) {
        const uint32_t* src = pixels + (size_t)y * (size_t)w;
        uint8_t* dst = raw + (size_t)y * (size_t)row_bytes;
        dst[0] = 0; /* filter: none */
        for (int x = 0; x < w; x++) {
            uint32_t v = src[x];
            dst[1 + x * 4 + 0] = (uint8_t)((v >> 24) & 0xFF);
            dst[1 + x * 4 + 1] = (uint8_t)((v >> 16) & 0xFF);
            dst[1 + x * 4 + 2] = (uint8_t)((v >> 8) & 0xFF);
            dst[1 + x * 4 + 3] = (uint8_t)(v & 0xFF);
        }
    }

    /* zlib stream: 2-byte header + stored deflate block + 4-byte Adler32. */
    int blocks = (raw_bytes + 65534) / 65535;
    if (blocks < 1) blocks = 1;
    int zlen = 2 + raw_bytes + blocks * 5 + 4;
    uint8_t* z = (uint8_t*)malloc((size_t)zlen);
    if (!z) {
        free(raw);
        return 0;
    }
    int off = 0;
    z[off++] = 0x78; /* CMF */
    z[off++] = 0x01; /* FLG: no dictionary, fastest */
    int pos = 0;
    while (pos < raw_bytes || pos == 0) {
        int n = raw_bytes - pos;
        if (n > 65535) n = 65535;
        int last = (pos + n >= raw_bytes) ? 1 : 0;
        z[off++] = (uint8_t)last;
        z[off++] = (uint8_t)(n & 0xFF);
        z[off++] = (uint8_t)((n >> 8) & 0xFF);
        z[off++] = (uint8_t)((~n) & 0xFF);
        z[off++] = (uint8_t)(((~n) >> 8) & 0xFF);
        lm_memcpy_(z + off, raw + pos, (size_t)n);
        off += n;
        pos += n;
        if (n == 0) break;
    }
    uint32_t adler = lm_host_adler32_(raw, raw_bytes);
    lm_host_put_u32be_(z + off, adler);
    off += 4;
    free(raw);

    FILE* f = fopen(path, "wb");
    if (!f) {
        free(z);
        return 0;
    }
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    int ok = fwrite(sig, 1, 8, f) == 8;
    if (ok) {
        uint8_t ihdr[13];
        lm_host_put_u32be_(ihdr + 0, (uint32_t)w);
        lm_host_put_u32be_(ihdr + 4, (uint32_t)h);
        ihdr[8] = 8;  /* bit depth */
        ihdr[9] = 6;  /* RGBA */
        ihdr[10] = 0; /* compression */
        ihdr[11] = 0; /* filter */
        ihdr[12] = 0; /* interlace */
        ok = lm_host_write_chunk_(f, "IHDR", ihdr, 13);
    }
    if (ok) ok = lm_host_write_chunk_(f, "IDAT", z, off);
    if (ok) ok = lm_host_write_chunk_(f, "IEND", NULL, 0);
    fclose(f);
    free(z);
    return ok;
}

#endif /* LANDMANLES_HOST */

