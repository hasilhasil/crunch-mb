#include "SpectrumEngine.h"

SpectrumEngine::SpectrumEngine()
    : juce::Thread ("Crunch MB Spectrum Engine")
{
    ringPre_.resize ((size_t) fifoPre_.getTotalSize());
    ringPost_.resize ((size_t) fifoPost_.getTotalSize());
    startThread (juce::Thread::Priority::normal);
}

SpectrumEngine::~SpectrumEngine()
{
    stopThread (2000);
}

void SpectrumEngine::pushSamples (const float* pre, const float* post, int numSamples) noexcept
{
    if (pre == nullptr || post == nullptr || numSamples <= 0)
        return;

    const int roomPre  = fifoPre_.getFreeSpace();
    const int roomPost = fifoPost_.getFreeSpace();
    const int toWrite  = juce::jmin (numSamples, juce::jmin (roomPre, roomPost));
    if (toWrite <= 0)
        return;

    int s1 = 0, n1 = 0, s2 = 0, n2 = 0;
    fifoPre_.prepareToWrite (toWrite, s1, n1, s2, n2);

    if (n1 > 0)
        juce::FloatVectorOperations::copy (ringPre_.data() + s1, pre, n1);
    if (n2 > 0)
        juce::FloatVectorOperations::copy (ringPre_.data() + s2, pre + n1, n2);

    const int written = n1 + n2;          // == toWrite

    int t1 = 0, m1 = 0, t2 = 0, m2 = 0;
    fifoPost_.prepareToWrite (written, t1, m1, t2, m2);

    if (m1 > 0)
        juce::FloatVectorOperations::copy (ringPost_.data() + t1, post, m1);
    if (m2 > 0)
        juce::FloatVectorOperations::copy (ringPost_.data() + t2, post + m1, m2);

    fifoPost_.finishedWrite (m1 + m2);
    fifoPre_.finishedWrite (written);

    // 当编辑器打开时立即唤醒分析线程（零轮询滑移，消除 Windows 默认 15.6ms 睡眠粒度将频谱卡成 ~25-30fps 的瓶颈）
    if (uiActive_.load (std::memory_order_relaxed))
        notify();
}

void SpectrumEngine::setUIActive (bool isActive) noexcept
{
    uiActive_.store (isActive);
    if (isActive) running_.store (true);      // 复活
}

void SpectrumEngine::suspend() noexcept
{
    running_.store (false);                   // 编辑器关闭：线程进入长睡眠
    uiActive_.store (false);
}

void SpectrumEngine::drain (juce::AbstractFifo& fifo, std::vector<float>& ring, SpectrumAnalyzer& analyzer)
{
    const int ready = fifo.getNumReady();
    if (ready <= 0)
        return;

    int s1 = 0, n1 = 0, s2 = 0, n2 = 0;
    fifo.prepareToRead (ready, s1, n1, s2, n2);

    if (n1 > 0)
        analyzer.pushSamples (ring.data() + s1, n1);
    if (n2 > 0)
        analyzer.pushSamples (ring.data() + s2, n2);

    fifo.finishedRead (n1 + n2);
}

void SpectrumEngine::analyseTick()
{
    const double sr = sampleRate_.load();
    if (sr <= 0.0)
        return;

    if (sr != currentRate_)
    {
        currentRate_ = sr;
        analyzerPre_.prepare (sr, currentFftSize_.load());
        analyzerPost_.prepare (sr, currentFftSize_.load());
        analyzerPre_.setTilt (tilt_.load());
        analyzerPost_.setTilt (tilt_.load());
        analyzerPre_.setReleaseMs (releaseMs_.load());
        analyzerPost_.setReleaseMs (releaseMs_.load());
        analyzerPre_.setFrozen (frozen_.load());
        analyzerPost_.setFrozen (frozen_.load());
        publishedSlot_.store (-1);      // 采样率变化后旧数据不得显示
        writeSlot_ = 0;
        uiSlot_    = -1;
        freqsValid_ = false;
        decayResting_ = false;
        lastFrameMs_ = 0;
        return;
    }

    // Pro-MB Resolution 热切换（分析线程内 safe-point 重建）
    const int wantFft = wantFftSize_.load();
    if (wantFft != currentFftSize_.load())
    {
        currentFftSize_.store (wantFft);
        analyzerPre_.prepare (sr, wantFft);
        analyzerPost_.prepare (sr, wantFft);
        analyzerPre_.setTilt (tilt_.load());
        analyzerPost_.setTilt (tilt_.load());
        analyzerPre_.setReleaseMs (releaseMs_.load());
        analyzerPost_.setReleaseMs (releaseMs_.load());
        analyzerPre_.setFrozen (frozen_.load());
        analyzerPost_.setFrozen (frozen_.load());
        publishedSlot_.store (-1);         // 旧分辨率数据不得显示
        writeSlot_ = 0;
        uiSlot_    = -1;
        freqsValid_ = false;
        decayResting_ = false;
        lastFrameMs_ = 0;
        return;
    }

    // 速度/冻结实时下发（每 tick 都转发，开销可忽略）
    analyzerPre_.setReleaseMs  (releaseMs_.load());
    analyzerPost_.setReleaseMs (releaseMs_.load());
    analyzerPre_.setFrozen     (frozen_.load());
    analyzerPost_.setFrozen    (frozen_.load());
    analyzerPre_.setTilt       (tilt_.load());
    analyzerPost_.setTilt      (tilt_.load());

    // 始终排空（MB 恒双层：Pre + Post）
    drain (fifoPre_,  ringPre_,  analyzerPre_);
    drain (fifoPost_, ringPost_, analyzerPost_);

    const auto nowMs = juce::Time::getMillisecondCounter();
    if (lastFrameMs_ != 0 && (juce::uint32) (nowMs - lastFrameMs_) < kFrameIntervalMs)
        return;

    // 两个分析器都必须无条件推进——单个短路表达式会饿死右侧那个。
    // ⚠️ 关键修复：只有当 processPendingFrame() 真正成功产出新帧后才更新 lastFrameMs_！
    //    此前在 processPendingFrame() 之前就提前写死 lastFrameMs_ = nowMs，
    //    一旦当次唤醒时 FIFO 恰好差几个样本未满 fftSize_，不仅本次空跑，还会白白锁死接下来的 16ms，
    //    把频谱实际帧率直接腰斩到 20~30fps！
    const bool producedPre  = analyzerPre_.processPendingFrame();
    const bool producedPost = analyzerPost_.processPendingFrame();

    if (! (producedPre || producedPost))
        return;

    lastFrameMs_ = nowMs;

    if (analyzerPre_.getLastFrameDeltaDb()  < 0.01f
     && analyzerPost_.getLastFrameDeltaDb() < 0.01f)
        return;   // 收敛（静音/稳态音）：不值得重绘

    scratchFreqs_.clearQuick();
    scratchPre_.clearQuick();
    scratchPost_.clearQuick();

    analyzerPre_.getLevels (scratchFreqs_, scratchPre_, kDisplayPoints);
    analyzerPost_.getLevels (scratchFreqs_, scratchPost_, kDisplayPoints);

    if (scratchPre_.size() != kDisplayPoints || scratchFreqs_.size() != kDisplayPoints)
        return;

    if (! freqsValid_)
    {
        {
            const juce::SpinLock::ScopedLockType sl (freqLock_);
            for (int i = 0; i < kDisplayPoints; ++i)
                freqs_[(size_t) i] = scratchFreqs_[(size_t) i];
        }
        freqsValid_ = true;
        freqsVersion_.fetch_add (1, std::memory_order_release);
    }

    auto& slot = slots_[(size_t) writeSlot_];
    for (int i = 0; i < kDisplayPoints; ++i)
    {
        slot.pre[(size_t) i]  = scratchPre_[(size_t) i];
        slot.post[(size_t) i] = scratchPost_[(size_t) i];
    }

    decayResting_ = false;
    publishedSlot_.store (writeSlot_, std::memory_order_release);
    publishVersion_.fetch_add (1, std::memory_order_release);
    advanceWriteSlot();
}

void SpectrumEngine::advanceWriteSlot() noexcept
{
    // Phase（R20）：推进写侧 slot，**显式避开 UI 正在读的 slot**。
    // 只做 `(writeSlot_ + 1) % N` 是不够的——那只能保证不写"刚发布的"，
    // 而 UI 此刻读的可能是几轮以前的 slot，轮转一圈就会覆盖它（撕裂）。
    const int ui = uiSlot_.load (std::memory_order_acquire);
    for (int attempt = 0; attempt < (int) slots_.size(); ++attempt)
    {
        writeSlot_ = (writeSlot_ + 1) % (int) slots_.size();
        if (writeSlot_ != ui)
            return;
    }
    // 4 个 slot 时不可能全部等于 ui；走到这里说明 slots_.size() <= 1
}

void SpectrumEngine::publishDecayFrame (double dtSec, double tauSec)
{
    if (frozen_.load (std::memory_order_relaxed) || decayResting_)
        return;

    // #8：把已发布的最后一帧按时间常数拉向 −100 dB（keep-hold 之后的下落）
    const int slot = publishedSlot_.load (std::memory_order_acquire);
    if (slot < 0)
        return;                                  // 从未发布过：无可衰减的画面

    const float k = (float) (1.0 - std::exp (-dtSec / juce::jmax (1.0e-4, tauSec)));

    const auto& src = slots_[(size_t) slot];
    auto& dst = slots_[(size_t) writeSlot_];

    bool stillMoving = false;
    for (int i = 0; i < kDisplayPoints; ++i)
    {
        const float np = src.pre[(size_t) i]  + (-100.0f - src.pre[(size_t) i])  * k;
        const float nq = src.post[(size_t) i] + (-100.0f - src.post[(size_t) i]) * k;
        if (np > -99.5f || nq > -99.5f)
        {
            dst.pre[(size_t) i]  = np;
            dst.post[(size_t) i] = nq;
            stillMoving = true;
        }
        else
        {
            dst.pre[(size_t) i]  = -100.0f;
            dst.post[(size_t) i] = -100.0f;
        }
    }

    publishedSlot_.store (writeSlot_, std::memory_order_release);
    publishVersion_.fetch_add (1, std::memory_order_release);
    advanceWriteSlot();

    if (! stillMoving)
    {
        // 已到底：进入休眠态，停止递增 publishVersion_，让 UI 空闲降频（60Hz → 4Hz）正常生效
        decayResting_    = true;
        starvedSinceMs_  = 0;
        lastHeartbeatMs_ = 0;
    }
}

void SpectrumEngine::run()
{
    bool wasActive = false;
    // #8：编辑器开着但收不到音频（停止播放/无信号）时，
    // 短暂保持 kHoldMs 后即按当前 Speed 档位时间常数平滑衰减到 −100 dB。
    constexpr int    kHoldMs     = 600;      // 停播过渡保持时长（ms，兼顾离线像素差分渲染耗时）
    constexpr double kSilenceTau = 0.200;    // 默认衰减时间常数（秒）

    while (! threadShouldExit())
    {
        // 挂起态（编辑器关闭）：长睡眠，不参与调度
        if (! running_.load())
        {
            wait (200);
            continue;
        }

        wait (4);   // 配合音频侧 notify() 事件唤醒，确保大缓冲/停播衰减期也能稳锁 60fps+ 满帧出图

        if (threadShouldExit())
            break;

        const bool active = uiActive_.load();
        const auto nowMs = juce::Time::getMillisecondCounter();

        if (active && ! wasActive)
        {
            // 编辑器刚打开：消费侧线程安全排空环形缓冲（勿调 AbstractFifo::reset()，
            // 因音频线程正在并发调用 pushSamples()）。
            if (const int r = fifoPre_.getNumReady(); r > 0)
                fifoPre_.finishedRead (r);
            if (const int r = fifoPost_.getNumReady(); r > 0)
                fifoPost_.finishedRead (r);
            starvedSinceMs_  = 0;
            lastDataMs_      = nowMs;
            lastHeartbeatMs_ = 0;
            decayResting_    = false;
        }

        wasActive = active;

        if (! active)
            continue;   // 无编辑器：无需分析

        // #8：饥饿判定——ring 中的数据量在持续变化（音频线程在喂）
        const int ready = fifoPre_.getNumReady();
        if (ready != lastReadyCount_)
        {
            lastReadyCount_ = ready;
            lastDataMs_     = nowMs;           // 数据在流动 → 重置计时
            decayResting_   = false;
        }
        starvedSinceMs_ = (nowMs - lastDataMs_ >= (juce::uint32) kHoldMs)
                            ? lastDataMs_ + kHoldMs : 0;
        if (starvedSinceMs_ != 0 && publishedSlot_.load (std::memory_order_acquire) >= 0)
        {
            // Freeze 开启或已衰减到底时不再发布衰减帧
            if (frozen_.load (std::memory_order_relaxed) || decayResting_)
            {
                lastHeartbeatMs_ = 0;
                continue;
            }
            if (lastHeartbeatMs_ != 0 && nowMs - lastHeartbeatMs_ < kFrameIntervalMs)
                continue;

            // 已保持满 kHoldMs：按真实帧间隔 dt 与当前激活 Speed 档位的衰减时间常数推进衰减
            const double dt = (lastHeartbeatMs_ == 0)
                                ? 1.0 / 60.0
                                : juce::jlimit (0.001, 0.1,
                                                (double) (nowMs - lastHeartbeatMs_) / 1000.0);
            lastHeartbeatMs_ = nowMs;
            const double activeTauSec = juce::jmax (0.10, releaseMs_.load (std::memory_order_relaxed) * 0.001);
            publishDecayFrame (dt, activeTauSec);
            continue;
        }

        starvedSinceMs_ = 0;
        lastHeartbeatMs_ = 0;
        analyseTick();
    }
}

bool SpectrumEngine::getLatest (std::array<float, kDisplayPoints>& pre,
                                std::array<float, kDisplayPoints>& post)
{
    const int slot = publishedSlot_.load (std::memory_order_acquire);
    const auto ver = publishVersion_.load (std::memory_order_acquire);

    if (slot < 0)
        return false;
    // #8：衰减帧复用同一 slot，靠 publishVersion_ 单调递增让 UI 也能收到更新
    if (slot == uiSlot_ && ver == uiVersion_)
        return false;

    uiSlot_ = slot;
    uiVersion_ = ver;
    pre  = slots_[(size_t) slot].pre;
    post = slots_[(size_t) slot].post;
    return true;
}

bool SpectrumEngine::getFrequencies (std::vector<float>& freqs)
{
    const auto ver = freqsVersion_.load (std::memory_order_acquire);
    if (ver == 0)
        return false;

    const juce::SpinLock::ScopedLockType sl (freqLock_);
    if (freqs.size() == (size_t) kDisplayPoints
        && freqs.front() == freqs_.front()
        && freqs.back()  == freqs_.back())
        return false;

    freqs.assign (freqs_.begin(), freqs_.end());
    return true;
}

bool SpectrumEngine::getFrequencies (std::vector<float>& freqs, juce::uint32& ioVersion)
{
    const auto ver = freqsVersion_.load (std::memory_order_acquire);
    if (ver == 0 || (ver == ioVersion && freqs.size() == (size_t) kDisplayPoints))
        return false;

    {
        const juce::SpinLock::ScopedLockType sl (freqLock_);
        freqs.assign (freqs_.begin(), freqs_.end());
    }
    ioVersion = ver;
    return true;
}
