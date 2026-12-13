#pragma once

#include <cmath>
#include <complex>
#include <vector>

namespace mgf
{
    using cpx = std::complex<float>;

    // Własna zespolona FFT (radix-2, tablice rozdzielone re/im, ciągłe twiddle dla każdego etapu -
    // pętle wewnętrzne wektoryzują się automatycznie).
    class SplitFFT
    {
    public:
        explicit SplitFFT (int order) : m (1 << order), rev ((size_t) m)
        {
            for (int i = 0; i < m; ++i)
            {
                int r = 0;
                for (int b = 0; b < order; ++b) if (i & (1 << b)) r |= 1 << (order - 1 - b);
                rev[(size_t) i] = r;
            }
            // twiddle dla etapów len >= 8: dla każdego etapu half wartości
            for (int len = 8; len <= m; len <<= 1)
            {
                const int half = len / 2;
                std::vector<float> c ((size_t) half), s ((size_t) half);
                for (int j = 0; j < half; ++j)
                {
                    const double a = -2.0 * 3.14159265358979323846 * j / len;
                    c[(size_t) j] = (float) std::cos (a);
                    s[(size_t) j] = (float) std::sin (a);
                }
                twc.push_back (std::move (c));
                tws.push_back (std::move (s));
            }
        }

        int size() const noexcept { return m; }

        // w miejscu; inverse = sprzężone twiddle (bez skalowania)
        void perform (float* re, float* im, bool inverse) const noexcept
        {
            for (int i = 0; i < m; ++i)
            {
                const int r = rev[(size_t) i];
                if (r > i) { std::swap (re[i], re[r]); std::swap (im[i], im[r]); }
            }
            if (inverse) for (int i = 0; i < m; ++i) im[i] = -im[i];

            // etapy 1+2 jako radix-4 bez mnożeń
            for (int i = 0; i + 4 <= m; i += 4)
            {
                const float a0r = re[i] + re[i + 1], a0i = im[i] + im[i + 1];
                const float a1r = re[i] - re[i + 1], a1i = im[i] - im[i + 1];
                const float a2r = re[i + 2] + re[i + 3], a2i = im[i + 2] + im[i + 3];
                const float a3r = re[i + 2] - re[i + 3], a3i = im[i + 2] - im[i + 3];
                re[i] = a0r + a2r;     im[i] = a0i + a2i;
                re[i + 2] = a0r - a2r; im[i + 2] = a0i - a2i;
                // a3 * (-j) = (a3i, -a3r)
                re[i + 1] = a1r + a3i; im[i + 1] = a1i - a3r;
                re[i + 3] = a1r - a3i; im[i + 3] = a1i + a3r;
            }
            int stage = 0;
            for (int len = 8; len <= m; len <<= 1, ++stage)
            {
                const int half = len / 2;
                const float* __restrict wc = twc[(size_t) stage].data();
                const float* __restrict ws = tws[(size_t) stage].data();
                for (int i = 0; i < m; i += len)
                {
                    float* __restrict ar = re + i;
                    float* __restrict ai = im + i;
                    float* __restrict br = re + i + half;
                    float* __restrict bi = im + i + half;
                    for (int j = 0; j < half; ++j)
                    {
                        const float tr = br[j] * wc[j] - bi[j] * ws[j];
                        const float ti = br[j] * ws[j] + bi[j] * wc[j];
                        br[j] = ar[j] - tr; bi[j] = ai[j] - ti;
                        ar[j] = ar[j] + tr; ai[j] = ai[j] + ti;
                    }
                }
            }
            if (inverse) for (int i = 0; i < m; ++i) im[i] = -im[i];
        }

    private:
        int m;
        std::vector<int> rev;
        std::vector<std::vector<float>> twc, tws;
    };

    // Rzeczywista FFT rozmiaru N przez zespoloną FFT rozmiaru N/2.
    // forward: n próbek -> n/2+1 binów (bez normalizacji); inverse(forward(x)) == x.
    class RealFFT
    {
    public:
        explicit RealFFT (int order)
            : n (1 << order), h (n / 2), fft (order - 1),
              twr ((size_t) h + 1), twi ((size_t) h + 1), zr ((size_t) h), zi ((size_t) h)
        {
            for (int k = 0; k <= h; ++k)
            {
                const double a = -2.0 * 3.14159265358979323846 * k / n;
                twr[(size_t) k] = (float) std::cos (a);
                twi[(size_t) k] = (float) std::sin (a);
            }
        }

        int size() const noexcept { return n; }
        int bins() const noexcept { return h + 1; }

        void forward (const float* in, cpx* out) noexcept
        {
            for (int i = 0; i < h; ++i) { zr[(size_t) i] = in[2 * i]; zi[(size_t) i] = in[2 * i + 1]; }
            fft.perform (zr.data(), zi.data(), false);
            for (int k = 0; k <= h; ++k)
            {
                const int a = k == h ? 0 : k, b = k == 0 ? 0 : h - k;
                const float zkr = zr[(size_t) a], zki = zi[(size_t) a];
                const float zcr = zr[(size_t) b], zci = -zi[(size_t) b];
                const float fer = 0.5f * (zkr + zcr), fei = 0.5f * (zki + zci);
                // fo = (zk - zc) / (2j)
                const float dr = zkr - zcr, di = zki - zci;
                const float for_ = 0.5f * di, foi = -0.5f * dr;
                const float wr = twr[(size_t) k], wi = twi[(size_t) k];
                out[k] = cpx (fer + wr * for_ - wi * foi, fei + wr * foi + wi * for_);
            }
        }

        void inverse (const cpx* in, float* out) noexcept
        {
            for (int k = 0; k < h; ++k)
            {
                const float xkr = in[k].real(), xki = in[k].imag();
                const float xcr = in[h - k].real(), xci = -in[h - k].imag();
                const float fer = 0.5f * (xkr + xcr), fei = 0.5f * (xki + xci);
                const float dr = 0.5f * (xkr - xcr), di = 0.5f * (xki - xci);
                // fo = d * conj(w)
                const float wr = twr[(size_t) k], wi = -twi[(size_t) k];
                const float for_ = dr * wr - di * wi, foi = dr * wi + di * wr;
                zr[(size_t) k] = fer - foi;   // fe + j*fo
                zi[(size_t) k] = fei + for_;
            }
            fft.perform (zr.data(), zi.data(), true);
            const float sc = 1.0f / (float) h;
            for (int i = 0; i < h; ++i) { out[2 * i] = zr[(size_t) i] * sc; out[2 * i + 1] = zi[(size_t) i] * sc; }
        }

    private:
        int n, h;
        SplitFFT fft;
        std::vector<float> twr, twi, zr, zi;
    };
}
