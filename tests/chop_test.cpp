#include "../Source/dsp/IrkEngine.h"
#include <cstdio>
#include <cmath>
using namespace irk;
static double f0 (const Buf& b, size_t a, size_t n, double sr)
{   // zero-crossing estimate on the left channel
    int z = 0; for (size_t i = a + 1; i < a + n && i < b.size(); ++i) if (b.l[i - 1] < 0 && b.l[i] >= 0) ++z;
    return z / ((double) n / sr);
}
int main()
{
    const double sr = 44100;
    Buf take; take.resize ((size_t) (0.6 * sr));
    for (size_t i = 0; i < take.size(); ++i) { const double t = i / sr; const float e = (float) std::min (1.0, t * 40) * (float) std::min (1.0, (0.6 - t) * 40); take.l[i] = take.r[i] = 0.5f * e * (float) std::sin (2 * M_PI * 220 * t); }
    int fails = 0;
    for (int dir = 0; dir < 2; ++dir)
    {
        Params p; p.type = Type::ChopRise; p.bpm = 120; p.lengthBeats = 8; p.chopN = 8; p.chopSemis = dir ? -12.f : 12.f; p.chopShrink = 0.5f; p.reverbLevel = 0.f; p.fadeIn = 0.f;
        Buf o = render (take, 0, take.size(), p, sr);
        printf ("dir %d: len %.2fs (expect 4.00)\n", dir, o.size() / sr);
        // find hits by energy gaps
        std::vector<std::pair<size_t, size_t>> hits; bool on = false; size_t st = 0;
        for (size_t i = 0; i < o.size(); ++i) { const bool a = std::fabs (o.l[i]) > 0.02f; if (a && ! on) { on = true; st = i; } if (! a && on) { size_t j = i; bool gap = true; for (size_t k = i; k < std::min (o.size(), i + 200); ++k) if (std::fabs (o.l[k]) > 0.02f) { gap = false; break; } if (gap) { on = false; hits.push_back ({ st, i }); } (void) j; } }
        if (on) hits.push_back ({ st, o.size() });
        printf ("  hits=%zu\n", hits.size());
        double prevF = 0, prevLen = 1e9; int up = 0, shorter = 0;
        for (size_t h = 0; h < hits.size(); ++h)
        {
            const double f = f0 (o, hits[h].first, std::min<size_t> (hits[h].second - hits[h].first, 3000), sr);
            const double len = (double) (hits[h].second - hits[h].first) / sr;
            printf ("   hit %zu start %.2f len %.3f f0 %.0f\n", h, hits[h].first / sr, len, f);
            if (h) { if (dir == 0 ? f > prevF : f < prevF) ++up; if (len < prevLen) ++shorter; }
            prevF = f; prevLen = len;
        }
        if (hits.size() < 6 || up < (int) hits.size() - 2 || shorter < (int) hits.size() - 3) { printf ("  FAIL\n"); ++fails; }
    }
    // glide + scale + reverse must not crash and must keep length
    Params p; p.type = Type::ChopRise; p.bpm = 130; p.lengthBeats = 4; p.chopN = 20; p.chopGlide = 1.f; p.chopScale = 1; p.reverse = true; p.reverbLevel = .3f; p.chopSemis = 24.f; p.chopShrink = 1.f;
    Buf o = render (take, 0, take.size(), p, sr);
    printf ("combo len %.3f (expect %.3f) peak %.2f\n", o.size() / sr, 4 * 60.0 / 130, detail::peakOf (o));
    if (std::fabs (o.size() / sr - 4 * 60.0 / 130) > 0.01) ++fails;
    // juego: different seeds must give different patterns, same seed identical, length always exact
    {
        Params q; q.type = Type::ChopRise; q.bpm = 120; q.lengthBeats = 8; q.chopN = 14; q.chopSemis = 12.f; q.chopJitter = .6f; q.chopChaos = .6f; q.chopRatchet = .6f; q.chopRests = .5f; q.chopSliceVar = .7f; q.chopZig = .5f; q.reverbLevel = 0.f;
        q.seqSeed = 3; Buf a = render (take, 0, take.size(), q, sr);
        q.seqSeed = 3; Buf a2 = render (take, 0, take.size(), q, sr);
        q.seqSeed = 9; Buf b = render (take, 0, take.size(), q, sr);
        double d = 0, d2 = 0; for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) { d += std::fabs (a.l[i] - b.l[i]); d2 += std::fabs (a.l[i] - a2.l[i]); }
        printf ("juego: len %.3f diff(seed3,seed9)=%.1f diff(same)=%.1f peak %.2f\n", a.size() / sr, d, d2, detail::peakOf (a));
        if (d < 50 || d2 > 1e-3 || std::fabs (a.size() / sr - 4.0) > 0.01 || detail::peakOf (a) > 4.f) ++fails;
    }
    puts (fails ? "FAILED" : "CHOP OK");
    return fails;
}
