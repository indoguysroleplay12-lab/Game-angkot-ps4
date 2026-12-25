// Mesin gambar software: poligon + z-buffer + kabut, plus bantuan bentuk dan tulisan 3D.
#pragma once

enum { W = 960, H = 540 };
static uint32_t layar[W * H];
static float kedalaman[W * H];                 // 1/z per piksel, makin besar makin dekat
static const float FOKUS = W * 420 / 640.f, JAUH = 165;
static float UFUK = H * .34f;                  // garis cakrawala, naik saat kamera mendekat

static uint32_t rgb(int r, int g, int b) { return 0x80000000u | r << 16 | g << 8 | b; }
static uint32_t gelap(uint32_t c, float k) {
    int r = ((c >> 16) & 255) * k, g = ((c >> 8) & 255) * k, b = (c & 255) * k;
    return rgb(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
static void kotak(int x, int y, int w, int h, uint32_t c) {
    for (int j = y < 0 ? 0 : y; j < y + h && j < H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < W; i++) layar[j * W + i] = c;
}
// huruf 5x7, tiap baris 5 bit
static const char *HURUF = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:-/+>!.,";
static const unsigned char BIT[][7] = {
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},
 {31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
 {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
 {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
 {0,4,0,0,4,0,0},{0,0,0,31,0,0,0},{1,1,2,4,8,16,16},{0,4,4,31,4,4,0},{8,4,2,1,2,4,8},{4,4,4,4,4,0,4},{0,0,0,0,0,0,4},{0,0,0,0,0,4,8}};
static void teks(const char *t, int x, int y, int k, uint32_t c) {
    for (; *t; t++, x += 6 * k) {
        const char *p = strchr(HURUF, *t);
        if (!p) continue;
        for (int r = 0; r < 7; r++) for (int b = 0; b < 5; b++)
            if (BIT[p - HURUF][r] & (16 >> b)) kotak(x + b * k, y + r * k, k, k, c);
    }
}

// ------------------------------------------------------------ 3D
// Dua tahap: poligon dicatat ke G-buffer (id + kedalaman), lalu tiap piksel diberi tekstur sekali saja.
struct V { float x, y, z; };
static V kam; static float kc = 1, ks = 0;     // posisi dan arah kamera
static const V SURYA = {.50f, .72f, -.48f};    // arah matahari sore

enum Bahan { POLOS, ASPAL, TEMBOK, GENTENG, BETON, RUMPUT, CAT_MOBIL, KACA_B, SENG, DAUN, AIR, KULIT_KAYU, MARKA };
static int bahan = POLOS;
struct Pakai { int lama; Pakai(int b) : lama(bahan) { bahan = b; } ~Pakai() { bahan = lama; } };

struct Muka { uint32_t warna; uint8_t bahan; float ax, az, kilau; bool datar; };
static const int MAKS_MUKA = 60000;
static Muka muka[MAKS_MUKA]; static int jmlMuka = 1;
static int idPiksel[W * H];

static unsigned char DERAU[256][256];
static void siapkanDerau() {
    static bool sudah = false; if (sudah) return; sudah = true;
    unsigned a = 2463534242u;
    static unsigned char kasar[32][32];
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { a ^= a << 13; a ^= a >> 17; a ^= a << 5; kasar[y][x] = a >> 24; }
    for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) {
        a ^= a << 13; a ^= a >> 17; a ^= a << 5;
        float fx = (x & 7) / 8.f, fy = (y & 7) / 8.f; int i = x >> 3, j = y >> 3;
        float n = (kasar[j][i] * (1 - fx) + kasar[j][(i + 1) & 31] * fx) * (1 - fy) + (kasar[(j + 1) & 31][i] * (1 - fx) + kasar[(j + 1) & 31][(i + 1) & 31] * fx) * fy;
        DERAU[y][x] = (unsigned char)(n * .65f + (a >> 24) * .35f);
    }
}
static inline float derau(float a, float b) { return DERAU[(int)(b + 4096) & 255][(int)(a + 4096) & 255] / 255.f - .5f; }
static inline float derauHalus(float a, float b) {     // versi terinterpolasi, untuk awan
    float ia = floorf(a), ib = floorf(b), fa = a - ia, fb = b - ib;
    return (derau(ia, ib) * (1 - fa) + derau(ia + 1, ib) * fa) * (1 - fb) + (derau(ia, ib + 1) * (1 - fa) + derau(ia + 1, ib + 1) * fa) * fb;
}
static inline float pecahan(float v) { return v - floorf(v); }

struct Layar2 { float sx[16], sy[16]; int m; float dzx, dzy, dz0; };
static bool proyeksi(const V *p, int n, Layar2 &L) {
    V c[10], o[16]; int m = 0;
    for (int i = 0; i < n; i++) {               // dunia -> ruang kamera
        float dx = p[i].x - kam.x, dz = p[i].z - kam.z;
        c[i] = {dx * kc - dz * ks, p[i].y - kam.y, dx * ks + dz * kc};
    }
    V nr = {0, 0, 0};                           // normal bidang (Newell)
    for (int i = 0; i < n; i++) {
        V a = c[i], b = c[(i + 1) % n];
        nr.x += (a.y - b.y) * (a.z + b.z); nr.y += (a.z - b.z) * (a.x + b.x); nr.z += (a.x - b.x) * (a.y + b.y);
    }
    float jarakBidang = nr.x * c[0].x + nr.y * c[0].y + nr.z * c[0].z;
    if (fabsf(jarakBidang) < 1e-6f) return false;
    for (int i = 0; i < n; i++) {               // potong di bidang dekat
        V a = c[i], b = c[(i + 1) % n];
        if (a.z >= .5f) o[m++] = a;
        if ((a.z >= .5f) != (b.z >= .5f)) { float t = (.5f - a.z) / (b.z - a.z); o[m++] = {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, .5f}; }
    }
    if (m < 3) return false;
    for (int i = 0; i < m; i++) { L.sx[i] = W / 2 + o[i].x / o[i].z * FOKUS; L.sy[i] = UFUK - o[i].y / o[i].z * FOKUS; }
    L.m = m;
    L.dzx = nr.x / FOKUS / jarakBidang; L.dzy = -nr.y / FOKUS / jarakBidang;
    L.dz0 = (nr.z - nr.x * (W / 2) / FOKUS + nr.y * UFUK / FOKUS) / jarakBidang;
    return true;
}
template <class F> static void raster(const Layar2 &L, F isi) {
    float atas = H, bawah = 0;
    for (int i = 0; i < L.m; i++) { if (L.sy[i] < atas) atas = L.sy[i]; if (L.sy[i] > bawah) bawah = L.sy[i]; }
    for (int y = atas < 0 ? 0 : (int)atas; y < H && y <= bawah; y++) {
        float l = 1e9f, r = -1e9f, fy = y + .5f;
        for (int i = 0; i < L.m; i++) {
            int j = (i + 1) % L.m;
            if ((L.sy[i] <= fy) == (L.sy[j] <= fy)) continue;
            float x = L.sx[i] + (fy - L.sy[i]) / (L.sy[j] - L.sy[i]) * (L.sx[j] - L.sx[i]);
            if (x < l) l = x;
            if (x > r) r = x;
        }
        if (l > r || r < 0 || l > W) continue;
        int a = l < 0 ? 0 : (int)(l + .5f), b = r > W ? W : (int)(r + .5f);
        float iz = L.dz0 + L.dzy * fy + L.dzx * (a + .5f);
        for (int x = a; x < b; x++, iz += L.dzx) isi(x, y, y * W + x, iz);
    }
}
// posisi dunia dari piksel
static inline V duniaDari(int x, int y, float z) {
    float cx = (x + .5f - W / 2) * z / FOKUS, cy = (UFUK - y - .5f) * z / FOKUS;
    return {kam.x + cx * kc + z * ks, kam.y + cy, kam.z - cx * ks + z * kc};
}

static void poligon(const V *p, int n, uint32_t warna) {
    Layar2 L;
    if (jmlMuka >= MAKS_MUKA || !proyeksi(p, n, L)) return;
    V nr = {0, 0, 0};
    for (int i = 0; i < n; i++) {
        V a = p[i], b = p[(i + 1) % n];
        nr.x += (a.y - b.y) * (a.z + b.z); nr.y += (a.z - b.z) * (a.x + b.x); nr.z += (a.x - b.x) * (a.y + b.y);
    }
    float pj = sqrtf(nr.x * nr.x + nr.y * nr.y + nr.z * nr.z);
    if (pj < 1e-6f) return;
    V v = {kam.x - p[0].x, kam.y - p[0].y, kam.z - p[0].z};
    if (nr.x * v.x + nr.y * v.y + nr.z * v.z < 0) pj = -pj;           // hadapkan normal ke kamera
    nr = {nr.x / pj, nr.y / pj, nr.z / pj};
    float matahari = nr.x * SURYA.x + nr.y * SURYA.y + nr.z * SURYA.z;
    float terang = .56f + .50f * (matahari > 0 ? matahari : 0) + .07f * nr.y;
    float kilau = 0;
    if (bahan == CAT_MOBIL || bahan == KACA_B) {
        float pv = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        V h = {SURYA.x + v.x / pv, SURYA.y + v.y / pv, SURYA.z + v.z / pv};
        float t = (nr.x * h.x + nr.y * h.y + nr.z * h.z) / sqrtf(h.x * h.x + h.y * h.y + h.z * h.z);
        if (t > 0) { t *= t; t *= t; t *= t; kilau = t * t * 90; }
    }
    int id = jmlMuka++;
    bool datar = fabsf(nr.y) > .93f;
    muka[id] = {bahan == MARKA ? warna : gelap(warna, terang), (uint8_t)bahan, nr.z, -nr.x, kilau, datar};
    if (bahan == DAUN) {                          // daun: berlubang-lubang
        float ax = muka[id].ax, az = muka[id].az;
        raster(L, [&](int x, int y, int k, float iz) {
            if (iz < kedalaman[k]) return;
            V d = duniaDari(x, y, 1 / iz);
            float a = datar ? d.x : d.x * ax + d.z * az, b = datar ? d.z : d.y;
            if (derau(a * 17 + id * 37, b * 17) < -.02f) return;
            kedalaman[k] = iz; idPiksel[k] = id;
        });
    } else raster(L, [&](int, int, int k, float iz) { if (iz >= kedalaman[k]) { kedalaman[k] = iz; idPiksel[k] = id; } });
}

// ------------------------------------------------------------ bayangan (diterapkan setelah semua benda)
struct Bayang { V p[10]; int n; };
static Bayang bayang[2500]; static int jmlBayang = 0;
static uint8_t teduh[W * H];
static void jatuhkanBayangan(const V *alas, int n, float tinggi, float y = .045f) {
    if (jmlBayang >= 2500 || n > 4) return;
    if (tinggi > 13) tinggi = 13;
    V t[8]; int m = 0;
    for (int i = 0; i < n; i++) { t[m++] = {alas[i].x, y, alas[i].z}; t[m++] = {alas[i].x - SURYA.x / SURYA.y * tinggi, y, alas[i].z - SURYA.z / SURYA.y * tinggi}; }
    int awal = 0;                                 // cembung pembungkus
    for (int i = 1; i < m; i++) if (t[i].x < t[awal].x || (t[i].x == t[awal].x && t[i].z < t[awal].z)) awal = i;
    Bayang &b = bayang[jmlBayang]; b.n = 0;
    int kini = awal;
    do {
        b.p[b.n++] = t[kini];
        int lanjut = (kini + 1) % m;
        for (int i = 0; i < m; i++) {
            float c = (t[lanjut].x - t[kini].x) * (t[i].z - t[kini].z) - (t[lanjut].z - t[kini].z) * (t[i].x - t[kini].x);
            if (c < 0) lanjut = i;
        }
        kini = lanjut;
    } while (kini != awal && b.n < 8);
    jmlBayang++;
}

static void mulaiGambar() {
    siapkanDerau();
    memset(kedalaman, 0, sizeof kedalaman);
    memset(idPiksel, 0, sizeof idPiksel);
    memset(teduh, 0, sizeof teduh);
    jmlMuka = 1; jmlBayang = 0; bahan = POLOS;
}

// tahap kedua: tekstur, bayangan, kabut. Langit (id 0) dibiarkan.
static void warnaiPiksel() {
    for (int i = 0; i < jmlBayang; i++) {
        Layar2 L;
        if (proyeksi(bayang[i].p, bayang[i].n, L))
            raster(L, [&](int, int, int k, float iz) { if (iz >= kedalaman[k] * .9995f) teduh[k] = 1; });
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int k = y * W + x, id = idPiksel[k];
        if (!id) continue;
        // tekstur dihitung tiap dua piksel pada bidang yang sama: tepi tetap tajam, beban hampir separuh
        if ((x & 1) && idPiksel[k - 1] == id && teduh[k - 1] == teduh[k]) { layar[k] = layar[k - 1]; continue; }
        const Muka &m = muka[id];
        float z = 1 / kedalaman[k];
        V d = duniaDari(x, y, z);
        float a = m.datar ? d.x : d.x * m.ax + d.z * m.az, b = m.datar ? d.z : d.y;
        float r = (m.warna >> 16) & 255, g = (m.warna >> 8) & 255, bl = m.warna & 255, f = 1, tambah = 0;
        float halus = z < 45 ? 1 - z / 45 : 0;         // detail halus memudar di kejauhan
        switch (m.bahan) {
        case ASPAL: f = 1 + derau(a * 40, b * 40) * .30f * halus + derau(a * 2.3f, b * 2.3f) * .16f + derau(a * .7f + 90, b * .35f) * .10f; break;
        case TEMBOK:
            f = 1 + derau(a * 3, b * 3) * .13f + derau(a * 26, b * 26) * .07f * halus + derau(a * 14, b * 1.3f) * .09f;
            if (!m.datar && d.y < 1.1f) f *= .72f + .25f * d.y + derau(a * 9, b * 9) * .15f;     // noda cipratan
            break;
        case GENTENG: {
            float baris = d.y * 5.2f, kolom = (d.x + d.z) * 4.3f + ((int)floorf(baris) & 1) * .5f;
            f = .80f + pecahan(baris) * .34f + derau(floorf(kolom) * 7.3f, floorf(baris) * 9.1f) * .30f + derau(a * 2, d.y * 4) * .18f;
            if (pecahan(kolom) < .14f) f *= .76f;
            break; }
        case BETON:
            f = 1 + derau(a * 20, b * 20) * .14f * halus + derau(a * 2.5f, b * 2.5f) * .14f;
            if (z < 40 && (pecahan(a * 1.6f) < .045f || pecahan(b * 1.6f) < .045f)) f *= .74f;
            break;
        case RUMPUT: f = 1 + derau(a * 22, b * 22) * .55f * halus + derau(a * 3, b * 3) * .26f; break;
        case CAT_MOBIL: {
            float t = (d.y - 1.2f) * .11f;
            f = 1 + t + derau(a * 3, b * 3) * .04f;
            tambah = m.kilau + (d.y > 1.45f ? (d.y - 1.45f) * 14 : 0);
            if (!m.datar && d.y < .95f) { float kotor = (.95f - d.y) * (.55f + derau(a * 11, b * 11)); if (kotor > 0) { if (kotor > .6f) kotor = .6f; r += (118 - r) * kotor; g += (100 - g) * kotor; bl += (78 - bl) * kotor; } }
            break; }
        case KACA_B: {
            float pantul = .10f + (d.y > 1.9f ? .14f : 0) + derau((a - d.y * .8f) * 2.2f, 7) * .24f;
            if (pantul > 0) { if (pantul > .55f) pantul = .55f; r += (178 - r) * pantul; g += (200 - g) * pantul; bl += (218 - bl) * pantul; }
            tambah = m.kilau;
            break; }
        case SENG: {
            f = 1 + (pecahan((d.x + d.z) * 5) < .5f ? .12f : -.14f) * (z < 60 ? 1 : 0);
            float karat = derau(a * 2.2f + 31, b * 2.2f);
            if (karat > .08f) { float t = (karat - .08f) * 2.4f; if (t > .8f) t = .8f; r += (128 - r) * t; g += (76 - g) * t; bl += (48 - bl) * t; }
            break; }
        case DAUN: f = 1 + derau(a * 9, b * 9) * .75f + derau(a * 2, b * 2) * .35f; break;
        case KULIT_KAYU: f = 1 + derau(a * 30, b * 4) * .45f; break;
        case AIR: f = 1 + derau(d.x * 1.2f, d.z * 5) * .22f; break;
        case MARKA: f = .92f + derau(a * 16, b * 16) * .30f; break;
        default: f = 1 + derau(a * 8, b * 8) * .05f; break;
        }
        r = r * f + tambah; g = g * f + tambah; bl = bl * f + tambah;
        if (teduh[k]) { r *= .56f; g *= .59f; bl *= .68f; }
        float t = (z - 45) / (JAUH * 1.25f - 45);              // kabut asap kota
        if (t > 0) { if (t > .85f) t = .85f; r += (188 - r) * t; g += (195 - g) * t; bl += (200 - bl) * t; }
        layar[k] = rgb(r > 255 ? 255 : r < 0 ? 0 : r, g > 255 ? 255 : g < 0 ? 0 : g, bl > 255 ? 255 : bl < 0 ? 0 : bl);
    }
}
static void segi4(V a, V b, V c, V d, uint32_t w) { V p[4] = {a, b, c, d}; poligon(p, 4, w); }
static void segi3(V a, V b, V c, uint32_t w) { V p[3] = {a, b, c}; poligon(p, 3, w); }
static void lantai(float x0, float z0, float x1, float z1, uint32_t w, float y = 0) {
    segi4({x0, y, z0}, {x1, y, z0}, {x1, y, z1}, {x0, y, z1}, w);
}

// prisma/kerucut tegak bersisi n
static void tabung(float x, float z, float r0, float r1, float y0, float y1, uint32_t col, int n = 8) {
    for (int i = 0; i < n; i++) {
        float a = i * 6.2831853f / n, b = (i + 1) * 6.2831853f / n;
        segi4({x + cosf(a) * r0, y0, z + sinf(a) * r0}, {x + cosf(b) * r0, y0, z + sinf(b) * r0},
              {x + cosf(b) * r1, y1, z + sinf(b) * r1}, {x + cosf(a) * r1, y1, z + sinf(a) * r1}, col);
    }
}

// Bingkai lokal: u = kanan, y = atas, w = depan. h = arah hadap.
struct Bingkai {
    float x, z, c, s;
    Bingkai(float x_, float z_, float h) : x(x_), z(z_), c(cosf(h)), s(sinf(h)) {}
    V p(float u, float y, float w) const { return {x + u * c + w * s, y, z - u * s + w * c}; }
    // kecerahan sisi menurut arah matahari
    float terang(float nu, float nw) const { float nx = nu * c + nw * s, nz = -nu * s + nw * c; (void)nx; (void)nz; return 1; }
    void kotak(float u0, float u1, float y0, float y1, float w0, float w1, uint32_t col) const {
        segi4(p(u0, y0, w1), p(u1, y0, w1), p(u1, y1, w1), p(u0, y1, w1), gelap(col, terang(0, 1)));
        segi4(p(u0, y0, w0), p(u1, y0, w0), p(u1, y1, w0), p(u0, y1, w0), gelap(col, terang(0, -1)));
        segi4(p(u0, y0, w0), p(u0, y0, w1), p(u0, y1, w1), p(u0, y1, w0), gelap(col, terang(-1, 0)));
        segi4(p(u1, y0, w0), p(u1, y0, w1), p(u1, y1, w1), p(u1, y1, w0), gelap(col, terang(1, 0)));
        if (kam.y > y1) segi4(p(u0, y1, w0), p(u1, y1, w0), p(u1, y1, w1), p(u0, y1, w1), col);
    }
    void bayangan(float u0, float u1, float w0, float w1, float tinggi) const {
        V a[4] = {p(u0, 0, w0), p(u1, 0, w0), p(u1, 0, w1), p(u0, 0, w1)};
        jatuhkanBayangan(a, 4, tinggi);
    }
    // panel tipis di dinding depan (hadap +w)
    void depan(float u0, float u1, float y0, float y1, float w, uint32_t col) const {
        segi4(p(u0, y0, w), p(u1, y0, w), p(u1, y1, w), p(u0, y1, w), col);
    }
    // panel di sisi (bidang u tetap)
    void sisi(float u, float y0, float y1, float w0, float w1, uint32_t col) const {
        segi4(p(u, y0, w0), p(u, y0, w1), p(u, y1, w1), p(u, y1, w0), col);
    }
};

// Tulisan menempel di bidang: titik tengah (u,y,w), arah baca (du,dw), tinggi huruf.
static void tulis(const Bingkai &f, const char *t, float u, float y, float w, float du, float dw, float tinggi, float lebarMaks, uint32_t col) {
    Pakai huruf_(POLOS);
    float panjang = strlen(t) * 6 - 1, k = tinggi / 7;
    float kx = k;
    if (panjang * kx > lebarMaks) kx = lebarMaks / panjang;
    u -= du * panjang * kx / 2; w -= dw * panjang * kx / 2; y += tinggi / 2;
    for (int n = 0; t[n]; n++) {
        const char *p = strchr(HURUF, t[n]);
        if (!p) continue;
        for (int r = 0; r < 7; r++) for (int b = 0; b < 5; b++) {
            if (!(BIT[p - HURUF][r] & (16 >> b))) continue;
            int e = b;
            while (e < 4 && (BIT[p - HURUF][r] & (16 >> (e + 1)))) e++;
            float a0 = (n * 6 + b - .1f) * kx, a1 = (n * 6 + e + 1.1f) * kx, y1 = y - r * k, y0 = y1 - 1.15f * k;
            segi4(f.p(u + du * a0, y0, w + dw * a0), f.p(u + du * a1, y0, w + dw * a1),
                  f.p(u + du * a1, y1, w + dw * a1), f.p(u + du * a0, y1, w + dw * a0), col);
            b = e;
        }
    }
}
