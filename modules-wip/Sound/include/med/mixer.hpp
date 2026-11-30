#pragma once
/**
 * @file
 * @brief Микшер (средний уровень): пул голосов, realtime-ресемплинг
 * (Catmull-Rom), конвертация mono→stereo, цепочки эффектов на голос и
 * мастер-шину, soft-limit. Источники голоса: AudioClip (память),
 * Decoder (стриминг), RingBuffer (ручная подача ProSound).
 *
 * Потокобезопасность: SpinLock на compiler-atomics (без std); Mix
 * вызывается из потока бэкенда, параметры голосов меняются из основного
 * потока через сеттеры (короткие критические секции).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Спинлок на __atomic (без std).
  struct SpinLock {
    volatile unsigned char flag = 0;
    void Lock() { while (__atomic_test_and_set(&flag, __ATOMIC_ACQUIRE)) {} }
    void Unlock() { __atomic_clear(&flag, __ATOMIC_RELEASE); }
  };

  /**
   * @brief SPSC-кольцо float (один производитель, один потребитель):
   * ProSound.Push из основного потока, микшер читает из потока устройства.
   */
  struct RingBuffer {
    Kernel::Array<float> data; ///< capacity+1 ячеек
    volatile size_t head = 0;  ///< позиция записи
    volatile size_t tail = 0;  ///< позиция чтения

    /// Выделить кольцо на capacity сэмплов.
    void Init(size_t capacity) {
      data.resize(capacity + 1);
      __atomic_store_n(&head, 0, __ATOMIC_RELAXED);
      __atomic_store_n(&tail, 0, __ATOMIC_RELAXED);
    }

    /// Доступно для чтения (сэмплов).
    size_t Available() const {
      const size_t h = __atomic_load_n(&head, __ATOMIC_ACQUIRE);
      const size_t t = __atomic_load_n(&tail, __ATOMIC_ACQUIRE);
      const size_t n = data.size();
      return (h + n - t) % n;
    }

    /// Записать до n сэмплов; вернуть записанные (остаток отброшен).
    size_t Push(const float* src, size_t n) {
      const size_t cap = data.size();
      if (cap == 0) return 0;
      size_t h = __atomic_load_n(&head, __ATOMIC_RELAXED);
      const size_t t = __atomic_load_n(&tail, __ATOMIC_ACQUIRE);
      const size_t free = (t + cap - h - 1) % cap;
      if (n > free) n = free;
      for (size_t i = 0; i < n; ++i) {
        data[h] = src[i];
        h = (h + 1) % cap;
      }
      __atomic_store_n(&head, h, __ATOMIC_RELEASE);
      return n;
    }

    /// Прочитать до n сэмплов; вернуть прочитанные.
    size_t Pop(float* dst, size_t n) {
      const size_t cap = data.size();
      if (cap == 0) return 0;
      const size_t h = __atomic_load_n(&head, __ATOMIC_ACQUIRE);
      size_t t = __atomic_load_n(&tail, __ATOMIC_RELAXED);
      const size_t avail = (h + cap - t) % cap;
      if (n > avail) n = avail;
      for (size_t i = 0; i < n; ++i) {
        dst[i] = data[t];
        t = (t + 1) % cap;
      }
      __atomic_store_n(&tail, t, __ATOMIC_RELEASE);
      return n;
    }

    /// Сбросить кольцо.
    void Clear() {
      __atomic_store_n(&tail, __atomic_load_n(&head, __ATOMIC_RELAXED),
                       __ATOMIC_RELEASE);
    }
  };

  /// Описание запуска голоса (источник ровно один: clip/stream/raw).
  struct VoiceDesc {
    const AudioClip* clip = nullptr; ///< статический клип (не владеет)
    Decoder* stream = nullptr;       ///< стриминг (не владеет)
    RingBuffer* raw = nullptr;       ///< ручная подача (не владеет)
    double rate = 1;                 ///< src_rate/dev_rate * pitch * doppler
    float gain_l = 1, gain_r = 1;    ///< коэффициенты каналов
    bool loop = false;               ///< зациклить источник
    uint64_t start_delay = 0;        ///< кадров тишины перед стартом
    EffectChain* effects = nullptr;  ///< цепочка эффектов голоса
  };

  namespace detail {

    /// Catmull-Rom интерполяция (4 точки, frac в [0,1)).
    inline float Cubic(float y0, float y1, float y2, float y3, float frac) {
      return y1 + 0.5f * frac * (y2 - y0 + frac * (2 * y0 - 5 * y1 + 4 * y2 - y3
        + frac * (3 * (y1 - y2) + y3 - y0)));
    }

    /// Сэмпл канала с заворотом (loop) или зажимом (clamp) индекса.
    inline float SampleAt(const float* buf, uint32_t channels, uint64_t frames,
                          int64_t idx, uint32_t ch, bool loop) {
      if (frames == 0) return 0;
      if (loop) {
        idx %= static_cast<int64_t>(frames);
        if (idx < 0) idx += static_cast<int64_t>(frames);
      }
      else {
        if (idx < 0) idx = 0;
        if (idx >= static_cast<int64_t>(frames)) idx = static_cast<int64_t>(frames) - 1;
      }
      return buf[static_cast<size_t>(idx) * channels + ch];
    }

  } // namespace detail

  /// Голос микшера (внутреннее состояние; доступ через Mixer).
  struct Voice {
    bool active = false;
    const AudioClip* clip = nullptr;
    Decoder* stream = nullptr;
    RingBuffer* raw = nullptr;
    double pos = 0;        ///< дробный курсор чтения (кадры источника)
    double rate = 1;       ///< множитель частоты
    float gain[2] = { 1, 1 };
    bool loop = false;
    uint64_t start_delay = 0;
    EffectChain* effects = nullptr;
    uint64_t underruns = 0;         ///< нехватка данных (raw)
    Kernel::Array<float> src_buf;   ///< буфер источника (stream/raw)
    uint64_t src_frames = 0;        ///< кадров в src_buf
  };

  /**
   * @brief Стерео-микшер с пулом голосов (MaxVoices = 64).
   *
   * Mix(out, frames) вызывается устройством; результат — interleaved
   * float [-1,1] (ограничение). Offline-рендер (тесты/примеры) — тот же
   * Mix без устройства.
   */
  class Mixer {
  public:
    static constexpr uint32_t MaxVoices = 64;

    /// Подготовить микшер (частота устройства, период для буферов).
    void Init(uint32_t sample_rate, uint32_t period_frames = 256) {
      SpinLockGuard g(lock_);
      rate_ = sample_rate ? sample_rate : 48000;
      period_ = period_frames ? period_frames : 256;
      for (uint32_t i = 0; i < MaxVoices; ++i) voices_[i] = Voice();
      scratch_.resize(static_cast<size_t>(period_) * 2);
      accum_.resize(static_cast<size_t>(period_) * 2);
    }

    /// Запустить голос; вернуть id (0..MaxVoices-1) или -1 (нет слотов).
    int Play(const VoiceDesc& desc) {
      SpinLockGuard g(lock_);
      if (!desc.clip && !desc.stream && !desc.raw) return -1;
      for (uint32_t i = 0; i < MaxVoices; ++i) {
        Voice& v = voices_[i];
        if (v.active) continue;
        v = Voice();
        v.active = true;
        v.clip = desc.clip;
        v.stream = desc.stream;
        v.raw = desc.raw;
        v.rate = desc.rate > 0 ? desc.rate : 1;
        v.gain[0] = desc.gain_l;
        v.gain[1] = desc.gain_r;
        v.loop = desc.loop;
        v.start_delay = desc.start_delay;
        v.effects = desc.effects;
        return static_cast<int>(i);
      }
      return -1;
    }

    /// Остановить голос (id вне диапазона игнорируется).
    void Stop(int id) {
      SpinLockGuard g(lock_);
      if (id >= 0 && id < static_cast<int>(MaxVoices)) voices_[id].active = false;
    }

    /// Остановить все голоса.
    void StopAll() {
      SpinLockGuard g(lock_);
      for (uint32_t i = 0; i < MaxVoices; ++i) voices_[i].active = false;
    }

    /// Активен ли голос (естественный конец не-loop источника → false).
    bool IsActive(int id) {
      SpinLockGuard g(lock_);
      return id >= 0 && id < static_cast<int>(MaxVoices) && voices_[id].active;
    }

    /// Число активных голосов.
    uint32_t ActiveCount() {
      SpinLockGuard g(lock_);
      uint32_t n = 0;
      for (uint32_t i = 0; i < MaxVoices; ++i) if (voices_[i].active) ++n;
      return n;
    }

    /// Множитель частоты голоса (pitch * doppler * src_rate/dev_rate).
    void SetRate(int id, double rate) {
      SpinLockGuard g(lock_);
      if (id >= 0 && id < static_cast<int>(MaxVoices) && rate > 0)
        voices_[id].rate = rate;
    }

    /// Коэффициенты каналов голоса.
    void SetGain(int id, float l, float r) {
      SpinLockGuard g(lock_);
      if (id >= 0 && id < static_cast<int>(MaxVoices)) {
        voices_[id].gain[0] = l;
        voices_[id].gain[1] = r;
      }
    }

    /// Зацикливание голоса.
    void SetLoop(int id, bool loop) {
      SpinLockGuard g(lock_);
      if (id >= 0 && id < static_cast<int>(MaxVoices)) voices_[id].loop = loop;
    }

    /// Цепочка эффектов голоса.
    void SetEffects(int id, EffectChain* chain) {
      SpinLockGuard g(lock_);
      if (id >= 0 && id < static_cast<int>(MaxVoices)) voices_[id].effects = chain;
    }

    /// Счётчик нехватки данных (raw-голос).
    uint64_t Underruns(int id) {
      SpinLockGuard g(lock_);
      return (id >= 0 && id < static_cast<int>(MaxVoices)) ? voices_[id].underruns : 0;
    }

    /// Мастер-цепочка (после суммы голосов).
    void SetMasterChain(EffectChain* chain) {
      SpinLockGuard g(lock_);
      master_ = chain;
    }

    /// Мастер-громкость (до ограничения).
    void SetMasterGain(float gain) {
      SpinLockGuard g(lock_);
      master_gain_ = gain;
    }

    uint32_t SampleRate() const { return rate_; }
    uint32_t PeriodFrames() const { return period_; }

    /**
     * @brief Смикшировать frames кадров в out (interleaved float, стерео).
     * Вызывается из потока устройства либо напрямую (offline).
     */
    void Mix(float* out, uint32_t frames) {
      SpinLockGuard g(lock_);
      if (frames == 0) return;
      if (accum_.size() < static_cast<size_t>(frames) * 2)
        accum_.resize(static_cast<size_t>(frames) * 2);
      if (scratch_.size() < static_cast<size_t>(frames) * 2)
        scratch_.resize(static_cast<size_t>(frames) * 2);
      for (size_t i = 0; i < static_cast<size_t>(frames) * 2; ++i) accum_[i] = 0;

      for (uint32_t vi = 0; vi < MaxVoices; ++vi) {
        Voice& v = voices_[vi];
        if (!v.active) continue;

        uint32_t done = 0;
        if (v.start_delay > 0) {
          const uint64_t silence = v.start_delay < frames ? v.start_delay : frames;
          for (uint64_t i = 0; i < silence * 2; ++i) scratch_[i] = 0;
          done = static_cast<uint32_t>(silence);
          v.start_delay -= silence;
        }
        if (done < frames) {
          float* dst = scratch_.data() + static_cast<size_t>(done) * 2;
          const uint32_t produced = RenderVoice(v, dst, frames - done);
          for (size_t i = static_cast<size_t>(done + produced) * 2;
               i < static_cast<size_t>(frames) * 2; ++i)
            scratch_[i] = 0;
          if (v.effects)
            v.effects->Process(dst, produced, 2, rate_);
        }
        for (uint32_t i = 0; i < frames; ++i) {
          accum_[i * 2]     += scratch_[i * 2]     * v.gain[0];
          accum_[i * 2 + 1] += scratch_[i * 2 + 1] * v.gain[1];
        }
      }

      if (master_) master_->Process(accum_.data(), frames, 2, rate_);
      for (uint32_t i = 0; i < frames; ++i) {
        out[i * 2]     = Clamp(accum_[i * 2]     * master_gain_, -1.0f, 1.0f);
        out[i * 2 + 1] = Clamp(accum_[i * 2 + 1] * master_gain_, -1.0f, 1.0f);
      }
    }

  private:
    /// RAII-страж спинлока.
    struct SpinLockGuard {
      SpinLock& l;
      explicit SpinLockGuard(SpinLock& lock) : l(lock) { l.Lock(); }
      ~SpinLockGuard() { l.Unlock(); }
    };

    /**
     * @brief Отрендерить голос в dst (стерео). Вернуть произведённые кадры
     * (меньше frames при естественном конце не-loop источника).
     */
    uint32_t RenderVoice(Voice& v, float* dst, uint32_t frames) {
      if (v.clip) return RenderClip(v, dst, frames);
      return RenderSequential(v, dst, frames);
    }

    /// Клип в памяти: произвольный доступ с заворотом/зажимом.
    uint32_t RenderClip(Voice& v, float* dst, uint32_t frames) {
      const uint64_t fc = v.clip->FrameCount();
      if (fc == 0) { v.active = false; return 0; }
      const uint32_t ch = v.clip->channels;
      const float* src = v.clip->samples.data();
      uint32_t produced = 0;
      for (uint32_t i = 0; i < frames; ++i) {
        const double t = v.pos + i * v.rate;
        if (!v.loop && t >= static_cast<double>(fc)) break;
        const int64_t idx = static_cast<int64_t>(t);
        const float frac = static_cast<float>(t - static_cast<double>(idx));
        if (ch == 1) {
          const float s = detail::Cubic(
            detail::SampleAt(src, 1, fc, idx - 1, 0, v.loop),
            detail::SampleAt(src, 1, fc, idx,     0, v.loop),
            detail::SampleAt(src, 1, fc, idx + 1, 0, v.loop),
            detail::SampleAt(src, 1, fc, idx + 2, 0, v.loop), frac);
          dst[i * 2] = s;
          dst[i * 2 + 1] = s;
        }
        else {
          for (uint32_t c = 0; c < 2; ++c)
            dst[i * 2 + c] = detail::Cubic(
              detail::SampleAt(src, ch, fc, idx - 1, c, v.loop),
              detail::SampleAt(src, ch, fc, idx,     c, v.loop),
              detail::SampleAt(src, ch, fc, idx + 1, c, v.loop),
              detail::SampleAt(src, ch, fc, idx + 2, c, v.loop), frac);
        }
        ++produced;
      }
      v.pos += produced * v.rate;
      if (!v.loop && v.pos >= static_cast<double>(fc)) {
        v.active = false;
        v.pos = 0;
      }
      else if (v.loop && fc > 0) {
        // курсор держим в пределах клипа (точность double)
        const double wrap = static_cast<double>(fc);
        while (v.pos >= wrap) v.pos -= wrap;
      }
      return produced;
    }

    /// Стриминг/raw: последовательный источник с carry-буфером.
    uint32_t RenderSequential(Voice& v, float* dst, uint32_t frames) {
      const uint32_t ch = v.stream ? v.stream->channels() : 2;
      // Сколько кадров источника нужно (Catmull-Rom: idx-1..idx+2).
      const uint64_t needed =
        static_cast<uint64_t>(v.pos + (frames - 1) * v.rate) + 3;
      EnsureSource(v, needed, ch);

      uint32_t produced = 0;
      for (uint32_t i = 0; i < frames; ++i) {
        const double t = v.pos + i * v.rate;
        if (t + 2 >= static_cast<double>(v.src_frames)) break;
        const int64_t idx = static_cast<int64_t>(t);
        const float frac = static_cast<float>(t - static_cast<double>(idx));
        if (ch == 1) {
          const float s = detail::Cubic(
            detail::SampleAt(v.src_buf.data(), 1, v.src_frames, idx - 1, 0, false),
            detail::SampleAt(v.src_buf.data(), 1, v.src_frames, idx,     0, false),
            detail::SampleAt(v.src_buf.data(), 1, v.src_frames, idx + 1, 0, false),
            detail::SampleAt(v.src_buf.data(), 1, v.src_frames, idx + 2, 0, false), frac);
          dst[i * 2] = s;
          dst[i * 2 + 1] = s;
        }
        else {
          for (uint32_t c = 0; c < 2; ++c)
            dst[i * 2 + c] = detail::Cubic(
              detail::SampleAt(v.src_buf.data(), ch, v.src_frames, idx - 1, c, false),
              detail::SampleAt(v.src_buf.data(), ch, v.src_frames, idx,     c, false),
              detail::SampleAt(v.src_buf.data(), ch, v.src_frames, idx + 1, c, false),
              detail::SampleAt(v.src_buf.data(), ch, v.src_frames, idx + 2, c, false), frac);
        }
        ++produced;
      }

      // Carry: оставляем непотреблённый хвост, курсор — дробная часть.
      const double consumed = v.pos + produced * v.rate;
      const uint64_t keep_from = static_cast<uint64_t>(consumed);
      if (keep_from > 0 && keep_from <= v.src_frames) {
        const uint64_t keep = v.src_frames - keep_from;
        if (keep > 0)
          __builtin_memmove(v.src_buf.data(),
            v.src_buf.data() + keep_from * ch, keep * ch * sizeof(float));
        v.src_frames = keep;
        v.src_buf.resize(static_cast<size_t>(keep) * ch);
      }
      else if (keep_from > v.src_frames) {
        v.src_frames = 0;
        v.src_buf.clear();
      }
      v.pos = consumed - static_cast<double>(keep_from);

      if (produced < frames) {
        if (v.raw) {
          // raw-голос живёт дальше (нехватка = тишина), курсор не сбрасываем
        }
        else if (!v.loop) {
          v.active = false;
          v.pos = 0;
          v.src_frames = 0;
          v.src_buf.clear();
        }
      }
      return produced;
    }

    /// Дозаполнить src_buf до needed кадров (stream: Read+луп, raw: Pop).
    void EnsureSource(Voice& v, uint64_t needed, uint32_t ch) {
      if (v.src_frames >= needed) return;
      if (v.raw) {
        const uint64_t want = needed - v.src_frames;
        const size_t old = static_cast<size_t>(v.src_frames) * ch;
        v.src_buf.resize(static_cast<size_t>(needed) * ch);
        const size_t got = v.raw->Pop(v.src_buf.data() + old,
          static_cast<size_t>(want) * ch);
        if (got < want * ch) {
          ++v.underruns;
          for (size_t i = old + got; i < v.src_buf.size(); ++i) v.src_buf[i] = 0;
        }
        v.src_frames = needed;
        return;
      }
      // stream
      Kernel::Array<float> tmp;
      uint32_t seek_attempts = 0;
      while (v.src_frames < needed) {
        const uint64_t want = needed - v.src_frames;
        const uint32_t chunk = want > 4096 ? 4096 : static_cast<uint32_t>(want);
        tmp.resize(static_cast<size_t>(chunk) * ch);
        const uint32_t got = v.stream->Read(tmp.data(), chunk);
        if (got > 0) {
          const size_t old = static_cast<size_t>(v.src_frames) * ch;
          v.src_buf.resize(old + static_cast<size_t>(got) * ch);
          __builtin_memcpy(v.src_buf.data() + old, tmp.data(),
            static_cast<size_t>(got) * ch * sizeof(float));
          v.src_frames += got;
          seek_attempts = 0;
          continue;
        }
        if (v.loop && seek_attempts < 2 && v.stream->Seek(0)) {
          ++seek_attempts;
          continue;
        }
        break; // EOF (или пустой луп)
      }
    }

    Voice voices_[MaxVoices];
    Kernel::Array<float> scratch_; ///< стерео-буфер голоса
    Kernel::Array<float> accum_;   ///< сумма голосов
    EffectChain* master_ = nullptr;
    float master_gain_ = 1;
    uint32_t rate_ = 48000;
    uint32_t period_ = 256;
    SpinLock lock_;
  };

} // namespace Rinegine::Sound