#include "LinearPhaseCrossover.h"

void LinearPhaseCrossover::prepare (double sampleRate, int maxBlockSize, int numChannels,
                                    Param::LinearQuality quality)
{
    sampleRate_ = sampleRate;
    maxBlock_   = juce::jmax (16, maxBlockSize);
    numCh_      = juce::jmax (1, numChannels);
    setQuality (quality);

    // 预分配全部三档质量（Low 2048 / Medium 4096 / High 8192）的 FIR 引擎，
    // 运行时在播放中切换 Linear Quality 零堆内存分配、零跨线程容器重分配竞争。
    const Param::LinearQuality qs[3] = {
        Param::LinearQuality::Low,
        Param::LinearQuality::Medium,
        Param::LinearQuality::High
    };
    for (int qi = 0; qi < 3; ++qi)
    {
        const int N = fftSizeForQuality (qs[qi]);
        const int B = N / 2;
        const int order = juce::roundToInt (std::log2 ((float) N));
        const size_t fifoCap = (size_t) B * 2 + (size_t) juce::jmax (4096, maxBlock_) + 64;

        auto& sf = sharedForward_[qi];
        sf.fftSize    = N;
        sf.blockSize  = B;
        sf.forwardFft = std::make_unique<juce::dsp::FFT> (order);
        sf.inFifo.assign ((size_t) numCh_, Ring<float> (fifoCap));
        sf.fftTimeBuf.assign ((size_t) N, {});
        sf.fftFreqBuf.assign ((size_t) N, {});

        for (auto& f : filtersByQuality_[qi])
            f.prepare (N, maxBlock_, numCh_);
        designValid_[qi] = false;
    }
}

void LinearPhaseCrossover::reset()
{
    for (int qi = 0; qi < 3; ++qi)
    {
        for (auto& fifo : sharedForward_[qi].inFifo)
            fifo.clear();
        for (auto& f : filtersByQuality_[qi])
            f.reset();
    }
}

void LinearPhaseCrossover::setParameters (float xover1, float xover2, float xover3, int slopeDb)
{
    const int qi = juce::jlimit (0, 2, activeQuality_.load (std::memory_order_acquire));
    if (designValid_[qi] && xover1 == lastX1_[qi] && xover2 == lastX2_[qi]
        && xover3 == lastX3_[qi] && slopeDb == lastSlope_[qi])
        return;                                     // 无变化：跳过 FFT 重设计

    std::vector<float> kL, kLM, kHM, kH;
    int L = 0, D = 0;
    designBandKernels (sampleRate_, xover1, xover2, xover3, slopeDb,
                       fftSizeForQuality ((Param::LinearQuality) qi), kL, kLM, kHM, kH, L, D);

    auto& flt = filtersByQuality_[qi];
    flt[0].setImpulseResponse (kL.data(),  L);
    flt[1].setImpulseResponse (kLM.data(), L);
    flt[2].setImpulseResponse (kHM.data(), L);
    flt[3].setImpulseResponse (kH.data(),  L);

    lastX1_[qi] = xover1; lastX2_[qi] = xover2; lastX3_[qi] = xover3;
    lastSlope_[qi] = slopeDb;
    designValid_[qi] = true;
}

void LinearPhaseCrossover::process (const float* const* input,
                                    float* const* bandL, float* const* bandLM,
                                    float* const* bandHM, float* const* bandH,
                                    int numChannels, int numSamples) noexcept
{
    const int qi  = juce::jlimit (0, 2, activeQuality_.load (std::memory_order_acquire));
    auto&     flt = filtersByQuality_[qi];
    auto&     sf  = sharedForward_[qi];

    if (! flt[0].ready() || sf.forwardFft == nullptr)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            juce::FloatVectorOperations::clear (bandL[ch],  numSamples);
            juce::FloatVectorOperations::clear (bandLM[ch], numSamples);
            juce::FloatVectorOperations::clear (bandHM[ch], numSamples);
            juce::FloatVectorOperations::clear (bandH[ch],  numSamples);
        }
        return;
    }

    const int chans     = juce::jmin (numChannels, numCh_);
    const int blockSize = sf.blockSize;
    const int fftSize   = sf.fftSize;

    for (int ch = 0; ch < chans; ++ch)
    {
        auto& inFifo = sf.inFifo[(size_t) ch];
        const float* inPtr = input[ch];
        int pos = 0;

        while (pos < numSamples)
        {
            const int chunk = juce::jmin (blockSize, numSamples - pos);
            inFifo.push (inPtr + pos, (size_t) chunk);

            while ((int) inFifo.size() >= blockSize)
            {
                for (int i = 0; i < blockSize; ++i)
                    sf.fftTimeBuf[(size_t) i] = std::complex<float> (inFifo[(size_t) i], 0.0f);
                for (int i = blockSize; i < fftSize; ++i)
                    sf.fftTimeBuf[(size_t) i] = std::complex<float> {};

                inFifo.advanceRead ((size_t) blockSize);

                // 每声道每块仅做 1 次正向 FFT，4 个频段共享同一份输入频谱 sf.fftFreqBuf
                sf.forwardFft->perform (sf.fftTimeBuf.data(), sf.fftFreqBuf.data(), false);

                for (int b = 0; b < 4; ++b)
                    flt[(size_t) b].processSharedSpectrumBlock (ch, sf.fftFreqBuf.data());
            }

            flt[0].popOutputSamples (ch, bandL[ch]  + pos, chunk);
            flt[1].popOutputSamples (ch, bandLM[ch] + pos, chunk);
            flt[2].popOutputSamples (ch, bandHM[ch] + pos, chunk);
            flt[3].popOutputSamples (ch, bandH[ch]  + pos, chunk);
            pos += chunk;
        }
    }

    for (int ch = chans; ch < numChannels; ++ch)
    {
        juce::FloatVectorOperations::clear (bandL[ch],  numSamples);
        juce::FloatVectorOperations::clear (bandLM[ch], numSamples);
        juce::FloatVectorOperations::clear (bandHM[ch], numSamples);
        juce::FloatVectorOperations::clear (bandH[ch],  numSamples);
    }
}

void LinearPhaseCrossover::designBandKernels (double sampleRate,
                                              float xover1, float xover2, float xover3,
                                              int slopeDb, int fftSize,
                                              std::vector<float>& kL, std::vector<float>& kLM,
                                              std::vector<float>& kHM, std::vector<float>& kH,
                                              int& outLength, int& outDelay)
{
    const int N = juce::nextPowerOfTwo (fftSize);
    const int L = N / 2 + 1;              // = blockSize + 1（FirFilter 上限）
    const int D = (L - 1) / 2;            // = N/4（核对称中心）
    const double bwOrder = (double) juce::jmax (1, slopeDb / 6);   // 12→2 … 48→8

    juce::dsp::FFT fft (juce::roundToInt (std::log2 ((float) N)));
    std::vector<std::complex<float>> spec ((size_t) N), taps ((size_t) N);
    std::vector<float> l1 ((size_t) L), l2 ((size_t) L), l3 ((size_t) L);

    // 频采样设计 LP 核：Butterworth 幅度 × 线性相位 e^{-jωD}，截断至 L 对称抽头，
    // 按抽头和归一化（Σ|H| 归一化：DC=1，且与 FFT 缩放约定无关）。
    const auto designLP = [&] (float fc, std::vector<float>& out)
    {
        for (int k = 0; k <= N / 2; ++k)
        {
            const double f  = (double) k * sampleRate / (double) N;
            const double m  = 1.0 / std::sqrt (1.0 + std::pow (f / (double) fc, 2.0 * bwOrder));
            const double ph = -juce::MathConstants<double>::twoPi * (double) (k * D) / (double) N;
            spec[(size_t) k] = { (float) (m * std::cos (ph)), (float) (m * std::sin (ph)) };
        }
        for (int k = N / 2 + 1; k < N; ++k)
            spec[(size_t) k] = std::conj (spec[(size_t) (N - k)]);

        fft.perform (spec.data(), taps.data(), true);      // IDFT → 时域核

        double sum = 0.0;
        for (int i = 0; i < L; ++i)
            sum += (double) taps[(size_t) i].real();
        const float norm = (float) (1.0 / (std::abs (sum) > 1.0e-12 ? sum : 1.0));
        for (int i = 0; i < L; ++i)
            out[(size_t) i] = taps[(size_t) i].real() * norm;
    };

    designLP (xover1, l1);
    designLP (xover2, l2);
    designLP (xover3, l3);

    // 互补差分构造 ⇒ Σ 段核 = δ_D 精确（恒等求和 → 纯延迟）
    kL.assign ((size_t) L, 0.0f);
    kLM.assign ((size_t) L, 0.0f);
    kHM.assign ((size_t) L, 0.0f);
    kH.assign ((size_t) L, 0.0f);
    for (int i = 0; i < L; ++i)
    {
        kL[(size_t) i]  = l1[(size_t) i];
        kLM[(size_t) i] = l2[(size_t) i] - l1[(size_t) i];
        kHM[(size_t) i] = l3[(size_t) i] - l2[(size_t) i];
        kH[(size_t) i]  = (i == D ? 1.0f : 0.0f) - l3[(size_t) i];
    }
    outLength = L;
    outDelay  = D;
}
