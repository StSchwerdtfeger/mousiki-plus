// The looks of old computers, built as their hardware built a picture (included by video_player.cpp after video_fx_retro.inc):
//   ZX Spectrum (29): 8 colours x 2 brightnesses, but only TWO colours in every 8 x 8 cell (ink and paper): the famous colour clash
//   Amstrad CPC (30): the 27 colours of the hardware palette (three levels per colour gun), wide pixels (mode 0: 160 x 200), ordered dither
//   Teletext (31): 40 x 24 character cells of 2 x 3 mosaic blocks, two of the eight colours in every cell; Teletext High-Res (43): 80 x 48 of them
//   Amiga HAM (32): hold-and-modify -- a palette of 16, and every pixel either takes one of them or changes ONE colour gun of the pixel before it
//   ASCII (37): the picture drawn with 224 characters, about 180 across: edges as lines along them (| / \\ - _), every other cell the
//   character whose shape is nearest to the picture there (4 x 8 blocks of ink); the shades spread over the characters by a contrast-limited equalisation

// ------------------------------------------------------------------ ZX Spectrum
void fx_spectrum(const FxCtx& c) {
    const int w = c.w, h = c.h;
    const int vs = std::max(1, w / 256);   // real pixels per picture pixel: about 256 across
    const int vw = (w + vs - 1) / vs, vh = (h + vs - 1) / vs;
    static const FxGammaLut lift(0.68f);
    std::vector<float> img(static_cast<size_t>(vw) * vh * 3);   // the picture at the Spectrum's resolution, a little more colourful and lighter
    par_rows(vh, [&](int r0, int r1) {
        for (int vy = r0; vy < r1; ++vy)
            for (int vx = 0; vx < vw; ++vx) {
                float sum[3] = {0, 0, 0};
                int n = 0;
                for (int y = vy * vs; y < std::min(h, vy * vs + vs); ++y)
                    for (int x = vx * vs; x < std::min(w, vx * vs + vs); ++x) {
                        const uint8_t* s = c.at(x, y);
                        sum[0] += s[0];
                        sum[1] += s[1];
                        sum[2] += s[2];
                        ++n;
                    }
                float* o = &img[(static_cast<size_t>(vy) * vw + vx) * 3];
                const float m[3] = {sum[0] / static_cast<float>(n), sum[1] / static_cast<float>(n), sum[2] / static_cast<float>(n)};
                const float l = 0.299f * m[0] + 0.587f * m[1] + 0.114f * m[2];
                for (int k = 0; k < 3; ++k) o[k] = lift.at(std::clamp((l + (m[k] - l) * 1.3f - 128.0f) * 1.12f + 128.0f, 0.0f, 255.0f));
            }
    });
    // the palette: bit 0 blue, bit 1 red, bit 2 green (as on the machine); 0xCD normal, 0xFF bright, black is black in both
    auto pal = [](int idx, int bright, float* o) {
        const float lv = idx == 0 ? 0.0f : bright ? 255.0f : 205.0f;
        o[0] = (idx & 2) ? lv : 0.0f;
        o[1] = (idx & 4) ? lv : 0.0f;
        o[2] = (idx & 1) ? lv : 0.0f;
    };
    const int pat = fx_pat(c.dither, 3);
    const int ncx = (vw + 7) / 8, ncy = (vh + 7) / 8;
    par_rows(ncy, [&](int r0, int r1) {
        for (int cy = r0; cy < r1; ++cy)
            for (int cx = 0; cx < ncx; ++cx) {
                const int px0 = cx * 8, py0 = cy * 8;
                const int cw = std::min(8, vw - px0), ch = std::min(8, vh - py0);
                float best_err = 1e30f, bi[3] = {0, 0, 0}, bp[3] = {0, 0, 0};
                for (int bright = 0; bright < 2; ++bright) {
                    float pc[8][3];
                    for (int i = 0; i < 8; ++i) pal(i, bright, pc[i]);
                    int hist[8] = {0, 0, 0, 0, 0, 0, 0, 0};
                    for (int y = 0; y < ch; ++y)
                        for (int x = 0; x < cw; ++x) {
                            const float* p = &img[(static_cast<size_t>(py0 + y) * vw + px0 + x) * 3];
                            int bj = 0;
                            float bd = 1e30f;
                            for (int i = 0; i < 8; ++i) {
                                const float dr = p[0] - pc[i][0], dg = p[1] - pc[i][1], db = p[2] - pc[i][2];
                                const float dd = 0.30f * dr * dr + 0.59f * dg * dg + 0.11f * db * db;
                                if (dd < bd) {
                                    bd = dd;
                                    bj = i;
                                }
                            }
                            ++hist[bj];
                        }
                    int top[3] = {0, 1, 2};   // the three colours this cell uses most (ties: the lower index)
                    {
                        int order[8] = {0, 1, 2, 3, 4, 5, 6, 7};
                        std::stable_sort(order, order + 8, [&](int a, int b) { return hist[a] > hist[b]; });
                        top[0] = order[0];
                        top[1] = order[1];
                        top[2] = order[2];
                    }
                    for (int a = 0; a < 3; ++a)
                        for (int b = a + 1; b < 3; ++b) {
                            const float* A = pc[top[a]];
                            const float* B = pc[top[b]];
                            const float ab[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]};
                            const float len2 = std::max(1.0f, ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2]);
                            float err = 0.0f;
                            for (int y = 0; y < ch; ++y)
                                for (int x = 0; x < cw; ++x) {
                                    const float* p = &img[(static_cast<size_t>(py0 + y) * vw + px0 + x) * 3];
                                    const float tp = std::clamp(((p[0] - A[0]) * ab[0] + (p[1] - A[1]) * ab[1] + (p[2] - A[2]) * ab[2]) / len2, 0.0f, 1.0f);
                                    const float rank = (static_cast<float>(fx_dither_rank(pat, px0 + x, py0 + y)) + 0.5f) / 1024.0f;
                                    const float* P = tp > rank ? B : A;
                                    const float dr = p[0] - P[0], dg = p[1] - P[1], db = p[2] - P[2];
                                    err += 0.30f * dr * dr + 0.59f * dg * dg + 0.11f * db * db;
                                }
                            if (err < best_err) {
                                best_err = err;
                                for (int k = 0; k < 3; ++k) {
                                    bi[k] = B[k];
                                    bp[k] = A[k];
                                }
                            }
                        }
                }
                const float ab[3] = {bi[0] - bp[0], bi[1] - bp[1], bi[2] - bp[2]};
                const float len2 = std::max(1.0f, ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2]);
                for (int y = 0; y < ch; ++y)
                    for (int x = 0; x < cw; ++x) {
                        const float* p = &img[(static_cast<size_t>(py0 + y) * vw + px0 + x) * 3];
                        const float tp = std::clamp(((p[0] - bp[0]) * ab[0] + (p[1] - bp[1]) * ab[1] + (p[2] - bp[2]) * ab[2]) / len2, 0.0f, 1.0f);
                        const float rank = (static_cast<float>(fx_dither_rank(pat, px0 + x, py0 + y)) + 0.5f) / 1024.0f;
                        const float* P = tp > rank ? bi : bp;
                        const uint8_t col[3] = {fx_clamp(P[0]), fx_clamp(P[1]), fx_clamp(P[2])};
                        for (int yy = (py0 + y) * vs; yy < std::min(h, (py0 + y) * vs + vs); ++yy) {
                            uint8_t* q = c.out((px0 + x) * vs, yy);
                            for (int xx = (px0 + x) * vs; xx < std::min(w, (px0 + x) * vs + vs); ++xx, q += 3) {
                                q[0] = col[0];
                                q[1] = col[1];
                                q[2] = col[2];
                            }
                        }
                    }
            }
    });
}

// ------------------------------------------------------------------ Amstrad CPC
void fx_cpc(const FxCtx& c) {
    const int w = c.w, h = c.h;
    const int bw = c.braille ? 2 : std::max(2, (w + 159) / 160);   // mode 0: 160 pixels across, each twice as wide as tall
    const int bh = std::max(1, bw / 2);
    const int pat = fx_pat(c.dither, 3);
    const int brows = (h + bh - 1) / bh;
    par_rows(brows, [&](int r0, int r1) {
        for (int br = r0; br < r1; ++br) {
            const int by = br * bh;
            for (int bx = 0, bc = 0; bx < w; bx += bw, ++bc) {
                const int x1 = std::min(w, bx + bw), y1 = std::min(h, by + bh);
                float sum[3] = {0, 0, 0};
                for (int y = by; y < y1; ++y)
                    for (int x = bx; x < x1; ++x) {
                        const uint8_t* s = c.at(x, y);
                        sum[0] += s[0];
                        sum[1] += s[1];
                        sum[2] += s[2];
                    }
                const float n = static_cast<float>((x1 - bx) * (y1 - by));
                const float rank = (static_cast<float>(fx_dither_rank(pat, bc, br)) + 0.5f) / 1024.0f;
                uint8_t col[3];
                for (int k = 0; k < 3; ++k) {
                    const float v = std::clamp(((sum[k] / n) - 128.0f) * 1.12f + 128.0f, 0.0f, 255.0f) / 127.5f;   // 0 .. 2: the three levels of a gun
                    const int lv = std::clamp(static_cast<int>(std::floor(v + 0.5f + (rank - 0.5f) * 0.72f)), 0,
                                              2);   // (a little less than a full step of dither: less colour noise)
                    col[k] = lv == 0 ? 0 : lv == 1 ? 127 : 255;
                }
                for (int y = by; y < y1; ++y) {
                    uint8_t* q = c.out(bx, y);
                    for (int x = bx; x < x1; ++x, q += 3) {
                        q[0] = col[0];
                        q[1] = col[1];
                        q[2] = col[2];
                    }
                }
            }
        }
    });
}

// ------------------------------------------------------------------ Teletext
// `high` (Teletext High-Res, 43): 80 x 48 characters instead of 40 x 24 -- four times the mosaic blocks, so faces a few blocks wide keep their
// eyes and mouth. Both: before the colours are chosen, the brightness detail of every block against its neighbourhood (5 x 5 blocks) is
// strengthened (limited to +-80 levels, the colour left alone): a small dark eye in a bright face is no longer averaged into the white.
void fx_teletext(const FxCtx& c, bool high) {
    const int w = c.w, h = c.h;
    static const FxGammaLut lift(0.8f);
    int cols = high ? 80 : 40, rows = high ? 48 : 24;   // characters; every one is 2 x 3 mosaic blocks
    cols = std::max(1, std::min(cols, w / 2));           // (a tiny picture, e.g. braille dots: at least a pixel a block)
    rows = std::max(1, std::min(rows, h / 3));
    const int bw = cols * 2, bh = rows * 3;
    auto x_of = [&](int sx) { return static_cast<int>(static_cast<long long>(sx) * w / bw); };
    auto y_of = [&](int sy) { return static_cast<int>(static_cast<long long>(sy) * h / bh); };
    // the blocks: their mean colour, a little more colourful and lighter (as before)
    std::vector<float> blk(static_cast<size_t>(bw) * bh * 3), lum(static_cast<size_t>(bw) * bh);
    par_rows(bh, [&](int r0, int r1) {
        for (int sy = r0; sy < r1; ++sy)
            for (int sx = 0; sx < bw; ++sx) {
                const int xa = x_of(sx), xb = std::max(xa + 1, x_of(sx + 1)), ya = y_of(sy), yb = std::max(ya + 1, y_of(sy + 1));
                float sum[3] = {0, 0, 0};
                int n = 0;
                for (int y = ya; y < std::min(h, yb); ++y)
                    for (int x = xa; x < std::min(w, xb); ++x) {
                        const uint8_t* s = c.at(x, y);
                        sum[0] += s[0];
                        sum[1] += s[1];
                        sum[2] += s[2];
                        ++n;
                    }
                const float inv = 1.0f / static_cast<float>(std::max(1, n));
                const float m[3] = {sum[0] * inv, sum[1] * inv, sum[2] * inv};
                const float l = 0.299f * m[0] + 0.587f * m[1] + 0.114f * m[2];
                float* o = &blk[(static_cast<size_t>(sy) * bw + sx) * 3];
                for (int k = 0; k < 3; ++k) o[k] = lift.at(std::clamp((l + (m[k] - l) * 1.3f - 128.0f) * 1.12f + 128.0f, 0.0f, 255.0f));
                lum[static_cast<size_t>(sy) * bw + sx] = 0.30f * o[0] + 0.59f * o[1] + 0.11f * o[2];
            }
    });
    // local contrast: each block's brightness against the mean of the 5 x 5 blocks around it, 0.8 times stronger
    std::vector<float> sub(static_cast<size_t>(bw) * bh * 3);
    par_rows(bh, [&](int r0, int r1) {
        for (int sy = r0; sy < r1; ++sy)
            for (int sx = 0; sx < bw; ++sx) {
                float sum = 0.0f;
                int n = 0;
                for (int y = std::max(0, sy - 2); y <= std::min(bh - 1, sy + 2); ++y)
                    for (int x = std::max(0, sx - 2); x <= std::min(bw - 1, sx + 2); ++x) {
                        sum += lum[static_cast<size_t>(y) * bw + x];
                        ++n;
                    }
                const size_t i = static_cast<size_t>(sy) * bw + sx;
                const float d = std::clamp(0.8f * (lum[i] - sum / static_cast<float>(n)), -80.0f, 80.0f);
                for (int k = 0; k < 3; ++k) sub[i * 3 + k] = blk[i * 3 + k] + d;
            }
    });
    par_rows(rows, [&](int r0, int r1) {
        for (int cy = r0; cy < r1; ++cy)
            for (int cx = 0; cx < cols; ++cx) {
                const float* cell[6];
                for (int j = 0; j < 6; ++j) cell[j] = &sub[((static_cast<size_t>(cy) * 3 + (j >> 1)) * bw + cx * 2 + (j & 1)) * 3];   // 2 across, 3 down
                auto dist = [&](int j, int col) {
                    float d = 0.0f;
                    for (int k = 0; k < 3; ++k) {
                        const float wk = k == 0 ? 0.30f : k == 1 ? 0.59f : 0.11f;
                        const float cc = (col >> k & 1) ? 255.0f : 0.0f;   // bit 0 red, bit 1 green, bit 2 blue
                        d += wk * (cell[j][k] - cc) * (cell[j][k] - cc);
                    }
                    return d;
                };
                float dd[6][8];
                for (int j = 0; j < 6; ++j)
                    for (int a = 0; a < 8; ++a) dd[j][a] = dist(j, a);
                int ba = 0, bb = 1;
                float best = 1e30f;
                for (int a = 0; a < 8; ++a)   // the two colours of the cell that fit its six blocks best
                    for (int b = a + 1; b < 8; ++b) {
                        float err = 0.0f;
                        for (int j = 0; j < 6; ++j) err += std::min(dd[j][a], dd[j][b]);
                        if (err < best) {
                            best = err;
                            ba = a;
                            bb = b;
                        }
                    }
                for (int j = 0; j < 6; ++j) {
                    const int pick = dd[j][ba] <= dd[j][bb] ? ba : bb;
                    const uint8_t col[3] = {static_cast<uint8_t>((pick & 1) ? 255 : 0), static_cast<uint8_t>((pick & 2) ? 255 : 0),
                                            static_cast<uint8_t>((pick & 4) ? 255 : 0)};
                    const int sx = cx * 2 + (j & 1), sy = cy * 3 + (j >> 1);
                    const int xa = x_of(sx), xb = std::max(xa + 1, x_of(sx + 1)), ya = y_of(sy), yb = std::max(ya + 1, y_of(sy + 1));
                    for (int y = ya; y < std::min(h, yb); ++y) {
                        uint8_t* q = c.out(xa, y);
                        for (int x = xa; x < std::min(w, xb); ++x, q += 3) {
                            q[0] = col[0];
                            q[1] = col[1];
                            q[2] = col[2];
                        }
                    }
                }
            }
    });
}

// ------------------------------------------------------------------ Amiga HAM (HAM6: 12 bit colour, 16 palette entries)
void fx_ham(const FxCtx& c) {
    const int w = c.w, h = c.h;
    const int bs = c.braille ? 1 : std::clamp(w / 320, 1, 4);
    const int vw = (w + bs - 1) / bs, vh = (h + bs - 1) / bs;
    std::vector<uint8_t> img(static_cast<size_t>(vw) * vh * 3);   // the picture at the Amiga's resolution, 4 bits a colour (0 .. 15)
    par_rows(vh, [&](int r0, int r1) {
        for (int vy = r0; vy < r1; ++vy)
            for (int vx = 0; vx < vw; ++vx) {
                float sum[3] = {0, 0, 0};
                int n = 0;
                for (int y = vy * bs; y < std::min(h, vy * bs + bs); ++y)
                    for (int x = vx * bs; x < std::min(w, vx * bs + bs); ++x) {
                        const uint8_t* s = c.at(x, y);
                        sum[0] += s[0];
                        sum[1] += s[1];
                        sum[2] += s[2];
                        ++n;
                    }
                for (int k = 0; k < 3; ++k)
                    img[(static_cast<size_t>(vy) * vw + vx) * 3 + static_cast<size_t>(k)] =
                        static_cast<uint8_t>(std::clamp(static_cast<int>(sum[k] / static_cast<float>(n) / 17.0f + 0.5f), 0, 15));
            }
    });
    // the 16 palette colours: a median cut of the picture's colours (4 bits a colour), the same way every time
    struct Entry {
        int rgb[3];
        int count;
    };
    std::vector<Entry> all;
    {
        std::vector<int> hist(4096, 0);
        for (size_t i = 0; i < img.size(); i += 3) ++hist[static_cast<size_t>(img[i]) * 256 + static_cast<size_t>(img[i + 1]) * 16 + img[i + 2]];
        for (int i = 0; i < 4096; ++i)
            if (hist[static_cast<size_t>(i)] > 0) all.push_back({{i >> 8, (i >> 4) & 15, i & 15}, hist[static_cast<size_t>(i)]});
    }
    std::vector<std::vector<Entry>> boxes;
    boxes.push_back(all);
    while (boxes.size() < 16) {
        int pick = -1;
        long long bestScore = 0;
        for (size_t b = 0; b < boxes.size(); ++b) {
            if (boxes[b].size() < 2) continue;
            int lo[3] = {15, 15, 15}, hi[3] = {0, 0, 0};
            long long pop = 0;
            for (const Entry& e : boxes[b]) {
                pop += e.count;
                for (int k = 0; k < 3; ++k) {
                    lo[k] = std::min(lo[k], e.rgb[k]);
                    hi[k] = std::max(hi[k], e.rgb[k]);
                }
            }
            const long long score = pop * (std::max({hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]}) + 1);
            if (score > bestScore) {
                bestScore = score;
                pick = static_cast<int>(b);
            }
        }
        if (pick < 0) break;
        std::vector<Entry> box = std::move(boxes[static_cast<size_t>(pick)]);
        int lo[3] = {15, 15, 15}, hi[3] = {0, 0, 0};
        for (const Entry& e : box)
            for (int k = 0; k < 3; ++k) {
                lo[k] = std::min(lo[k], e.rgb[k]);
                hi[k] = std::max(hi[k], e.rgb[k]);
            }
        int axis = 0;
        for (int k = 1; k < 3; ++k)
            if (hi[k] - lo[k] > hi[axis] - lo[axis]) axis = k;
        std::stable_sort(box.begin(), box.end(), [&](const Entry& a, const Entry& b) { return a.rgb[axis] < b.rgb[axis]; });
        long long total = 0, run = 0;
        for (const Entry& e : box) total += e.count;
        size_t cut = 1;
        for (size_t i = 0; i < box.size(); ++i) {
            run += box[i].count;
            if (run * 2 >= total) {
                cut = std::clamp<size_t>(i + 1, 1, box.size() - 1);
                break;
            }
        }
        boxes[static_cast<size_t>(pick)] = std::vector<Entry>(box.begin(), box.begin() + static_cast<long>(cut));
        boxes.push_back(std::vector<Entry>(box.begin() + static_cast<long>(cut), box.end()));
    }
    int pal[16][3] = {};
    int np = 0;
    for (const auto& b : boxes) {
        if (np >= 16 || b.empty()) continue;
        long long s[3] = {0, 0, 0}, n = 0;
        for (const Entry& e : b) {
            for (int k = 0; k < 3; ++k) s[k] += static_cast<long long>(e.rgb[k]) * e.count;
            n += e.count;
        }
        for (int k = 0; k < 3; ++k) pal[np][k] = static_cast<int>((s[k] + n / 2) / std::max(1LL, n));
        ++np;
    }
    if (np == 0) {
        np = 1;
        pal[0][0] = pal[0][1] = pal[0][2] = 0;
    }
    // the darkest colour is entry 0: every line starts with it (the border colour)
    int dark = 0;
    for (int i = 1; i < np; ++i)
        if (pal[i][0] * 3 + pal[i][1] * 6 + pal[i][2] < pal[dark][0] * 3 + pal[dark][1] * 6 + pal[dark][2]) dark = i;
    if (dark != 0)
        for (int k = 0; k < 3; ++k) std::swap(pal[0][k], pal[dark][k]);
    par_rows(vh, [&](int r0, int r1) {
        for (int vy = r0; vy < r1; ++vy) {
            int cur[3] = {pal[0][0], pal[0][1], pal[0][2]};
            for (int vx = 0; vx < vw; ++vx) {
                const uint8_t* t = &img[(static_cast<size_t>(vy) * vw + vx) * 3];
                // the choices: one of the palette colours, or the pixel before with ONE colour gun set to the target's value
                int best[3] = {cur[0], cur[1], cur[2]};
                float bd = 1e30f;
                auto consider = [&](const int* cand) {
                    const float dr = static_cast<float>(cand[0] - t[0]), dg = static_cast<float>(cand[1] - t[1]), db = static_cast<float>(cand[2] - t[2]);
                    const float dd = 0.30f * dr * dr + 0.59f * dg * dg + 0.11f * db * db;
                    if (dd < bd) {
                        bd = dd;
                        best[0] = cand[0];
                        best[1] = cand[1];
                        best[2] = cand[2];
                    }
                };
                for (int i = 0; i < np; ++i) consider(pal[i]);
                for (int k = 0; k < 3; ++k) {
                    int m[3] = {cur[0], cur[1], cur[2]};
                    m[k] = t[k];
                    consider(m);
                }
                cur[0] = best[0];
                cur[1] = best[1];
                cur[2] = best[2];
                const uint8_t col[3] = {static_cast<uint8_t>(cur[0] * 17), static_cast<uint8_t>(cur[1] * 17), static_cast<uint8_t>(cur[2] * 17)};
                for (int y = vy * bs; y < std::min(h, vy * bs + bs); ++y) {
                    uint8_t* q = c.out(vx * bs, y);
                    for (int x = vx * bs; x < std::min(w, vx * bs + bs); ++x, q += 3) {
                        q[0] = col[0];
                        q[1] = col[1];
                        q[2] = col[2];
                    }
                }
            }
        }
    });
}

// ------------------------------------------------------------------ ASCII
// The picture drawn with characters chosen by SHAPE, after ascii-openings by Brayham Jaimes (MIT, THIRD_PARTY_LICENSES.txt):
//  - about 98 characters across (ASCII High-Res, 44: about 160), plain ASCII in a heavy font: big enough to be read as characters;
//  - the picture is first made bold: blacks crushed, colours and edges stronger;
//  - every cell is 3 x 4 samples, its light and dark pushed apart, and the character with the nearest 12 numbers wins;
//  - a character stays until another one is clearly better (no flicker between frames);
//  - the character takes the cell's colour at full strength, on black, with a soft bloom around it.
#include "video_fx_ascii_font.inc"

// The characters of the frame before, for the size in use (one per thread; a picture that takes turns with another one of the same size only
// finds characters there that are kept if they are nearly as good anyway).
struct AsciiMemory {
    int cols = 0, rows = 0, cw = 0;
    std::vector<uint8_t> prev; // the glyph of every cell (0 = the space: nothing to keep)
    std::vector<uint8_t> atlas; // the glyphs at the cell's size, 0 .. 255
};

// The bloom of the ASCII looks: a narrow and a wide blur of the drawn characters at a quarter of the size, added on top. Whole numbers where it
// runs for every pixel.
void fx_ascii_bloom(const FxCtx& c, int cw) {
    const int w = c.w, h = c.h, qw = (w + 3) / 4, qh = (h + 3) / 4;
    FxSmall narrow;
    narrow.w = qw;
    narrow.h = qh;
    narrow.f = 4;
    narrow.c = 3;
    narrow.v.assign(static_cast<size_t>(qw) * qh * 3, 0.0f);
    par_rows(qh, [&](int j0, int j1) {
        for (int j = j0; j < j1; ++j)
            for (int i = 0; i < qw; ++i) {
                unsigned sum[3] = {0, 0, 0}, n = 0;
                for (int y = j * 4; y < std::min(h, j * 4 + 4); ++y) {
                    const uint8_t* p = c.out(i * 4, y);
                    for (int x = i * 4; x < std::min(w, i * 4 + 4); ++x, p += 3, ++n)
                        for (int k = 0; k < 3; ++k) sum[k] += p[k];
                }
                for (int k = 0; k < 3; ++k) narrow.v[(static_cast<size_t>(j) * qw + i) * 3 + k] = static_cast<float>(sum[k]) / static_cast<float>(n);
            }
    });
    // (the wide blur is done at half that size once more: it has no detail to lose, and it is a quarter of the work)
    FxSmall wide = fx_small(qw, qh, 2, 3, [&](int x, int y, float* o) {
        for (int k = 0; k < 3; ++k) o[k] = narrow.v[(static_cast<size_t>(y) * qw + x) * 3 + k];
    });
    fx_blur(narrow, std::max(1, (cw * 2 + 5) / 11), 3);
    fx_blur(wide, std::max(1, (cw * 4 + 5) / 11), 3);
    const FxUp mid(wide, qw, qh);
    std::vector<int> add(narrow.v.size()); // the light to add, in 1/256 of a level
    for (int y = 0; y < qh; ++y)
        for (int x = 0; x < qw; ++x) {
            float g[3];
            mid.sample3(x, y, g);
            const size_t at = (static_cast<size_t>(y) * qw + x) * 3;
            for (int k = 0; k < 3; ++k) add[at + k] = static_cast<int>(256.0f * 0.35f * (0.75f * narrow.v[at + k] + 0.65f * g[k]));
        }
    // back to full size, bilinear: every row of the small picture's two nearest first, then along it
    par_rows(h, [&](int y0, int y1) {
        std::vector<int> row(static_cast<size_t>(qw) * 3);
        for (int y = y0; y < y1; ++y) {
            const int vy = std::max(0, 2 * y - 3), ya = std::min(qh - 1, vy / 8), yb = std::min(qh - 1, ya + 1), ty = vy % 8;
            for (int i = 0; i < qw * 3; ++i)
                row[static_cast<size_t>(i)] = (add[static_cast<size_t>(ya) * qw * 3 + i] * (8 - ty) + add[static_cast<size_t>(yb) * qw * 3 + i] * ty) / 8;
            uint8_t* o = c.out(0, y);
            for (int x = 0; x < w; ++x, o += 3) {
                const int vx = std::max(0, 2 * x - 3), xa = std::min(qw - 1, vx / 8), xb = std::min(qw - 1, xa + 1), tx = vx % 8;
                for (int k = 0; k < 3; ++k) {
                    const int g = (row[static_cast<size_t>(xa) * 3 + k] * (8 - tx) + row[static_cast<size_t>(xb) * 3 + k] * tx + 1024) >> 11;
                    o[k] = static_cast<uint8_t>(std::min(255, o[k] + g));
                }
            }
        }
    });
}

void fx_ascii(const FxCtx& c, bool fine) {
    const int w = c.w, h = c.h;
    const int cw = c.braille ? (fine ? 4 : 6) : fine ? std::max(5, (w + 80) / 160) : std::max(6, (w + 49) / 98), ch = (cw * 164 + 50) / 100;
    const int cols = w / cw, rows = h / ch;
    for (int y = 0; y < h; ++y) std::fill_n(c.out(0, y), static_cast<size_t>(w) * 3, uint8_t{0});
    if (cols < 1 || rows < 1) return;
    const int left = (w - cols * cw) / 2, top = (h - rows * ch) / 2;

    static thread_local AsciiMemory mem;
    if (mem.cw != cw) { // the glyphs at the size of the cell: the stored bitmaps averaged over what every pixel covers
        mem.cw = cw;
        mem.atlas.assign(static_cast<size_t>(kAsciiGlyphCount) * cw * ch, 0);
        for (int g = 0; g < kAsciiGlyphCount; ++g)
            for (int py = 0; py < ch; ++py)
                for (int px = 0; px < cw; ++px) {
                    const float x0 = static_cast<float>(px) * kAsciiGlyphW / cw, x1 = static_cast<float>(px + 1) * kAsciiGlyphW / cw;
                    const float y0 = static_cast<float>(py) * kAsciiGlyphH / ch, y1 = static_cast<float>(py + 1) * kAsciiGlyphH / ch;
                    float acc = 0.0f, area = 0.0f;
                    for (int sy = static_cast<int>(y0); sy < std::min(kAsciiGlyphH, static_cast<int>(std::ceil(y1))); ++sy)
                        for (int sx = static_cast<int>(x0); sx < std::min(kAsciiGlyphW, static_cast<int>(std::ceil(x1))); ++sx) {
                            const float part = (std::min(x1, sx + 1.0f) - std::max(x0, static_cast<float>(sx))) *
                                (std::min(y1, sy + 1.0f) - std::max(y0, static_cast<float>(sy)));
                            const int b = kAsciiGlyphs[g][(sy * kAsciiGlyphW + sx) / 2];
                            acc += part * static_cast<float>((sx & 1) ? b & 15 : b >> 4);
                            area += part;
                        }
                    mem.atlas[(static_cast<size_t>(g) * ch + py) * cw + px] = static_cast<uint8_t>(acc / std::max(area, 1e-3f) * 17.0f + 0.5f);
                }
    }
    if (mem.cols != cols || mem.rows != rows) {
        mem.cols = cols;
        mem.rows = rows;
        mem.prev.assign(static_cast<size_t>(cols) * rows, 0);
    }
    uint8_t* const prev = mem.prev.data();
    const uint8_t* const atlas = mem.atlas.data();

    // the picture at the matching resolution, 3 x 4 samples a cell (each the mean of its pixels), made bold
    const int sw = cols * 3, sh = rows * 4;
    std::vector<float> img(static_cast<size_t>(sw) * sh * 3), soft(img.size());
    std::vector<int> xs(static_cast<size_t>(sw) + 1), ys(static_cast<size_t>(sh) + 1);
    for (int i = 0; i <= sw; ++i) xs[static_cast<size_t>(i)] = left + i * cols * cw / sw;
    for (int i = 0; i <= sh; ++i) ys[static_cast<size_t>(i)] = top + i * rows * ch / sh;
    par_rows(sh, [&](int j0, int j1) {
        for (int j = j0; j < j1; ++j)
            for (int i = 0; i < sw; ++i) {
                unsigned sum[3] = {0, 0, 0}, n = 0;
                for (int y = ys[j]; y < std::max(ys[j] + 1, ys[j + 1]); ++y) {
                    const uint8_t* p = c.at(xs[i], y);
                    for (int x = xs[i]; x < std::max(xs[i] + 1, xs[i + 1]); ++x, p += 3, ++n)
                        for (int k = 0; k < 3; ++k) sum[k] += p[k];
                }
                float v[3];
                for (int k = 0; k < 3; ++k) v[k] = static_cast<float>(sum[k]) / (255.0f * static_cast<float>(n));
                const float light = std::max({v[0], v[1], v[2]});
                const float lit = std::clamp((light - 0.10f) / 0.80f, 0.0f, 1.0f);
                const float scale = lit * lit * (3.0f - 2.0f * lit) / (light + 1e-4f);
                const float grey = (v[0] + v[1] + v[2]) * scale / 3.0f;
                float* o = &img[(static_cast<size_t>(j) * sw + i) * 3];
                for (int k = 0; k < 3; ++k) o[k] = grey + (v[k] * scale - grey) * 1.4f;
            }
    });
    // the edges lit up: each sample pushed away from the mean around it
    par_rows(sh, [&](int j0, int j1) {
        for (int j = j0; j < j1; ++j) {
            const float* up = &img[static_cast<size_t>(std::max(0, j - 1)) * sw * 3];
            const float* mid = &img[static_cast<size_t>(j) * sw * 3];
            const float* dn = &img[static_cast<size_t>(std::min(sh - 1, j + 1)) * sw * 3];
            for (int i = 0; i < sw; ++i) {
                const int l = std::max(0, i - 1) * 3, m = i * 3, r = std::min(sw - 1, i + 1) * 3;
                for (int k = 0; k < 3; ++k) {
                    const float around =
                        (4.0f * mid[m + k] + 2.0f * (mid[l + k] + mid[r + k] + up[m + k] + dn[m + k]) + up[l + k] + up[r + k] + dn[l + k] + dn[r + k]) *
                        0.0625f;
                    soft[(static_cast<size_t>(j) * sw + i) * 3 + k] = 0.80f * std::clamp(mid[m + k] + 1.4f * (mid[m + k] - around), 0.0f, 1.0f);
                }
            }
        }
    });

    constexpr float kHysteresis = 0.05f, kJitter = 0.8f, kInk = 0.42f, kVivid = 0.45f;
    static const std::array<float, 1025> tone_lut = [] { // m ^ 0.62
        std::array<float, 1025> t{};
        for (int i = 0; i <= 1024; ++i) t[static_cast<size_t>(i)] = std::pow(static_cast<float>(i) / 1024.0f, 0.62f);
        return t;
    }();
    static const std::array<float, 1025> split_lut = [] { // (p / m) ^ contrast: light and dark pushed apart inside the cell
        constexpr float kContrast = 2.4f;   // (inside the lambda: MSVC does not let a lambda without a capture read an outer constant here)
        std::array<float, 1025> t{};
        for (int i = 0; i <= 1024; ++i) t[static_cast<size_t>(i)] = std::pow(static_cast<float>(i) / 1024.0f, kContrast);
        return t;
    }();
    static const std::array<float, 1025> bright_lut = [] { // m ^ 0.72: the brightness of the character
        std::array<float, 1025> t{};
        for (int i = 0; i <= 1024; ++i) t[static_cast<size_t>(i)] = std::pow(static_cast<float>(i) / 1024.0f, 0.72f);
        return t;
    }();
    // (a cell row counts for 32, so that the cell rows are shared between the threads)
    par_rows(rows * 32, [&](int a0, int a1) {
        for (int cy = a0 / 32; cy < a1 / 32; ++cy)
            for (int cx = 0; cx < cols; ++cx) {
                float p[12], m = 0.0f, rgb[3] = {0, 0, 0};
                for (int j = 0; j < 4; ++j)
                    for (int i = 0; i < 3; ++i) {
                        const float* q = &soft[(static_cast<size_t>(cy * 4 + j) * sw + cx * 3 + i) * 3];
                        float lum = 0.30f * q[0] + 0.55f * q[1] + 0.15f * q[2];
                        lum += kVivid * (std::max({q[0], q[1], q[2]}) - lum);
                        lum = std::clamp(lum, 0.0f, 1.0f);
                        p[j * 3 + i] = lum;
                        m = std::max(m, lum);
                        for (int k = 0; k < 3; ++k) rgb[k] += q[k] * lum;
                    }
                const size_t cell = static_cast<size_t>(cy) * cols + cx;
                if (m < 0.018f) { // a dark cell stays empty
                    prev[cell] = 0;
                    continue;
                }
                const float tone = tone_lut[static_cast<size_t>(m * 1024.0f)];
                for (float& e : p) e = tone * split_lut[static_cast<size_t>(std::min(1.0f, e / m) * 1024.0f)];
                int best = 0;
                float bd = 1e9f, was = 1e9f;
                for (int g = 0; g < kAsciiGlyphCount; ++g) {
                    float e = 0.0f;
                    for (int d = 0; d < 12; ++d) {
                        const float z = p[d] - kAsciiShapes[g][d];
                        e += z * z;
                    }
                    // a fixed tie-break for the cell and the glyph: a flat area is not one character over and over
                    const uint32_t mix =
                        (static_cast<uint32_t>(cy) * 73856093U) ^ (static_cast<uint32_t>(cx) * 19349663U) ^ (static_cast<uint32_t>(g) * 83492791U);
                    e += kJitter * tone * static_cast<float>((mix ^ (mix >> 11)) & 1023U) / 1023.0f;
                    if (g == prev[cell]) was = e;
                    if (e < bd) {
                        bd = e;
                        best = g;
                    }
                }
                if (prev[cell] > 0 && was < bd + kHysteresis) best = prev[cell];
                if (best == 0 && m > 0.05f) best = kAsciiDot; // at least a dot
                prev[cell] = static_cast<uint8_t>(best);
                const float strongest = std::max({rgb[0], rgb[1], rgb[2], 1e-6f});
                const float v = std::min(1.0f, kInk + (1.11f - kInk) * bright_lut[static_cast<size_t>(m * 1024.0f)]);
                int fg[3];
                for (int k = 0; k < 3; ++k) fg[k] = std::clamp(static_cast<int>(255.0f * v * rgb[k] / strongest), 0, 255);
                const uint8_t* cov = &atlas[static_cast<size_t>(best) * cw * ch];
                for (int y = 0; y < ch; ++y) {
                    uint8_t* o = c.out(left + cx * cw, top + cy * ch + y);
                    for (int x = 0; x < cw; ++x, o += 3) {
                        const int a = cov[y * cw + x];
                        for (int k = 0; k < 3; ++k) o[k] = static_cast<uint8_t>(fg[k] * a / 255);
                    }
                }
            }
    });
    fx_ascii_bloom(c, cw);
}
