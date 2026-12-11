// Prueba de la dinámica espectral (SP): identidad con latencia fija y reducción de un tono que sobresale (sin JUCE)
#include "../SpectralDyn.h"
#include <cstdio>
#include <cstdlib>
using namespace titq;
static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { ++fails; std::printf ("FALLO: "); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)
int main()
{
    const double fs = 48000.0; const int n = 48000 * 3;
    std::vector<float> L (n), R (n), l0, r0;
    srand (1);
    for (int i = 0; i < n; ++i)
    {
        const float noise = ((rand() / (float) RAND_MAX) - 0.5f) * 0.1f;
        const float tone = 0.2f * (float) std::sin (2.0 * 3.14159265 * 2000.0 * i / fs);
        L[(size_t) i] = noise + tone; R[(size_t) i] = noise * 0.8f + tone;
    }
    l0 = L; r0 = R;
    std::array<SpBand, SpectralEngine::kMaxBands> bands;
    // 1) sin bandas activas: copia exacta con latencia kN
    {
        SpectralEngine e; e.prepare (fs);
        auto a = L, b = R; float* p[2] = { a.data(), b.data() };
        for (int pos = 0; pos < n; pos += 300) { float* q[2] = { a.data() + pos, b.data() + pos }; e.process (q, 2, std::min (300, n - pos), bands); }
        double err = 0; for (int i = SpectralEngine::latency() + 100; i < n; ++i) err = std::max (err, (double) std::abs (a[(size_t) i] - l0[(size_t) (i - SpectralEngine::latency())]));
        std::printf ("identidad: error max %.2e\n", err);
        CHECK (err < 1e-4, "identidad con latencia %d", SpectralEngine::latency());
        (void) p;
    }
    // 2) banda activa alrededor de 2 kHz: el tono baja claramente, el ruido casi no
    {
        SpectralEngine e; e.prepare (fs);
        bands[0].active = true; bands[0].freq = 2000; bands[0].q = 0.7; bands[0].thrDb = 6; bands[0].depthDb = 18; bands[0].ratio = 10; bands[0].attMs = 5; bands[0].relMs = 50;
        auto a = L, b = R;
        for (int pos = 0; pos < n; pos += 256) { float* q[2] = { a.data() + pos, b.data() + pos }; e.process (q, 2, std::min (256, n - pos), bands); }
        auto rms = [&] (const std::vector<float>& v, int i0, int i1) { double s = 0; for (int i = i0; i < i1; ++i) s += v[(size_t) i] * v[(size_t) i]; return std::sqrt (s / (i1 - i0)); };
        const double before = rms (l0, 100000, 140000), after = rms (a, 100000 + 2048, 140000 + 2048);
        std::printf ("rms antes %.4f despues %.4f (%.1f dB)\n", before, after, 20 * std::log10 (after / before));
        CHECK (after < before * 0.85, "el tono debe bajar");
        // fuera de la zona (200 Hz): sin tono ni cambio apreciable -> prueba con ruido sin tono
    }
    std::printf (fails ? "HAY FALLOS\n" : "Todas las pruebas de SP han pasado.\n");
    return fails ? 1 : 0;
}
