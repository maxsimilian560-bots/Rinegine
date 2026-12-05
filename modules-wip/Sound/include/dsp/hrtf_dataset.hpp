#pragma once
/**
 * @file
 * @brief Внешние HRTF-датасеты: загрузчик измеренных HRIR и бинауральный
 * процессор со свёрткой. Формат RGHR v1 (little-endian, без внешних
 * зависимостей):
 *
 *   char     magic[4] = "RGHR"
 *   uint32   version = 1
 *   uint32   sample_rate          // частота HRIR (Гц)
 *   uint32   entry_count          // число направлений
 *   uint32   hrir_len             // кадров на ухо
 *   записи[entry_count]:
 *     float  azimuth              // радианы, 0 = прямо, плюс = справа
 *     float  elevation            // радианы, плюс = вверх
 *     float  hrir[hrir_len*2]     // L,R interleaved
 *
 * Процессор интерполирует два ближайших направления (обратные расстояния),
 * ресемплирует HRIR под частоту устройства при Init. Если датасет не
 * задан/пуст — fallback на параметрическую модель (ParametricHrtf).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /// Запись датасета: направление + HRIR двух ушей (interleaved L,R).
  struct HrtfEntry {
    float azimuth = 0;
    float elevation = 0;
    Kernel::Array<float> hrir;
  };

  /**
   * @brief Датасет измеренных HRTF/HRIR (формат RGHR v1).
   * Load — из файла (Kernel::File, бинарно), Parse — из памяти.
   */
  class HrtfDataset {
  public:
    /// Загрузить файл RGHR; false = не открыт/повреждён/неподдерживаем.
    bool Load(const Kernel::String& path) {
      Kernel::Stream s = Kernel::File::open(path.c_str(),
        Kernel::File::FLAG::READ | Kernel::File::FLAG::BINARY);
      if (Kernel::Flags::has(s.flags, Kernel::STREAM_ERROR)) return false;
      const int64_t sz = Kernel::File::size(s.handle);
      if (sz <= 0) { Kernel::File::close(s.handle); return false; }
      Kernel::Array<uint8_t> bytes;
      bytes.resize(static_cast<size_t>(sz));
      size_t done = 0;
      while (done < bytes.size()) {
        Kernel::StreamResult r = Kernel::File::read_raw(s.handle,
          bytes.data() + done, bytes.size() - done);
        if (!r.ok() || r.bytes == 0) break;
        done += r.bytes;
      }
      Kernel::File::close(s.handle);
      if (done != bytes.size()) return false;
      return Parse(bytes.data(), bytes.size());
    }

    /// Разобрать RGHR из памяти (с проверкой границ).
    bool Parse(const uint8_t* data, size_t size) {
      entries_.clear();
      rate_ = 0; hrir_len_ = 0;
      if (size < 20) return false;
      if (__builtin_memcmp(data, "RGHR", 4) != 0) return false;
      if (LeU32(data + 4) != 1) return false;
      const uint32_t rate = LeU32(data + 8);
      const uint32_t count = LeU32(data + 12);
      const uint32_t len = LeU32(data + 16);
      if (rate == 0 || count == 0 || len == 0 || len > 4096) return false;
      const size_t stride = 8 + static_cast<size_t>(len) * 2 * 4;
      if (size < 20 + static_cast<size_t>(count) * stride) return false;
      for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* e = data + 20 + static_cast<size_t>(i) * stride;
        HrtfEntry entry;
        entry.azimuth = LeF32(e);
        entry.elevation = LeF32(e + 4);
        entry.hrir.resize(static_cast<size_t>(len) * 2);
        for (size_t k = 0; k < entry.hrir.size(); ++k)
          entry.hrir[k] = LeF32(e + 8 + k * 4);
        entries_.push_back(Kernel::Util::move(entry));
      }
      rate_ = rate; hrir_len_ = len;
      return true;
    }

    bool Empty() const { return entries_.size() == 0; }
    uint32_t sample_rate() const { return rate_; }
    uint32_t hrir_len() const { return hrir_len_; }
    size_t count() const { return entries_.size(); }
    const HrtfEntry& at(size_t i) const { return entries_[i]; }

  private:
    Kernel::Array<HrtfEntry> entries_;
    uint32_t rate_ = 0;
    uint32_t hrir_len_ = 0;

    static uint32_t LeU32(const uint8_t* p) {
      return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8)
           | (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
    }
    static float LeF32(const uint8_t* p) {
      const uint32_t bits = LeU32(p);
      float f;
      __builtin_memcpy(&f, &bits, 4);
      return f;
    }
  };

  /**
   * @brief Бинауральный процессор на внешнем датасете: свёртка моно-входа
   * с интерполированной HRIR пары ближайших направлений. Без датасета —
   * параметрическая модель. Стерео-вход сводится в моно (точечный источник).
   */
  struct DatasetHrtf {
    const HrtfDataset* dataset = nullptr; ///< внешний датасет (не владеет)
    ParametricHrtf fallback;              ///< модель при отсутствии датасета
    float azimuth = 0, elev = 0;
    float rate = 48000.0f;
    bool ready = false;

    /// Подготовить свёртку под частоту устройства (ресемплинг HRIR).
    void Init(float sample_rate) {
      rate = sample_rate;
      fallback.Init(sample_rate);
      cache_.clear(); hist_.clear();
      len_ = 0; i1_ = i2_ = 0; w1_ = 1; w2_ = 0;
      ready = false;
      if (dataset == nullptr || dataset->Empty()) return;
      const float ratio = sample_rate / static_cast<float>(dataset->sample_rate());
      len_ = static_cast<uint32_t>(
        static_cast<float>(dataset->hrir_len()) * ratio + 0.5f);
      if (len_ == 0) len_ = 1;
      cache_.resize(dataset->count() * static_cast<size_t>(len_) * 2);
      for (size_t e = 0; e < dataset->count(); ++e) {
        const HrtfEntry& entry = dataset->at(e);
        for (uint32_t k = 0; k < len_; ++k) {
          const float src = static_cast<float>(k) / ratio;
          const size_t k0 = static_cast<size_t>(src);
          const float frac = src - static_cast<float>(k0);
          for (uint32_t ear = 0; ear < 2; ++ear) {
            const float a = entry.hrir[k0 * 2 + ear];
            const float b = (k0 + 1 < entry.hrir.size() / 2)
              ? entry.hrir[(k0 + 1) * 2 + ear] : a;
            cache_[(e * len_ + k) * 2 + ear] = Lerp(a, b, frac);
          }
        }
      }
      hist_.resize(len_);
      for (size_t k = 0; k < hist_.size(); ++k) hist_[k] = 0;
      pos_ = 0;
      ready = true;
      SetDirection(azimuth, elev);
    }

    /// Направление источника (радианы): выбор двух ближайших записей.
    void SetDirection(float az, float el) {
      azimuth = az; elev = el;
      if (!ready) { fallback.SetDirection(az, el); return; }
      size_t best = 0, second = 0;
      float d1 = 1e30f, d2 = 1e30f;
      for (size_t i = 0; i < dataset->count(); ++i) {
        const HrtfEntry& e = dataset->at(i);
        float daz = az - e.azimuth;
        while (daz > Pi) daz -= 2.0f * Pi;
        while (daz < -Pi) daz += 2.0f * Pi;
        const float del = el - e.elevation;
        const float dist = __builtin_sqrtf(daz * daz + del * del);
        if (dist < d1) { d2 = d1; second = best; d1 = dist; best = i; }
        else if (dist < d2) { d2 = dist; second = i; }
      }
      i1_ = best; i2_ = second;
      if (d1 <= 1e-6f || dataset->count() < 2) { w1_ = 1; w2_ = 0; }
      else { w1_ = d2 / (d1 + d2); w2_ = d1 / (d1 + d2); }
    }

    void Reset() {
      for (size_t k = 0; k < hist_.size(); ++k) hist_[k] = 0;
      pos_ = 0;
      fallback.Reset();
    }

    /// Inplace: стерео-вход → моно → бинауральный стерео (свёртка).
    void Process(float* io, uint32_t frames, uint32_t channels) {
      if (!ready) { fallback.Process(io, frames, channels); return; }
      const float* h1 = cache_.data() + i1_ * len_ * 2;
      const float* h2 = cache_.data() + i2_ * len_ * 2;
      for (uint32_t i = 0; i < frames; ++i) {
        const float mono = channels >= 2
          ? (io[i * channels] + io[i * channels + 1]) * 0.5f
          : io[i * channels];
        hist_[pos_] = mono;
        float ears[2] = { 0, 0 };
        for (uint32_t k = 0; k < len_; ++k) {
          const size_t idx = (pos_ + len_ - k) % len_;
          const float x = hist_[idx];
          ears[0] += (w1_ * h1[k * 2] + w2_ * h2[k * 2]) * x;
          ears[1] += (w1_ * h1[k * 2 + 1] + w2_ * h2[k * 2 + 1]) * x;
        }
        pos_ = (pos_ + 1) % len_;
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c)
          io[i * channels + c] = ears[c];
      }
    }

  private:
    Kernel::Array<float> cache_; ///< ресемплированные HRIR всех записей
    Kernel::Array<float> hist_;  ///< кольцо моно-истории (len_ кадров)
    uint32_t len_ = 0;           ///< тапов на ухо после ресемплинга
    size_t pos_ = 0;
    size_t i1_ = 0, i2_ = 0;     ///< ближайшие записи
    float w1_ = 1, w2_ = 0;      ///< веса обратных расстояний
  };

} // namespace Rinegine::Sound