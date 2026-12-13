#include "BandCompressor.h"

namespace
{
    // RMS 检测器包络窗口（固定 10ms；非参数）
    constexpr double kRmsWindowSec = 0.010;
}

void BandCompressor::prepare (double sampleRate)
{
    sampleRate_ = juce::jmax (1.0, sampleRate);
    // 采样率变了 → 所有系数作废，强制重算
    lastAttackMs_ = -1.0f;
    lastReleaseMs_ = -1.0f;
    rmsCoeffReady_ = false;
    reset();
}

void BandCompressor::reset()
{
    smoothedGainDb_ = 0.0f;
    smoothedGainDbR_ = 0.0f;
    lastGain_       = 1.0f;
    rmsEnvelope_    = 0.0f;
    rmsEnvelopeR_   = 0.0f;
    lastDetectorDb_ = -100.0f;
    lastDetectorDbR_ = -100.0f;
}

void BandCompressor::setParameters (float thresholdDb, float ratio, float attackMs, float releaseMs,
                                    float rangeDb, float kneeDb, bool useRmsDetector) noexcept
{
    thresholdDb_ = thresholdDb;
    ratio_       = juce::jmax (1.0f, ratio);
    rangeDb_     = rangeDb;
    // 2026-10-14：膝宽改为连续 0–48 dB（Pro-MB 对标）。0 = 硬膝，其余 = 二次插值软膝。
    kneeWidthDb_ = juce::jmax (0.0f, kneeDb);
    useRms_      = useRmsDetector;

    // Phase（音频线程热点）：updateScalars() 每块都对 4 段各调一次本函数，
    // 而原实现无条件重算 3 个 exp。在 48kHz/64 样本下那是每秒 750×12 次
    // std::exp —— 且 rmsCoeff_ 只依赖常量 kRmsWindowSec 与 sampleRate_，
    // sampleRate_ 不变时它永远相同。
    // 现缓存各时间常数对应的系数，仅在 ms 值真正变化时重算。
    if (attackMs  != lastAttackMs_)  { attackCoeff_  = coeffFor (attackMs);  lastAttackMs_  = attackMs; }
    if (releaseMs != lastReleaseMs_) { releaseCoeff_ = coeffFor (releaseMs); lastReleaseMs_ = releaseMs; }
    if (! rmsCoeffReady_)           { rmsCoeff_     = coeffFor (kRmsWindowSec * 1000.0);
                                      rmsCoeffReady_ = true; }
}

float BandCompressor::coeffFor (double ms) const noexcept
{
    const double tauSec = juce::jmax (0.0001, ms * 0.001);
    return (float) std::exp (-1.0 / (tauSec * sampleRate_));
}

float BandCompressor::computeTargetGainDb (float levelDb) const noexcept
{
    const float over = levelDb - thresholdDb_;
    const float slope = 1.0f / ratio_ - 1.0f;      // ≤ 0
    const float w = kneeWidthDb_;

    // Range 符号决定方向（Pro-MB / Future MB 语义）：
    //   Range < 0 → 向下压缩：阈值以上衰减（经典 compressor）
    //   Range > 0 → 向上压缩：阈值以下抬升（从噪声底压缩动态范围）
    //
    // Phase C-6：DynamicsMode（Pro-MB Compress/Expand 分段按钮对标）
    //   Compress → 以上逻辑（朝阈值方向压）
    //   Expand   → 反向：阈值以上**抬升**、阈值以下**衰减**（扩大动态范围），
    //              用于修复被过度压缩的音轨、或做"门限扩展"式的清晰化。
    //              数学上就是把 Compress 的增益曲线取负号（幅度按 Range 钳制）。
    const bool upward = rangeDb_ > 0.0f;
    const bool expand = (dynamicsMode_ == DynamicsMode::Expand);
    const float lim = std::abs (rangeDb_);          // |Range| = 增益变化幅度上限
    const float sign = expand ? -1.0f : 1.0f;       // Expand = Compress 曲线取负

    float gainDb = 0.0f;

    if (upward)
    {
        // u = 低于阈值多少（>0 表示低于阈值）
        const float u = -over;
        if (w > 0.0f)
        {
            if (u >= 0.5f * w)       gainDb = -slope * u;                 // 正：上抬
            else if (u <= -0.5f * w) gainDb = 0.0f;                       // 阈值以上不处理
            else
            {
                const float t = u + 0.5f * w;
                gainDb = -slope * t * t / (2.0f * w);                     // 膝区二次（连续）
            }
        }
        else
        {
            gainDb = (u > 0.0f) ? (-slope * u) : 0.0f;
        }
    }
    else
    {
        if (w > 0.0f)
        {
            // 软拐点：±w/2 区间二次插值（标准 soft-knee 传输曲线）
            if (over <= -0.5f * w)       gainDb = 0.0f;
            else if (over >= 0.5f * w)   gainDb = slope * over;
            else
            {
                const float t = over + 0.5f * w;
                gainDb = slope * t * t / (2.0f * w);
            }
        }
        else
        {
            gainDb = over > 0.0f ? slope * over : 0.0f;
        }
    }

    gainDb *= sign;                     // Phase C-6：Expand 模式取负

    // |增益变化| ≤ |Range|
    return juce::jlimit (-lim, lim, gainDb);
}

float BandCompressor::getStaticGainDb (float levelDb) const noexcept
{
    return computeTargetGainDb (levelDb);
}

void BandCompressor::processGain (float left, float right, float& gainL, float& gainR) noexcept
{
    // 2026-10-14：立体声链接（Pro-MB 对标）。
    //   link = 1.0 → 两声被**较响者**驱动，增益相同（原行为 max(|L|,|R|)）
    //   link = 0.0 → 左右各自独立压缩
    // 实现：两声电平先按 link 向 max 混合，再各跑一条包络。
    //   link=1 时 detL == detR == max(levelL, levelR) → 两条包络输入相同 → 增益相同
    //   link=0 时 detL = levelL, detR = levelR → 完全独立
    const float peakL = std::abs (left);
    const float peakR = std::abs (right);

    float levelL = peakL, levelR = peakR;
    if (useRms_)
    {
        // Phase：link=1 时两个 RMS 包络也必须同步，否则后面的 detL/detR
        // 会因包络历史不同而分叉，立体声镜像依旧不严格。
        if (stereoLink_ >= 0.999f)
        {
            const float p = juce::jmax (peakL, peakR);   // 较响者驱动
            rmsEnvelope_  = rmsEnvelope_  * rmsCoeff_ + p * p * (1.0f - rmsCoeff_);
            rmsEnvelopeR_ = rmsEnvelope_;
        }
        else
        {
            rmsEnvelope_  = rmsEnvelope_  * rmsCoeff_ + peakL * peakL * (1.0f - rmsCoeff_);
            rmsEnvelopeR_ = rmsEnvelopeR_ * rmsCoeff_ + peakR * peakR * (1.0f - rmsCoeff_);
        }
        levelL = std::sqrt (rmsEnvelope_);
        levelR = std::sqrt (rmsEnvelopeR_);
    }

    const float loudest = juce::jmax (levelL, levelR);
    const bool fullyLinked = stereoLink_ >= 0.999f;

    // 偏离 0 dB（无论向下衰减 target<0 还是向上抬升/扩展 target>0）
    // 均使用 attackCoeff_；回归 0 dB 时使用 releaseCoeff_。
    const auto pickCoeff = [this] (float targetDb, float curDb) noexcept -> float
    {
        if (targetDb < 0.0f)
            return (targetDb < curDb) ? attackCoeff_ : releaseCoeff_;
        if (targetDb > 0.0f)
            return (targetDb > curDb) ? attackCoeff_ : releaseCoeff_;
        return releaseCoeff_;
    };

    // dB → 线性增益快路径：0 dB 时精确返回 1.0f（零超越函数开销），其余用 exp(db * ln(10)/20) 等价替代 pow(10, db/20)
    constexpr float kLn10Over20 = 0.11512925464970228f;
    const auto fastDbToGain = [] (float db) noexcept -> float
    {
        return (db == 0.0f) ? 1.0f : std::exp (db * kLn10Over20);
    };

    if (fullyLinked)
    {
        // Opt 2：100% 立体声链接时 detL === detR，只执行 1 次 log10、1 次膝部传输曲线与 1 次 exp，直接砍半 50% CPU！
        lastDetectorDb_  = juce::Decibels::gainToDecibels (loudest, -100.0f);
        lastDetectorDbR_ = lastDetectorDb_;

        const float targetL = (rangeDb_ == 0.0f) ? 0.0f : computeTargetGainDb (lastDetectorDb_);
        if (targetL != 0.0f || smoothedGainDb_ != 0.0f)
        {
            const float coeff = pickCoeff (targetL, smoothedGainDb_);
            smoothedGainDb_ += (targetL - smoothedGainDb_) * (1.0f - coeff);
            if (targetL == 0.0f && std::abs (smoothedGainDb_) < 1.0e-7f)
                smoothedGainDb_ = 0.0f;
        }
        smoothedGainDbR_ = smoothedGainDb_;

        gainL = gainR = fastDbToGain (smoothedGainDb_);
        lastGain_ = gainL;
        return;
    }

    const float detL = levelL + stereoLink_ * (loudest - levelL);
    const float detR = levelR + stereoLink_ * (loudest - levelR);

    lastDetectorDb_  = juce::Decibels::gainToDecibels (detL, -100.0f);
    lastDetectorDbR_ = juce::Decibels::gainToDecibels (detR, -100.0f);

    const float targetL = (rangeDb_ == 0.0f) ? 0.0f : computeTargetGainDb (lastDetectorDb_);
    const float targetR = (rangeDb_ == 0.0f) ? 0.0f : computeTargetGainDb (lastDetectorDbR_);

    // dB 域单极点平滑：向目标动作方向偏移时 attack，向 0 dB 恢复时 release（63%@tau）
    const float coeffL = pickCoeff (targetL, smoothedGainDb_);
    const float coeffR = pickCoeff (targetR, smoothedGainDbR_);
    smoothedGainDb_  += (targetL - smoothedGainDb_)  * (1.0f - coeffL);
    smoothedGainDbR_ += (targetR - smoothedGainDbR_) * (1.0f - coeffR);

    gainL = fastDbToGain (smoothedGainDb_);
    gainR = fastDbToGain (smoothedGainDbR_);
    lastGain_ = gainL;          // 兼容：UI/测试读左声道
}

void BandCompressor::processSample (float& left, float& right) noexcept
{
    float gl = 1.0f, gr = 1.0f;
    processGain (left, right, gl, gr);
    left  *= gl;
    right *= gr;
}
