// dsp_helpers.h
#pragma     once
#include <math.h>

// ── Fast Radix-2 FFT power spectrum (O(N log N)) ─────────────────────────────
inline void simplePowerFFT(const float* frame, int N, float* mag) {
    // N must be a power of 2. For N=512, log2(N) = 9
    int log2N = 0;
    while ((1 << log2N) < N) log2N++;

    // Static buffers to prevent stack overflow
    static float re[512];
    static float im[512];

    // Bit-reversal permutation
    for (int i = 0; i < N; i++) {
        int rev = 0;
        for (int j = 0; j < log2N; j++) {
            if ((i >> j) & 1) rev |= (1 << (log2N - 1 - j));
        }
        re[rev] = frame[i];
        im[rev] = 0.0f;
    }

    // Cooley-Tukey Radix-2 FFT
    for (int s = 1; s <= log2N; s++) {
        int m = 1 << s;
        int m2 = m >> 1;
        float w_re = 1.0f;
        float w_im = 0.0f;
        float wm_re = cosf(-2.0f * M_PI / m);
        float wm_im = sinf(-2.0f * M_PI / m);

        for (int j = 0; j < m2; j++) {
            for (int k = j; k < N; k += m) {
                float t_re = w_re * re[k + m2] - w_im * im[k + m2];
                float t_im = w_re * im[k + m2] + w_im * re[k + m2];
                float u_re = re[k];
                float u_im = im[k];
                re[k] = u_re + t_re;
                im[k] = u_im + t_im;
                re[k + m2] = u_re - t_re;
                im[k + m2] = u_im - t_im;
            }
            float next_w_re = w_re * wm_re - w_im * wm_im;
            float next_w_im = w_re * wm_im + w_im * wm_re;
            w_re = next_w_re;
            w_im = next_w_im;
        }
    }

    // Calculate power spectrum for the first half (bins 0 to N/2)
    int half = N / 2 + 1;
    for (int k = 0; k < half; k++) {
        // PyTorch MelSpectrogram default: power=2.0 (no sqrt)
        mag[k] = (re[k]*re[k] + im[k]*im[k]);
    }
}

// ── Mel filterbank (64 filters, 257 bins, sr=16000) ─────────────────────────
inline void applyMelFilterbank(const float* mag, int n_bins,
                                float* mel, int n_mels, int sr) {
    auto hz2mel  = [](float f){ return 2595.0f * log10f(1.0f + f/700.0f); };
    auto mel2hz  = [](float m){ return 700.0f * (powf(10.0f, m/2595.0f) - 1.0f); };

    float mel_lo = hz2mel(0.0f);
    float mel_hi = hz2mel(sr / 2.0f);

    for (int m = 0; m < n_mels; m++) mel[m] = 0.0f;

    for (int m = 0; m < n_mels; m++) {
        float mel_center = mel_lo + (m + 1) * (mel_hi - mel_lo) / (n_mels + 1);
        float mel_left   = mel_lo + m       * (mel_hi - mel_lo) / (n_mels + 1);
        float mel_right  = mel_lo + (m + 2) * (mel_hi - mel_lo) / (n_mels + 1);

        float hz_left   = mel2hz(mel_left);
        float hz_center = mel2hz(mel_center);
        float hz_right  = mel2hz(mel_right);

        for (int k = 0; k < n_bins; k++) {
            float hz = (float)k * sr / (2.0f * (n_bins - 1));
            float w  = 0.0f;
            if      (hz >= hz_left   && hz <= hz_center) w = (hz - hz_left)   / (hz_center - hz_left);
            else if (hz >= hz_center && hz <= hz_right)  w = (hz_right - hz)  / (hz_right - hz_center);
            mel[m] += w * mag[k];
        }
    }
}

// ── DCT-II (used in MFCC) ────────────────────────────────────────────────────
inline void dct(const float* in, int N, float* out, int n_out) {
    float factor0 = sqrtf(1.0f / N);
    float factor  = sqrtf(2.0f / N);
    for (int k = 0; k < n_out; k++) {
        float sum = 0.0f;
        for (int n = 0; n < N; n++)
            sum += in[n] * cosf(M_PI * k * (2*n + 1) / (2.0f * N));
        // PyTorch Torchaudio defaults to norm='ortho'
        out[k] = sum * (k == 0 ? factor0 : factor);
    }
}