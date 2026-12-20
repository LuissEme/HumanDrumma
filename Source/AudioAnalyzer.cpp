#include "AudioAnalyzer.h"
#include "DrumTypes.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>

namespace hd
{
namespace
{
    constexpr int kFftOrder = 10;
    constexpr int kFftSize  = 1 << kFftOrder;
    constexpr int kHop      = 256;

    double wrapToHalf (double t, double period)
    {
        double d = std::fmod (t, period);
        if (d < 0.0) d += period;
        if (d > period * 0.5) d -= period;
        return d;
    }

    // Fase (s) en [0, Pb) donde mejor encajan los golpes con una cuadricula de periodo Pb
    double findPhase (const std::vector<Onset>& on, double Pb)
    {
        const int nPh = 96;
        const double sigma = juce::jmax (0.010, 0.035 * Pb);
        double best = -1.0, bestPhi = 0.0;

        for (int i = 0; i < nPh; ++i)
        {
            const double phi = Pb * i / nPh;
            double score = 0.0;
            for (const auto& o : on)
            {
                const double d = wrapToHalf (o.time - phi, Pb);
                score += (double) o.strength * std::exp (-0.5 * (d / sigma) * (d / sigma));
            }
            if (score > best) { best = score; bestPhi = phi; }
        }

        double num = 0.0, den = 0.0;   // refinado: media ponderada del desfase
        for (const auto& o : on)
        {
            const double d = wrapToHalf (o.time - bestPhi, Pb);
            if (std::abs (d) < 0.12 * Pb) { num += (double) o.strength * d; den += (double) o.strength; }
        }
        if (den > 0.0) bestPhi += num / den;

        bestPhi = std::fmod (bestPhi, Pb);
        if (bestPhi < 0.0) bestPhi += Pb;
        return bestPhi;
    }

    // Heuristica para el modo Automatico
    int chooseStyle (const AnalysisResult& r)
    {
        const double bpm = r.quarterBpm;
        const bool dense = r.onsetsPerBeat >= 2.5f;

        if (r.sigDen == 8)
            return StyleBallad;

        if (r.tripletFeel && r.suggestedSwing > 0.6f)
            return (bpm >= 105.0 && r.onsetsPerBeat >= 1.4f) ? StyleJazz : StyleBallad;

        if (r.onsetsPerBeat < 1.3f && bpm < 100.0)                                   return StyleBallad;
        if (r.centroidNorm > 0.16f && bpm >= 140.0 && dense)                         return StyleMetal;
        if (r.beatShare > 0.62f && r.lowShare > 0.5f && bpm >= 112.0 && bpm <= 142.0
            && r.syncShare < 0.15f)                                                  return StyleElectronic;
        if (r.syncShare > 0.30f && bpm >= 82.0 && bpm <= 125.0)                      return StyleFunk;
        if (bpm >= 68.0 && bpm <= 98.0 && r.lowShare > 0.45f)                        return StyleHipHop;
        if (r.eighthShare > 0.30f && r.syncShare > 0.18f && bpm >= 90.0 && bpm <= 135.0
            && r.lowShare < 0.40f)                                                   return StyleLatin;
        if (bpm >= 122.0)                                                            return r.centroidNorm > 0.10f ? StyleRock : StyleIndie;
        if (bpm >= 100.0 && r.centroidNorm < 0.06f)                                  return StyleIndie;
        return StylePop;
    }
}

//==============================================================================
bool AudioAnalyzer::analyseFile (const juce::File& file, AnalysisResult& out,
                                 const std::function<bool()>& shouldCancel, juce::String& error)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr)
    {
        error = juce::String::fromUTF8 ("No se pudo leer el archivo (usa .wav o .mp3)");
        return false;
    }

    const double sr = reader->sampleRate;
    const juce::int64 total = reader->lengthInSamples;
    if (sr < 8000.0 || total < (juce::int64) (sr * 2.0))
    {
        error = juce::String::fromUTF8 ("Audio demasiado corto (m\xc3\xadnimo 2 s)");
        return false;
    }

    const juce::int64 maxSamples = juce::jmin (total, (juce::int64) (sr * 600.0));
    const int numCh = juce::jmax (1, (int) reader->numChannels);
    const int decim = juce::jmax (1, (int) std::floor (sr / 22050.0));
    const double dsr = sr / decim;

    // ---- decodificar a mono, diezmado
    std::vector<float> mono;
    mono.reserve ((size_t) (maxSamples / decim) + 16);
    {
        juce::AudioBuffer<float> buf (numCh, 32768);
        float acc = 0.f;
        int accN = 0;
        for (juce::int64 pos = 0; pos < maxSamples;)
        {
            if (shouldCancel()) return false;
            const int n = (int) juce::jmin<juce::int64> (32768, maxSamples - pos);
            buf.clear();
            reader->read (&buf, 0, n, pos, true, true);
            for (int i = 0; i < n; ++i)
            {
                float s = 0.f;
                for (int c = 0; c < numCh; ++c) s += buf.getSample (c, i);
                acc += s / (float) numCh;
                if (++accN == decim) { mono.push_back (acc / (float) decim); acc = 0.f; accN = 0; }
            }
            pos += n;
        }
    }

    // ---- forma de onda para la UI
    const int nPeaks = 1600;
    out.peaks.assign ((size_t) nPeaks, 0.f);
    {
        float mx = 1.0e-6f;
        for (size_t i = 0; i < mono.size(); ++i)
        {
            const size_t idx = juce::jmin ((size_t) nPeaks - 1, i * (size_t) nPeaks / mono.size());
            out.peaks[idx] = std::max (out.peaks[idx], std::abs (mono[i]));
        }
        for (auto v : out.peaks) mx = std::max (mx, v);
        for (auto& v : out.peaks) v /= mx;
    }

    // ---- STFT + flujo espectral
    const int numFrames = mono.size() >= (size_t) kFftSize ? (int) ((mono.size() - (size_t) kFftSize) / (size_t) kHop) + 1 : 0;
    if (numFrames < 128)
    {
        error = juce::String::fromUTF8 ("Audio demasiado corto para analizar");
        return false;
    }

    juce::dsp::FFT fft (kFftOrder);
    std::vector<float> window ((size_t) kFftSize);
    for (int i = 0; i < kFftSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (kFftSize - 1));

    std::vector<float> fftData ((size_t) kFftSize * 2, 0.f);
    std::vector<float> prev ((size_t) kFftSize / 2 + 1, 0.f);
    std::vector<float> flux ((size_t) numFrames, 0.f), fluxLow ((size_t) numFrames, 0.f);

    const double binHz = dsr / kFftSize;
    const int lowMax = juce::jmax (2, (int) (200.0 / binHz));
    double cNum = 0.0, cDen = 0.0;

    for (int f = 0; f < numFrames; ++f)
    {
        if ((f & 255) == 0 && shouldCancel()) return false;

        const float* src = mono.data() + (size_t) f * (size_t) kHop;
        for (int i = 0; i < kFftSize; ++i)
            fftData[(size_t) i] = src[i] * window[(size_t) i];
        std::fill (fftData.begin() + kFftSize, fftData.end(), 0.f);

        fft.performFrequencyOnlyForwardTransform (fftData.data(), true);

        float fl = 0.f, fll = 0.f;
        double fnum = 0.0, fden = 0.0;
        for (int k = 1; k <= kFftSize / 2; ++k)
        {
            const float m = fftData[(size_t) k];
            const float v = std::log1p (m * 10.0f);
            const float d = v - prev[(size_t) k];
            if (d > 0.f) { fl += d; if (k <= lowMax) fll += d; }
            prev[(size_t) k] = v;
            fnum += (double) k * binHz * (double) m;
            fden += (double) m;
        }
        flux[(size_t) f] = fl;
        fluxLow[(size_t) f] = fll;
        cNum += fnum;
        cDen += fden;
    }

    // ---- envolvente de onsets normalizada
    const double rate = dsr / kHop;
    std::vector<float> env ((size_t) numFrames, 0.f);
    {
        const int hw = juce::jmax (2, (int) (rate * 0.35));
        std::vector<double> cs ((size_t) numFrames + 1, 0.0);
        for (int i = 0; i < numFrames; ++i) cs[(size_t) i + 1] = cs[(size_t) i] + (double) flux[(size_t) i];

        for (int i = 0; i < numFrames; ++i)
        {
            const int lo = juce::jmax (0, i - hw), hi = juce::jmin (numFrames - 1, i + hw);
            const double mean = (cs[(size_t) hi + 1] - cs[(size_t) lo]) / (double) (hi - lo + 1);
            env[(size_t) i] = (float) juce::jmax (0.0, (double) flux[(size_t) i] - mean);
        }

        std::vector<float> tmp (env);
        const size_t k = (size_t) ((double) tmp.size() * 0.99);
        std::nth_element (tmp.begin(), tmp.begin() + (std::ptrdiff_t) k, tmp.end());
        const float ref = tmp[k];
        if (ref < 1.0e-5f)
        {
            error = juce::String::fromUTF8 ("No se detectaron golpes en el audio");
            return false;
        }
        for (auto& v : env) v /= ref;
    }

    // ---- picos = onsets
    auto frameTime = [&] (double f) { return (f * kHop + kFftSize * 0.5 - kHop * 0.5) / dsr; };

    std::vector<Onset> onsets;
    int lastF = -100;
    for (int f = 2; f < numFrames - 2; ++f)
    {
        const float v = env[(size_t) f];
        if (v < 0.12f) continue;
        if (! (v >= env[(size_t) f - 1] && v > env[(size_t) f + 1] && v >= env[(size_t) f - 2] && v >= env[(size_t) f + 2]))
            continue;

        Onset o;
        o.time = frameTime ((double) f);
        o.strength = juce::jmin (1.0f, v);
        float tot = 0.f, lw = 0.f;
        for (int j = f - 1; j <= f + 1; ++j) { tot += flux[(size_t) j]; lw += fluxLow[(size_t) j]; }
        o.low = tot > 1.0e-6f ? juce::jlimit (0.f, 1.f, lw / tot) : 0.f;

        if (f - lastF < 4 && ! onsets.empty())
        {
            if (o.strength > onsets.back().strength) { onsets.back() = o; lastF = f; }
            continue;
        }
        onsets.push_back (o);
        lastF = f;
    }

    if (onsets.size() < 8)
    {
        error = juce::String::fromUTF8 ("Muy pocos golpes detectados para estimar el ritmo");
        return false;
    }

    // ---- tempo: autocorrelacion mejorada + prior, luego refinado con peine
    const int lagMin     = juce::jmax (2, (int) std::floor (rate * 60.0 / 230.0));
    const int lagMaxBeat = (int) std::ceil (rate * 60.0 / 45.0);
    const int lagLimit   = juce::jmin (numFrames - 2, lagMaxBeat * 4 + 4);

    std::vector<double> acf ((size_t) lagLimit + 1, 0.0);
    for (int l = 0; l <= lagLimit; ++l)
    {
        if ((l & 31) == 0 && shouldCancel()) return false;
        double s = 0.0;
        for (int i = 0; i + l < numFrames; ++i) s += (double) env[(size_t) i] * (double) env[(size_t) (i + l)];
        acf[(size_t) l] = s / (double) (numFrames - l);
    }

    auto acfAt = [&] (double lag) -> double
    {
        if (lag < 0.0 || lag >= (double) lagLimit) return 0.0;
        const int i = (int) lag;
        const double fr = lag - i;
        return acf[(size_t) i] * (1.0 - fr) + acf[(size_t) i + 1] * fr;
    };

    double bestScore = -1.0, bestP = rate * 0.5;
    for (double P = lagMin; P <= lagMaxBeat; P += 0.25)
    {
        const double bpm = 60.0 * rate / P;
        const double lg = std::log2 (bpm / 108.0) / 0.75;
        const double prior = std::exp (-0.5 * lg * lg);
        const double s = (acfAt (P) + 0.5 * acfAt (2.0 * P) + 0.25 * acfAt (4.0 * P)) * prior;
        if (s > bestScore) { bestScore = s; bestP = P; }
    }

    std::vector<float> envS ((size_t) numFrames, 0.f);
    for (int i = 0; i < numFrames; ++i)
        envS[(size_t) i] = 0.25f * env[(size_t) juce::jmax (0, i - 1)] + 0.5f * env[(size_t) i]
                         + 0.25f * env[(size_t) juce::jmin (numFrames - 1, i + 1)];

    auto sampleS = [&] (double x) -> double
    {
        if (x < 0.0 || x >= (double) numFrames - 1.0) return 0.0;
        const int i = (int) x;
        const double fr = x - i;
        return (double) envS[(size_t) i] * (1.0 - fr) + (double) envS[(size_t) i + 1] * fr;
    };

    auto comb = [&] (double P) -> double
    {
        double best = -1.0;
        for (double ph = 0.0; ph < P; ph += 0.5)
        {
            double s = 0.0; int n = 0;
            for (double x = ph; x < (double) numFrames - 1.0; x += P) { s += sampleS (x); ++n; }
            if (n > 0) best = std::max (best, s / n);
        }
        return best;
    };

    {
        double bestC = -1.0, P0 = bestP;
        for (int i = -15; i <= 15; ++i)                                   // grueso: +-3 %
        {
            if (shouldCancel()) return false;
            const double P = P0 * (1.0 + 0.002 * i);
            const double c = comb (P);
            if (c > bestC) { bestC = c; bestP = P; }
        }
        const double P1 = bestP;
        for (int i = -20; i <= 20; ++i)                                   // fino: +-0.4 %
        {
            const double P = P1 * (1.0 + 0.0002 * i);
            const double c = comb (P);
            if (c > bestC) { bestC = c; bestP = P; }
        }
    }

    // ---- rasgos globales
    double lowAcc = 0.0, wAcc = 0.0;
    for (const auto& o : onsets) { lowAcc += (double) o.low * (double) o.strength; wAcc += (double) o.strength; }

    out.valid          = true;
    out.fileName       = file.getFileName();
    out.durationSec    = (double) maxSamples / sr;
    out.onsets         = std::move (onsets);
    out.autoBeatPeriod = bestP / rate;
    out.centroidNorm   = (float) juce::jlimit (0.0, 1.0, (cNum / juce::jmax (cDen, 1.0e-9)) / (dsr * 0.5));
    out.lowShare       = wAcc > 0.0 ? (float) (lowAcc / wAcc) : 0.f;
    out.gridValid      = false;
    return true;
}

//==============================================================================
AnalysisResult AudioAnalyzer::buildGrid (const AnalysisResult& raw, double bpmOverride, int meterOverride)
{
    AnalysisResult r = raw;
    r.gridValid = false;
    if (! raw.valid || raw.onsets.empty())
        return r;

    double Pb = bpmOverride >= 20.0 ? 60.0 / bpmOverride : raw.autoBeatPeriod;
    Pb = juce::jlimit (60.0 / 300.0, 60.0 / 30.0, Pb);
    double phi = findPhase (r.onsets, Pb);

    // ---- fuerza por pulso
    auto beatStrengths = [&] (double period, double ph)
    {
        const int K = juce::jmax (1, (int) std::ceil ((r.durationSec - ph) / period));
        std::vector<double> s ((size_t) K, 0.0);
        for (const auto& o : r.onsets)
        {
            const int k = (int) std::lround ((o.time - ph) / period);
            if (k < 0 || k >= K) continue;
            const double d = std::abs (o.time - (ph + k * period));
            if (d < 0.15 * period)
                s[(size_t) k] += (double) o.strength * (0.6 + 0.8 * (double) o.low) * (1.0 - 0.5 * d / (0.15 * period));
        }
        return s;
    };

    // ---- subdivision: recto vs tresillo, swing, distribucion de golpes
    static const double centers[7] = { 0.0, 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.75, 1.0 };
    double E[7] = { 0, 0, 0, 0, 0, 0, 0 };
    double swingNum = 0.0, swingDen = 0.0, totalE = 0.0;

    for (const auto& o : r.onsets)
    {
        double u = (o.time - phi) / Pb;
        u -= std::floor (u);
        totalE += (double) o.strength;

        int bc = -1; double bd = 0.045;
        for (int c = 0; c < 7; ++c)
        {
            const double d = std::abs (u - centers[c]);
            if (d < bd) { bd = d; bc = c; }
        }
        if (bc >= 0) E[bc] += (double) o.strength;
        if (u >= 0.40 && u <= 0.72) { swingNum += (double) o.strength * u; swingDen += (double) o.strength; }
    }

    const double eOn = E[0] + E[6], e16 = E[1] + E[5], e8 = E[3], eTrip = E[2] + E[4];
    r.tripletFeel = eTrip > 1.25 * e8 && eTrip > 0.12 * eOn;
    const double tot = juce::jmax (totalE, 1.0e-9);
    r.beatShare   = (float) (eOn / tot);
    r.eighthShare = (float) (e8 / tot);
    r.syncShare   = (float) (e16 / tot);

    const float swingMean = swingDen > 0.15 * totalE ? (float) (swingNum / swingDen) : 0.5f;
    r.suggestedSwing = r.tripletFeel ? 0.667f : (swingMean > 0.54f ? juce::jlimit (0.5f, 0.7f, swingMean) : 0.5f);

    // ---- compas
    std::vector<double> beatS = beatStrengths (Pb, phi);

    auto contrast = [&] (const std::vector<double>& s, int N, int& bestPhase) -> double
    {
        const int K = (int) s.size();
        bestPhase = 0;
        if (K < N * 3) return 0.0;
        double all = 0.0;
        for (double v : s) all += v;
        const double meanAll = all / K + 1.0e-9;

        double best = -1.0e9;
        for (int p = 0; p < N; ++p)
        {
            double sd = 0.0, so = 0.0; int cd = 0, co = 0;
            for (int k = 0; k < K; ++k)
            {
                if (k % N == p) { sd += s[(size_t) k]; ++cd; } else { so += s[(size_t) k]; ++co; }
            }
            if (cd == 0 || co == 0) continue;
            const double c = (sd / cd - so / co) / meanAll;
            if (c > best) { best = c; bestPhase = p; }
        }
        return best;
    };

    int p4 = 0, p3 = 0, p2 = 0;
    const double c4 = contrast (beatS, 4, p4);
    const double c3 = contrast (beatS, 3, p3);
    const double c2 = contrast (beatS, 2, p2);

    int N = 4;   // numero de pulsos por compas (2 = 6/8 con pulso de negra con puntillo)
    if (meterOverride == 1)      N = 4;
    else if (meterOverride == 2) N = 3;
    else if (meterOverride == 3) N = 2;
    else
    {
        if (c3 > c4 * 1.3 && c3 > 0.25) N = 3;
        if (r.tripletFeel && c2 > c4 * 1.2 && c2 > c3 * 1.1 && c2 > 0.2) N = 2;
    }

    if (N == 2 && bpmOverride >= 20.0)   // el BPM manual se da en negras: el pulso es negra con puntillo
    {
        Pb = juce::jlimit (60.0 / 300.0, 60.0 / 30.0, 90.0 / bpmOverride);
        phi = findPhase (r.onsets, Pb);
        beatS = beatStrengths (Pb, phi);
    }

    int bestPhase = 0;
    contrast (beatS, N, bestPhase);

    r.beatPeriod = Pb;
    if (N == 2)      { r.sigNum = 6; r.sigDen = 8; r.stepsPerBar = 12; r.stepSec = Pb / 6.0; r.quarterBpm = 90.0 / Pb; r.barSec = 2.0 * Pb; }
    else if (N == 3) { r.sigNum = 3; r.sigDen = 4; r.stepsPerBar = 12; r.stepSec = Pb / 4.0; r.quarterBpm = 60.0 / Pb; r.barSec = 3.0 * Pb; }
    else             { r.sigNum = 4; r.sigDen = 4; r.stepsPerBar = 16; r.stepSec = Pb / 4.0; r.quarterBpm = 60.0 / Pb; r.barSec = 4.0 * Pb; }

    const double firstDownbeat = phi + bestPhase * Pb;
    r.gridOrigin = firstDownbeat - std::ceil (firstDownbeat / r.barSec - 1.0e-9) * r.barSec;

    r.onsetsPerBeat = (float) ((double) r.onsets.size() / juce::jmax (1.0, r.durationSec / Pb));
    r.suggestedStyle = chooseStyle (r);
    r.gridValid = true;
    return r;
}
} // namespace hd
