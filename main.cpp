// Simulasi Supir Angkot - prototipe 3D open world (render software 960x540, diperbesar 2x).
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <sstream>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#define class struct            // anggota Scene2D privat bawaan class; butuh framebuffer langsung
#include "graphics.h"
#undef class

std::stringstream debugLogStream;   // dipakai graphics.cpp
#include "render.h"
#include "aset.h"

#include "jakarta.h"
#include "ramai.h"

// ------------------------------------------------------------ kota dan permainan
struct Titik { float x, z; };
static unsigned benih = 12345;
static Titik tepiJalan() {                     // titik acak di pinggir jalan
    for (;;) {
        benih = acak(benih + 99991);
        float a = (benih % N) * BLOK + 5, b = ((benih >> 8) % N) * BLOK + 20;
        Titik t = (benih >> 20) & 1 ? Titik{a, b} : Titik{b, a};
        if (!nabrak(t.x, t.z)) return t;
    }
}
struct Main {
    float x = 8 * BLOK - 3, z = 7 * BLOK + 8, h = 0, v = 0;   // mulai di Jl. Thamrin menghadap Monas
    float lihat = 0, zum = 12;                        // putaran dan jarak kamera
    int uang = 0, isi = 0, antar = 0;
    Titik tunggu[6], tujuan[4]; float ongkos[4];
    const char *kabar = "CARI PENUMPANG, BERHENTI DI DEKATNYA";
    void mulai() { for (auto &t : tunggu) t = tepiJalan(); mulaiRamai(x, z); }
    void maju(float gas, float rem, float setir, float dt) {
        v += (gas * 14 - rem * 20 - v * .5f) * dt;
        if (v < -6) v = -6;
        h += setir * dt * 1.8f * (v / (fabsf(v) + 6));
        float nx = x + sinf(h) * v * dt, nz = z + cosf(h) * v * dt;
        if (nabrak(nx + sinf(h) * 2, nz + cosf(h) * 2) || nabrak(nx - sinf(h) * 2, nz - cosf(h) * 2)) { v = -v * .25f; kabar = "AWAS NABRAK!"; }
        else if (tabrakLalin(nx + sinf(h) * 2, nz + cosf(h) * 2, x + sinf(h) * 2, z + cosf(h) * 2) || tabrakLalin(nx - sinf(h) * 2, nz - cosf(h) * 2, x - sinf(h) * 2, z - cosf(h) * 2)) { v = -v * .25f; kabar = "HATI-HATI, KENA KENDARAAN!"; }
        else { x = nx; z = nz; }
        if (fabsf(v) > 1.5f) return;
        for (int i = 0; i < isi; i++)          // turunkan penumpang
            if (hypotf(tujuan[i].x - x, tujuan[i].z - z) < 7) {
                uang += (int)ongkos[i]; antar++; isi--;
                tujuan[i] = tujuan[isi]; ongkos[i] = ongkos[isi]; i--;
                kabar = "KIRI, BANG! ONGKOS DITERIMA";
            }
        for (auto &t : tunggu)                 // naikkan penumpang
            if (isi < 4 && hypotf(t.x - x, t.z - z) < 7) {
                tujuan[isi] = tepiJalan();
                ongkos[isi] = 3000 + 500 * (int)(hypotf(tujuan[isi].x - t.x, tujuan[isi].z - t.z) / 40);
                isi++; t = tepiJalan(); kabar = "PENUMPANG NAIK";
            }
    }
};

static void latar(float arah) {
    for (int y = 0; y < H; y++) {
        float t = y / UFUK;
        kotak(0, y, W, 1, y < UFUK ? rgb(104 + 88 * t, 146 + 54 * t, 196 + 12 * t) : rgb(104, 106, 92));
    }
    for (int x = 0; x < W; x++) {                // gunung di kejauhan
        float a = arah + atanf((x - W / 2) / FOKUS);
        float g1 = 34 + 14 * sinf(a * 3) + 8 * sinf(a * 7 + 1), g2 = 16 + 8 * sinf(a * 11) + 5 * sinf(a * 23 + 2);
        kotak(x, (int)(UFUK - g1), 1, (int)g1 + 1, rgb(138, 158, 178));
        kotak(x, (int)(UFUK - g2), 1, (int)g2 + 1, rgb(112, 132, 124));
    }
    for (int y = 0; y < (int)UFUK - 18; y++)        // awan tipis
        for (int x = 0; x < W; x++) {
            float a = arah + (x - W / 2) / FOKUS, t = derauHalus(a * 14, y * .09f) + derauHalus(a * 45 + 70, y * .25f) * .5f - .08f;
            if (t <= 0) continue;
            if (t > .55f) t = .55f;
            uint32_t c = layar[y * W + x]; int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
            layar[y * W + x] = rgb(r + (236 - r) * t, g + (234 - g) * t, b + (232 - b) * t);
        }
}

static void blokKota(int i, int j, const Main &g) {
    float x = i * BLOK + 20, z = j * BLOK + 20;
    float dx = x - kam.x, dz = z - kam.z;
    int t = jenis(i, j);
    if (hypotf(dx, dz) > (t >= MONAS || t == GEDUNG ? JAUH * 1.6f : JAUH) || dx * ks + dz * kc < -30) return;
    Pakai dasar_(POLOS);
    if (t == MONAS) {                            // taman Medan Merdeka
        Pakai rm_(RUMPUT);
        lantai(i * BLOK + (i == 7 ? 7 : 0), j * BLOK + (j == 8 ? 7 : 0), i * BLOK + (i == 7 ? 40 : 33), j * BLOK + (j == 8 ? 40 : 33), rgb(86, 116, 58));
        for (int k = 0; k < 5; k++) pohon(i * BLOK + (i == 7 ? 11 : 29), j * BLOK + 8 + k * 6, 2, false);
        return;
    }
    { Pakai ln_(t == TAMAN ? RUMPUT : BETON); lantai(x - 13, z - 13, x + 13, z + 13, t == TAMAN ? rgb(86, 112, 56) : rgb(142, 136, 124)); }
    if (t == KALI) {                             // air sampai ke jalan di kedua ujung, dengan pagar
        { Pakai ai_(AIR); lantai(x - 10, j * BLOK + 7, x + 10, j * BLOK + 33, rgb(96, 100, 74), .02f); }
        Bingkai f(x, z, 0);
        for (int s = -1; s <= 1; s += 2) f.kotak(s * 10.2f - .2f, s * 10.2f + .2f, 0, .8f, -12, 12, rgb(200, 196, 186));
        return;
    }
    bool dekatBlok = hypotf(x - g.x, z - g.z) < 75;
    if (dekatBlok) {                             // got di tepi jalan
        uint32_t got = rgb(52, 56, 52), bibir = rgb(166, 162, 150);
        Pakai bt_(BETON);
        for (int s = -1; s <= 1; s += 2) {
            lantai(x - 13, z + s * 12.45f - .3f, x + 13, z + s * 12.45f + .3f, got, .02f);
            lantai(x + s * 12.45f - .3f, z - 13, x + s * 12.45f + .3f, z + 13, got, .02f);
            lantai(x - 12, z + s * 12 - .15f, x + 12, z + s * 12 + .15f, bibir, .03f);
            lantai(x + s * 12 - .15f, z - 12, x + s * 12 + .15f, z + 12, bibir, .03f);
        }
    }
    if (t == ISTIQLAL) { istiqlal(x, z); return; }
    if (t == KATEDRAL) { katedral(x, z); return; }
    if (t == MUSEUM) { museum(x, z); return; }
    if (t == STADION) { stadion(x, z); return; }
    for (int k = 0; k < 4; k++) {
        float px = x + (k % 2 ? 5.5f : -5.5f), pz = z + (k / 2 ? 5.5f : -5.5f);
        unsigned r = acak(i * 31 + j * 57 + k * 13 + 3);
        float jarak = hypotf(px - g.x, pz - g.z);
        bool dekat = jarak < 75, baca = jarak < 55;
        if (t == TAMAN) {
            pohon(px, pz, r, dekat);
            if (dekat && (r >> 9) % 2) pohon(px + 3, pz - 2, r / 7, dekat);
        } else {
            // muka bangunan menghadap jalan terdekat
            bool sumbuX = (k == 1 || k == 2);
            float h = sumbuX ? (k % 2 ? 1.5707963f : -1.5707963f) : (k / 2 ? 0 : 3.1415927f);
            Bingkai f(px, pz, h);
            int gaya = t == RUMAH ? 0 : t == RUKO ? 1 : t == PASAR ? 1 + (k % 2) : (r >> 5) % 3;
            bool halang = false;                 // bangunan di antara kamera dan angkot tidak digambar
            for (float a = 0; a <= 1; a += .125f)
                if (fabsf(kam.x + (g.x - kam.x) * a - px) < 5 && fabsf(kam.z + (g.z - kam.z) * a - pz) < 5) halang = true;
            if (halang) continue;
            if (t == GEDUNG) gedung(f, r, dekat);
            else if (t == CAMPUR && k == 3 && (i + j) % 3 == 0) masjid(f, dekat, baca);
            else if (gaya == 0) rumah(f, r, dekat);
            else if (gaya == 1) ruko(f, r, dekat, baca);
            else warung(f, r, dekat, baca);
            if (dekat && (r >> 13) % 3 == 0) {
                V m = f.p(gaya == 1 ? -2.5f : 4.6f, 0, 5.7f);
                motor(m.x, m.z, h + 1.45f, CAT[(r >> 17) % 8]);
            }
        }
    }
}

static void gambar(const Main &g) {
    float arah = g.h + g.lihat;
    kc = cosf(arah); ks = sinf(arah);
    kam = {g.x - ks * g.zum, 1.0f + g.zum * .32f, g.z - kc * g.zum};
    UFUK = H * (.10f + .02f * g.zum);
    mulaiGambar();
    latar(arah);
    bahan = ASPAL;
    for (int i = 0; i <= N; i++) {             // jalan
        float p = i * BLOK;
        for (float s = -JALAN; s < BATAS; s += BLOK) {
            float e = s + BLOK < BATAS + JALAN ? s + BLOK : BATAS + JALAN;
            if (!dalamMonas(p, s + 20)) lantai(p - JALAN, s, p + JALAN, e, rgb(74, 73, 72));
            if (!dalamMonas(s + 20, p)) lantai(s, p - JALAN, e, p + JALAN, rgb(74, 73, 72));
        }
    }
    bahan = MARKA;
    for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) {   // marka dan tiang listrik
        float x = i * BLOK, z = j * BLOK;
        float d = hypotf(x + 10 - g.x, z + 10 - g.z);
        if (d > 110) continue;
        for (int m = 9; m < 32; m += 6) {
            if (i < N && !dalamMonas(x + 20, z)) lantai(x + m, z - .12f, x + m + 3, z + .12f, rgb(188, 186, 172), .015f);
            if (j < N && !dalamMonas(x, z + 20)) lantai(x - .12f, z + m, x + .12f, z + m + 3, rgb(188, 186, 172), .015f);
        }
        if (j < N && !dalamMonas(x, z + 20)) {
            Pakai pl_(POLOS);
            tiang(x + 7.6f, z + 9, 0, j < N - 1 ? 20 : 0, d < 70);
            tiang(x + 7.6f, z + 29, 0, j < N - 1 ? 20 : 0, d < 70);
        }
    }
    for (float s = 0; s < 8 * BLOK; s += BLOK)     // jalur TransJakarta Sudirman - Thamrin
        for (int a = -1; a <= 1; a += 2) { Pakai as_(ASPAL); lantai(HI_X + a * .3f, s + 8, HI_X + a * 2.4f, s + 32, rgb(108, 66, 60), .01f); }
    bahan = POLOS;
    for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) blokKota(i, j, g);
    monas();
    if (hypotf(HI_X - g.x, HI_Z - g.z) < JAUH) bundaranHI();
    int n = 0;
    for (auto &t : g.tunggu) {
        unsigned r = acak((unsigned)(t.x * 7 + t.z * 131));
        if (hypotf(t.x - g.x, t.z - g.z) < 90) orang(t.x, t.z, r, true);
        if (hypotf(t.x - g.x, t.z - g.z) < 120) {   // penanda kuning di atas calon penumpang
            Bingkai f(t.x, t.z, arah);
            segi3(f.p(-.35f, 3.1f, 0), f.p(.35f, 3.1f, 0), f.p(0, 2.5f, 0), rgb(255, 215, 20));
        }
        n++;
    }
    for (int i = 0; i < g.isi; i++) {            // penanda tujuan
        Bingkai f(g.tujuan[i].x, g.tujuan[i].z, arah);
        f.kotak(-.25f, .25f, 4, 12, -.25f, .25f, rgb(230, 40, 40));
        segi3(f.p(-.8f, 4, 0), f.p(.8f, 4, 0), f.p(0, 2.8f, 0), rgb(230, 40, 40));
    }
    gambarRamai(g.x, g.z);
    angkot(g.x, g.z, g.h, g.isi);
    warnaiPiksel();
    // HUD
    char b[80];
    auto redup = [](int x, int y, int w, int h) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w && i < W; i++) layar[j * W + i] = 0x80000000u | ((layar[j * W + i] >> 2) & 0x3F3F3F); };
    redup(0, 0, W, 82);
    snprintf(b, sizeof b, "UANG RP %d  PENUMPANG %d/4  DIANTAR %d", g.uang, g.isi, g.antar);
    teks(b, 15, 14, 3, rgb(255, 255, 255));
    teks(g.kabar, 15, 55, 3, rgb(255, 220, 60));
    const char *tempat = lokasi(g.x, g.z);
    redup(10, H - 62, (int)strlen(tempat) * 18 + 16, 32);
    teks(tempat, 20, H - 56, 3, rgb(255, 255, 255));
    teks("R2: GAS  L2: REM/MUNDUR  ANALOG KIRI: SETIR  ANALOG KANAN: KAMERA", 15, H - 20, 2, rgb(255, 255, 255));
    const int ms = 164, mx = W - ms - 10, my = 90;     // peta kecil
    kotak(mx, my, ms, ms, rgb(40, 45, 50));
    auto petak = [&](int i, int j, int w, int h, uint32_t c) { kotak(mx + 2 + i * 10, my + 2 + (N - j - h) * 10, w * 10, h * 10, c); };
    petak(11, 0, 1, N, rgb(60, 100, 130)); petak(7, 8, 2, 2, rgb(70, 130, 70));
    petak(9, 10, 1, 1, rgb(220, 220, 215)); petak(10, 10, 1, 1, rgb(170, 130, 110)); petak(7, 14, 1, 1, rgb(200, 190, 160)); petak(5, 2, 1, 1, rgb(190, 90, 90));
    auto titik = [&](float x, float z, int r, uint32_t w) { kotak(mx + 2 + (int)(x / BATAS * 160) - r / 2, my + 162 - (int)(z / BATAS * 160) - r / 2, r, r, w); };
    titik(8 * BLOK, 9 * BLOK, 6, rgb(255, 214, 60));
    for (auto &k : lalin) if (k.x > 0 && k.z > 0 && k.x < BATAS && k.z < BATAS) titik(k.x, k.z, 3, rgb(190, 200, 215));
    for (auto &t : g.tunggu) titik(t.x, t.z, 5, rgb(250, 200, 30));
    for (int i = 0; i < g.isi; i++) titik(g.tujuan[i].x, g.tujuan[i].z, 8, rgb(240, 50, 50));
    titik(g.x, g.z, 8, rgb(60, 255, 130));
}

int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    Scene2D *sc = new Scene2D(1920, 1080, 4);
    if (!sc->Init(0xC000000, 2)) for (;;) sceKernelUsleep(100000);
    int user = 0;
    sceUserServiceInitialize(NULL);
    sceUserServiceGetInitialUser(&user);
    scePadInit();
    int pad = scePadOpen(user, 0, 0, NULL);
    Main g; g.mulai();
    int frame = 0;
    uint64_t lama = sceKernelGetProcessTime();
    for (;;) {
        OrbisPadData d;
        float gas = 0, rem = 0, setir = 0;
        if (scePadReadState(pad, &d) == 0) {
            gas = d.analogButtons.r2 / 255.f;
            rem = d.analogButtons.l2 / 255.f;
            setir = (d.leftStick.x - 128) / 127.f;
            if (fabsf(setir) < .15f) setir = 0;
            float kx = (d.rightStick.x - 128) / 127.f;
            g.lihat = fabsf(kx) < .2f ? 0 : kx * 3.1415927f;   // tahan untuk melihat samping/depan
            float ky = (d.rightStick.y - 128) / 127.f;
            if (fabsf(ky) > .3f) g.zum += ky * .12f;           // dorong untuk mendekat
            g.zum = g.zum < 9 ? 9 : g.zum > 18 ? 18 : g.zum;
        }
        uint64_t kini = sceKernelGetProcessTime();
        float dt = (kini - lama) / 1e6f; lama = kini;
        if (dt > .1f) dt = .1f;
        gerakRamai(g.x, g.z, dt);
        g.maju(gas, rem, setir, dt);
        gambar(g);
        uint32_t *fb = (uint32_t *)sc->frameBuffers[sc->activeFrameBufferIdx];
        auto rata = [](uint32_t a, uint32_t b) { return (uint32_t)(((a & 0xFEFEFE) >> 1) + ((b & 0xFEFEFE) >> 1)) | 0x80000000u; };
        for (int y = 0; y < H; y++) {             // 2x dengan penghalusan supaya tidak kotak-kotak
            const uint32_t *a = layar + y * W, *b = y + 1 < H ? a + W : a;
            uint32_t *f0 = fb + y * 2 * 1920, *f1 = f0 + 1920;
            for (int x = 0; x < W; x++) {
                int x1 = x + 1 < W ? x + 1 : x;
                f0[2 * x] = a[x]; f0[2 * x + 1] = rata(a[x], a[x1]);
                f1[2 * x] = rata(a[x], b[x]); f1[2 * x + 1] = rata(rata(a[x], a[x1]), rata(b[x], b[x1]));
            }
        }
        sc->SubmitFlip(frame);
        sc->FrameWait(frame);
        sc->FrameBufferSwap();
        frame++;
    }
}
