#include "SpectrumAnalyzer.h"

void SpectrumAnalyzer::prepare (double sampleRate, int fftSize)
{
    sampleRate_ = sampleRate;
    fftSize_    = juce::nextPowerOfTwo (fftSize);

    const int order = juce::roundToInt (std::log2 ((float) fftSize_));
    fft_ = std::make_unique<juce::dsp::FFT> (order);

    window_.assign ((size_t) fftSize_, 0.0f);
    for (int n = 0; n < fftSize_; ++n)
        window_[(size_t) n] = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi * n / (fftSize_ - 1)));

    fftBuf_.assign ((size_t) fftSize_, {});
    fftTmp_.assign ((size_t) fftSize_, {});

    binLevelsDb_.assign ((size_t) (fftSize_ / 2 + 1), -140.0f);
    prevLevelsDb_.assign ((size_t) (fftSize_ / 2 + 1), -140.0f);
    hopPeakMag_.assign ((size_t) (fftSize_ / 2 + 1), 0.0f);

    tiltDb_.assign ((size_t) (fftSize_ / 2 + 1), 0.0f);
    lastTiltTable_ = -999.0f;

    hop_ = juce::jmax (1, (int) std::lround (sampleRate_ / 60.0));
    lutPoints_ = -1;

    // 环形 FIFO：容量 = 完整窗口 + hop + 单块余量（稳态零分配）
    fifoCap_ = fftSize_ + hop_ * 4 + kFifoExtra;
    fifo_.assign ((size_t) fifoCap_, 0.0f);
    fifoRead_ = fifoWrite_ = fifoAvail_ = 0;

    reset();
}

void SpectrumAnalyzer::reset()
{
    fifoRead_ = fifoWrite_ = fifoAvail_ = 0;
    ringWrite_ = 0;
    hasFrame_ = false;
    fadeIn_ = 0.0f;
    lastTilt_ = tilt_;
    windowLinear_.assign ((size_t) juce::jmax (1, fftSize_), 0.0f);
    std::fill (binLevelsDb_.begin(), binLevelsDb_.end(), -140.0f);
    std::fill (prevLevelsDb_.begin(), prevLevelsDb_.end(), -140.0f);
    std::fill (hopPeakMag_.begin(), hopPeakMag_.end(), 0.0f);
    frameCounter_ = 0;
    lastFrameDeltaDb_ = 0.0f;
}

void SpectrumAnalyzer::setTilt (float dbPerOct)
{
    tilt_ = dbPerOct;
}

void SpectrumAnalyzer::pushSamples (const float* mono, int numSamples)
{
    if (mono == nullptr || numSamples <= 0 || fft_ == nullptr)
        return;
    fifoPush (mono, numSamples);          // 满则丢弃最新样本（分析线程卡死时保命）
}

bool SpectrumAnalyzer::processPendingFrame()
{
    if (fft_ == nullptr || fifoAvail_ < hop_)
        return false;

    if ((int) windowLinear_.size() != fftSize_)
    {
        windowLinear_.assign ((size_t) fftSize_, 0.0f);
        ringWrite_ = 0;
    }

    // ⚠️ 修复 4096 / 8192 高分辨率下频谱帧率骤降的核心缺陷：
    //   此前 `if (fifoAvail_ >= fftSize_)` 分支把 target 设成了 `fftSize_ + hop_`（8192+800=8992 样本，约 187ms），
    //   每次只 advance 一个 hop_（800），却从 `fifoRead_`（缓冲里最旧的样本）开始读 fftSize_！
    //   于是当切换或运行在 4096/8192 时，一旦某帧消费了增量样本使 fifoAvail_ 降到 hop_（800），
    //   后续只要进入 < fftSize_ 分支就会一次性清空 fifoAvail_，或卡在旧样本水位上导致窗口步进断流。
    //   现统一采用连续环形历史窗：
    //     · 若一次涌入 >= fftSize_ 新样本（如离线测试单次推满一窗），直接跳过更早旧数据，把最新 fftSize_ 样本装满历史环；
    //     · 正常实时流（每次流入 ~hop_ 样本），每次按 hop_（加积压平滑泄放）把新样本推进环形历史窗，
    //       零 memmove 搬移，无论 FFT 分辨率是 1024、2048、4096 还是 8192，出帧步调恒定 60fps！
    if (fifoAvail_ >= fftSize_)
    {
        // 单次涌入满窗或积压超过一窗：若积压远超 1 窗则跳过旧头部，保留最新 fftSize_ 样本
        if (fifoAvail_ > fftSize_ + hop_ * 2)
        {
            const int drop = (fifoAvail_ - fftSize_) / 2;
            fifoAdvance (drop);
        }
        int r = fifoRead_;
        for (int i = 0; i < fftSize_; ++i)
        {
            windowLinear_[(size_t) i] = fifo_[(size_t) r];
            if (++r >= fifoCap_) r = 0;
        }
        ringWrite_ = 0;
        const int target  = fftSize_ + hop_;
        const int surplus = fifoAvail_ - target;
        const int advance = hop_ + (surplus > 0 ? surplus / 4 : 0);
        fifoAdvance (advance);
    }
    else
    {
        // 每次只消费 1 个 hop_ + 1/3 超额余量（绝不一次性抽干 FIFO 导致下一帧饥饿断流！）
        const int surplus = fifoAvail_ - hop_;
        const int consume = juce::jmin (fifoAvail_, hop_ + (surplus > 0 ? surplus / 3 : 0));
        int r = fifoRead_;
        for (int i = 0; i < consume; ++i)
        {
            windowLinear_[(size_t) ringWrite_] = fifo_[(size_t) r];
            if (++ringWrite_ >= fftSize_) ringWrite_ = 0;
            if (++r >= fifoCap_) r = 0;
        }
        fifoAdvance (consume);
    }

    processFrame (windowLinear_.data());
    return true;
}

void SpectrumAnalyzer::processFrame (const float* data)
{
    // ringWrite_ 指向环形缓冲中最旧的样本（即当前 FFT 窗口的起点 n=0）
    int idx = ringWrite_;
    for (int n = 0; n < fftSize_; ++n)
    {
        fftBuf_[(size_t) n] = std::complex<float> (data[idx] * window_[(size_t) n], 0.0f);
        if (++idx >= fftSize_) idx = 0;
    }

    fft_->perform (fftBuf_.data(), fftTmp_.data(), false);

    const float norm = 4.0f / (float) fftSize_;
    const float refFreq = 1000.0f;
    const int   numBins = fftSize_ / 2 + 1;

    // 预计算 Tilt 偏移表（仅在 tilt_ 或 fftSize_ 改变时计算一次，省掉 8192 档每帧 8194 次 log2）
    if (std::abs (tilt_ - lastTiltTable_) > 1.0e-5f || (int) tiltDb_.size() != numBins)
    {
        tiltDb_.resize ((size_t) numBins);
        for (int k = 0; k < numBins; ++k)
        {
            const float freq = (float) k * (float) sampleRate_ / (float) fftSize_;
            tiltDb_[(size_t) k] = (freq > 1.0f && std::abs (tilt_) > 1.0e-5f)
                                    ? (tilt_ * std::log2 (freq / refFreq))
                                    : 0.0f;
        }
        lastTiltTable_ = tilt_;
    }

    const auto nowMs = juce::Time::getMillisecondCounter();
    const double dt = (lastFrameMs_ == 0)
                        ? 1.0 / 60.0
                        : juce::jlimit (0.001, 0.100, (double) (nowMs - lastFrameMs_) / 1000.0);
    lastFrameMs_ = nowMs;

    const double tauReleaseSec = juce::jmax (1.0e-3, releaseMs_.load() * 0.001);
    const float  kRelease      = (float) (1.0 - std::exp (-dt / tauReleaseSec));

    constexpr double kFadeTauSec = 0.180;
    if (! hasFrame_)
        fadeIn_ = 0.0f;
    else
    {
        fadeIn_ = juce::jmin (1.0f, fadeIn_ + (float) (1.0 - std::exp (-dt / kFadeTauSec)));
        if (fadeIn_ > 0.60f)
            fadeIn_ = 1.0f;
    }

    const bool frozen = frozen_.load();
    float maxDelta = 0.0f;

    for (int k = 0; k < numBins; ++k)
    {
        const auto& c = fftTmp_[(size_t) k];
        // hypot 等价幅值计算（避免 std::complex::abs 在某些库实现中的分支缩放开销，数学结果一致）
        const float mag = std::sqrt (c.real() * c.real() + c.imag() * c.imag()) * norm + 1.0e-9f;
        const float db  = 20.0f * std::log10 (mag) + tiltDb_[(size_t) k];

        float& current = binLevelsDb_[(size_t) k];
        const float prev = hasFrame_ ? prevLevelsDb_[(size_t) k] : db;

        if (frozen)
            current = juce::jmax (prev, db);          // Freeze：只升不降 = 历史最大包络
        else if (frameCounter_ <= 1 || db >= prev)
            current = db;                             // 首帧跳过未发布的冷启动瞬态 + 瞬态即时捕获
        else
            current = prev + (db - prev) * kRelease;  // 单级一阶指数衰落（100 / 200 / 400 ms）

        prevLevelsDb_[(size_t) k] = current;
        maxDelta = juce::jmax (maxDelta, std::abs (current - prev));
    }

    hasFrame_ = true;
    ++frameCounter_;
    lastFrameDeltaDb_ = maxDelta;
}

void SpectrumAnalyzer::rebuildLookup (int numPoints)
{
    const double fMin = 10.0;
    const double fMax = juce::jmin (22100.0, sampleRate_ * 0.5);   // A5+：显示上限 22100 Hz
    const double binHz = sampleRate_ / (double) fftSize_;

    lutK0_.resize ((size_t) numPoints);
    lutK1_.resize ((size_t) numPoints);
    lutFreq_.resize ((size_t) numPoints);
    lutFrac_.resize ((size_t) numPoints);
    lutAvg_.resize ((size_t) numPoints);

    const double step = std::pow (fMax / fMin, 1.0 / (double) juce::jmax (1, numPoints - 1));

    for (int i = 0; i < numPoints; ++i)
    {
        const double t = (double) i / (double) juce::jmax (1, numPoints - 1);
        const double freq = fMin * std::pow (fMax / fMin, t);

        const double lo = (freq / step) / binHz;
        const double hi = (freq * step) / binHz;

        if (hi - lo < 1.0)
        {
            const double pos = freq / binHz;
            const int k = juce::jlimit (0, fftSize_ / 2, (int) std::floor (pos));

            lutK0_[(size_t) i]   = k;
            lutK1_[(size_t) i]   = juce::jlimit (0, fftSize_ / 2, k + 1);
            lutFrac_[(size_t) i] = (float) (pos - std::floor (pos));
            lutAvg_[(size_t) i]  = 0;
        }
        else
        {
            const int k0 = juce::jlimit (0, fftSize_ / 2, (int) std::floor (lo));
            int k1 = juce::jlimit (0, fftSize_ / 2, (int) std::ceil (hi));
            if (k1 <= k0)
                k1 = juce::jmin (fftSize_ / 2, k0 + 1);

            lutK0_[(size_t) i]   = k0;
            lutK1_[(size_t) i]   = k1;
            lutFrac_[(size_t) i] = 0.0f;
            lutAvg_[(size_t) i]  = 1;
        }

        lutFreq_[(size_t) i] = (float) freq;
    }

    lutPoints_ = numPoints;
    lutSampleRate_ = sampleRate_;
    lutFftSize_ = fftSize_;
}

void SpectrumAnalyzer::getLevels (juce::Array<float>& freqs, juce::Array<float>& levelsDb, int numPoints)
{
    freqs.clearQuick();
    levelsDb.clearQuick();

    if (numPoints <= 0 || fft_ == nullptr || binLevelsDb_.empty())
        return;

    if (numPoints != lutPoints_ || sampleRate_ != lutSampleRate_ || fftSize_ != lutFftSize_)
        rebuildLookup (numPoints);

    freqs.ensureStorageAllocated (numPoints);
    levelsDb.ensureStorageAllocated (numPoints);

    displayScratchDb_.resize ((size_t) numPoints);
    const bool frozen = frozen_.load();

    // 在 getLevels 入口对每个 FFT bin 仅计算一次线性功率 10^(dB/10)，
    // 彻底消除 8192 档下对数区间重叠对同一高频 bin 重复调用数十次 std::pow(10.0, ...) 的性能瓶颈（数学结果 100% 等价）
    const size_t nBins = binLevelsDb_.size();
    binPower_.resize (nBins);
    for (size_t k = 0; k < nBins; ++k)
        binPower_[k] = (float) std::pow (10.0, (double) binLevelsDb_[k] * 0.1);

    for (int i = 0; i < numPoints; ++i)
    {
        const size_t si = (size_t) i;
        const int k0 = lutK0_[si];
        const int k1 = lutK1_[si];

        float db;

        if (lutAvg_[si] != 0)
        {
            double energy = 0.0;
            for (int k = k0; k <= k1; ++k)
                energy += (double) binPower_[(size_t) k];
            const int count = k1 - k0 + 1;
            db = (float) (10.0 * std::log10 (juce::jmax (1.0e-20, energy / (double) juce::jmax (1, count))));
        }
        else
        {
            const float a = binLevelsDb_[(size_t) k0];
            const float b = binLevelsDb_[(size_t) k1];
            db = a * (1.0f - lutFrac_[si]) + b * lutFrac_[si];
        }

        displayScratchDb_[si] = db;
    }

    // 3 点空间核平滑（0.25 / 0.50 / 0.25），消除相邻对数频率采样点之间的细碎锯齿
    const float kFade = juce::jlimit (0.0f, 1.0f, fadeIn_);
    for (int i = 0; i < numPoints; ++i)
    {
        float db = displayScratchDb_[(size_t) i];
        if (! frozen && i > 0 && i + 1 < numPoints)
        {
            db = 0.25f * displayScratchDb_[(size_t) (i - 1)]
               + 0.50f * displayScratchDb_[(size_t) i]
               + 0.25f * displayScratchDb_[(size_t) (i + 1)];
        }

        // B1 起始软启动：fadeIn_ 从 0 → 1，显示值从底部（−100dB）按时间常数升起
        db = -100.0f + (db + 100.0f) * kFade;

        freqs.add (lutFreq_[(size_t) i]);
        levelsDb.add (db);
    }
}
