#pragma once
/**
 * @file
 * @brief SoundFont 2 (SF2, RIFF 'sfbk'): парсер пресетов/инструментов/зон/
 * сэмплов и построение зон рендера для синтезатора. Без std.
 *
 * Поддержанный subset (документирован):
 *  - sdta/smpl (16-bit PCM); sm24 игнорируется;
 *  - phdr/pbag/pgen/inst/ibag/igen/shdr; глобальные зоны пресета и
 *    инструмента; диапазоны keyRange/velRange;
 *  - генераторы: startAddrsOffset(0), endAddrsOffset(1),
 *    startloopAddrsOffset(2), endloopAddrsOffset(3), coarseTune(4),
 *    fineTune(5), pan(17), volEnv attack/hold/decay/sustain/release
 *    (34..38), instrument(41), keyRange(43), velRange(44),
 *    initialAttenuation(48), sampleID(53), sampleModes(54),
 *    overridingRootKey(58);
 *  - пресетные генераторы относительные: offsets/attenuation/pan/coarse/
 *    fine складываются, env/root/modes перекрывают;
 *  - модуляторы (pmod/imod) игнорируются.
 *
 * Указатели Sf2RenderZone::data ссылаются на внутренний буфер сэмплов и
 * живут, пока жив SoundFont (после Load/Parse буфер не меняется).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  /// Заголовок сэмпла SF2 (shdr).
  struct Sf2Sample {
    uint32_t start = 0, end = 0;
    uint32_t loop_start = 0, loop_end = 0;
    uint32_t rate = 44100;
    uint8_t root = 60;      ///< originalKey
    int8_t correction = 0;  ///< cents
    uint16_t type = 0;      ///< 1 mono, 2 right, 4 left, 0x8000 ROM
  };

  /// Зона SF2 (пресетная или инструментальная); Unset = генератор не задан.
  struct Sf2Zone {
    static constexpr int Unset = -32768;
    int sample = -1;      ///< индекс shdr (инструментальная зона)
    int instrument = -1;  ///< индекс inst (пресетная зона)
    int key_lo = 0, key_hi = 127;
    int vel_lo = 0, vel_hi = 127;
    int coarse = Unset, fine = Unset, root = Unset;
    int attenuation = Unset; ///< centibels (0.1 dB)
    int pan = Unset;         ///< 0.1%: -500..500
    int attack = Unset, hold = Unset, decay = Unset;
    int sustain = Unset;     ///< centibels ослабления sustain
    int release = Unset;
    int modes = Unset;       ///< 0 no-loop, 1 loop, 3 loop+release
    int start_off = 0, end_off = 0, loop_start_off = 0, loop_end_off = 0;
  };

  /// Инструмент SF2: глобальная зона + зоны сэмплов.
  struct Sf2Instrument {
    Kernel::String name;
    Sf2Zone global;
    Kernel::Array<Sf2Zone> zones;
  };

  /// Пресет SF2: банк/program + глобальная зона + зоны инструментов.
  struct Sf2Preset {
    uint16_t bank = 0, program = 0;
    Kernel::String name;
    Sf2Zone global;
    Kernel::Array<Sf2Zone> zones; ///< zone.instrument — индекс инструмента
  };

  /// Зона рендера: всё, что нужно голосу синтезатора (сэмплы + огибающая).
  struct Sf2RenderZone {
    const int16_t* data = nullptr; ///< PCM (внутренний буфер SoundFont)
    uint32_t start = 0, end = 0;
    uint32_t loop_start = 0, loop_end = 0;
    uint32_t rate = 44100;
    int root = 60;         ///< MIDI-нота исходной высоты
    int coarse = 0;        ///< полутоны
    int fine = 0;          ///< центы (включая correction сэмпла)
    float attenuation_db = 0; ///< initialAttenuation (dB >= 0)
    float pan = 0;         ///< -0.5..0.5
    float attack_s = 0.001f, hold_s = 0.001f, decay_s = 0.001f;
    float sustain_level = 1.0f; ///< 0..1
    float release_s = 0.001f;
    uint16_t modes = 0;    ///< 0 one-shot, 1 loop, 3 loop+release
  };

  /**
   * @brief Разобранный SoundFont 2. Load — из файла, Parse — из памяти.
   * ZonesFor(preset, key, vel) строит зоны рендера для синтезатора.
   */
  class SoundFont {
  public:
    /// Загрузить .sf2 из файла (бинарно, Kernel::File).
    bool Load(const Kernel::String& path) {
      Kernel::Array<uint8_t> bytes;
      if (!LoadBinaryFile(path, bytes)) return false;
      return Parse(bytes.data(), bytes.size());
    }

    /// Разобрать SF2 из памяти (с проверкой границ).
    bool Parse(const uint8_t* data, size_t size) {
      samples_.clear(); shdr_.clear(); inst_.clear(); presets_.clear();
      if (size < 12) return false;
      if (__builtin_memcmp(data, "RIFF", 4) != 0) return false;
      if (__builtin_memcmp(data + 8, "sfbk", 4) != 0) return false;
      const uint8_t* smpl = nullptr; size_t smpl_size = 0;
      Chunk phdr{}, pbag{}, pgen{}, inst{}, ibag{}, igen{}, shdr{};
      size_t off = 12;
      while (off + 8 <= size) {
        const uint32_t len = LeU32(data + off + 4);
        const size_t body = off + 8;
        if (body + len > size) return false;
        if (__builtin_memcmp(data + off, "LIST", 4) == 0 && len >= 4) {
          const uint8_t* list = data + body;
          const size_t list_size = len - 4;
          const uint8_t* type = list;
          if (__builtin_memcmp(type, "sdta", 4) == 0) {
            ForEachChunk(list + 4, list_size, [&](const char* id, const uint8_t* p, size_t n) {
              if (__builtin_memcmp(id, "smpl", 4) == 0) { smpl = p; smpl_size = n; }
            });
          }
          else if (__builtin_memcmp(type, "pdta", 4) == 0) {
            ForEachChunk(list + 4, list_size, [&](const char* id, const uint8_t* p, size_t n) {
              if (__builtin_memcmp(id, "phdr", 4) == 0) phdr = { p, n };
              else if (__builtin_memcmp(id, "pbag", 4) == 0) pbag = { p, n };
              else if (__builtin_memcmp(id, "pgen", 4) == 0) pgen = { p, n };
              else if (__builtin_memcmp(id, "inst", 4) == 0) inst = { p, n };
              else if (__builtin_memcmp(id, "ibag", 4) == 0) ibag = { p, n };
              else if (__builtin_memcmp(id, "igen", 4) == 0) igen = { p, n };
              else if (__builtin_memcmp(id, "shdr", 4) == 0) shdr = { p, n };
            });
          }
        }
        off = body + len + (len & 1);
      }
      if (smpl == nullptr || smpl_size < 2) return false;
      if (!phdr.p || !pbag.p || !pgen.p || !inst.p || !ibag.p || !igen.p || !shdr.p)
        return false;
      if (shdr.n % 46 != 0 || shdr.n < 46 * 2) return false;
      if (phdr.n % 38 != 0 || phdr.n < 38 * 2) return false;
      if (inst.n % 22 != 0 || inst.n < 22 * 2) return false;
      if (pbag.n % 4 != 0 || ibag.n % 4 != 0) return false;
      if (pgen.n % 4 != 0 || igen.n % 4 != 0) return false;

      samples_.resize(smpl_size / 2);
      for (size_t i = 0; i < samples_.size(); ++i)
        samples_[i] = static_cast<int16_t>(LeU16(smpl + i * 2));

      const size_t shdr_count = shdr.n / 46 - 1; // последняя — EOS
      for (size_t i = 0; i < shdr_count; ++i) {
        const uint8_t* p = shdr.p + i * 46;
        Sf2Sample s;
        s.start = LeU32(p + 20);
        s.end = LeU32(p + 24);
        s.loop_start = LeU32(p + 28);
        s.loop_end = LeU32(p + 32);
        s.rate = LeU32(p + 36);
        s.root = p[40];
        s.correction = static_cast<int8_t>(p[41]);
        s.type = LeU16(p + 44);
        if (s.end > samples_.size() || s.start > s.end || s.rate == 0) return false;
        shdr_.push_back(s);
      }

      if (!BuildInstruments(inst, ibag, igen)) return false;
      if (!BuildPresets(phdr, pbag, pgen)) return false;
      return presets_.size() > 0;
    }

    /// Пресет по банку/program; fallback — банк 0 с тем же program.
    const Sf2Preset* FindPreset(uint16_t bank, uint16_t program) const {
      const Sf2Preset* fallback = nullptr;
      for (size_t i = 0; i < presets_.size(); ++i) {
        if (presets_[i].program != program) continue;
        if (presets_[i].bank == bank) return &presets_[i];
        if (presets_[i].bank == 0 && fallback == nullptr) fallback = &presets_[i];
      }
      return fallback;
    }

    size_t preset_count() const { return presets_.size(); }
    const Sf2Preset& preset(size_t i) const { return presets_[i]; }
    size_t sample_count() const { return shdr_.size(); }
    size_t pcm_samples() const { return samples_.size(); }

    /**
     * @brief Зоны рендера для (preset, key, vel): пересечение диапазонов,
     * слияние глобальных/пресетных генераторов, пересчёт в физические
     * величины (секунды огибающей, dB, сэмпловые границы).
     */
    void ZonesFor(const Sf2Preset& preset, uint8_t key, uint8_t vel,
                  Kernel::Array<Sf2RenderZone>& out) const {
      out.clear();
      for (size_t zi = 0; zi < preset.zones.size(); ++zi) {
        const Sf2Zone& pz = preset.zones[zi];
        if (pz.instrument < 0 || static_cast<size_t>(pz.instrument) >= inst_.size())
          continue;
        const Sf2Instrument& inst = inst_[static_cast<size_t>(pz.instrument)];
        for (size_t k = 0; k < inst.zones.size(); ++k) {
          Sf2Zone z = inst.zones[k];
          MergeZone(inst.global, z);
          MergeZone(preset.global, z);
          MergeZone(pz, z);
          if (key < z.key_lo || key > z.key_hi) continue;
          if (vel < z.vel_lo || vel > z.vel_hi) continue;
          if (z.sample < 0 || static_cast<size_t>(z.sample) >= shdr_.size()) continue;
          out.push_back(MakeRenderZone(z, shdr_[static_cast<size_t>(z.sample)]));
        }
      }
    }

  private:
    struct Chunk { const uint8_t* p = nullptr; size_t n = 0; };
    Kernel::Array<int16_t> samples_;
    Kernel::Array<Sf2Sample> shdr_;
    Kernel::Array<Sf2Instrument> inst_;
    Kernel::Array<Sf2Preset> presets_;

    static uint16_t LeU16(const uint8_t* p) {
      return static_cast<uint16_t>(p[0] | (p[1] << 8));
    }
    static int16_t LeI16(const uint8_t* p) {
      return static_cast<int16_t>(LeU16(p));
    }
    static uint32_t LeU32(const uint8_t* p) {
      return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8)
           | (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
    }

    template <class F>
    static void ForEachChunk(const uint8_t* data, size_t size, F f) {
      size_t off = 0;
      while (off + 8 <= size) {
        const uint32_t len = LeU32(data + off + 4);
        const size_t body = off + 8;
        if (body + len > size) return;
        f(reinterpret_cast<const char*>(data + off), data + body, len);
        off = body + len + (len & 1);
      }
    }

    /// Генераторы зоны [gen_begin, gen_end) → Sf2Zone.
    static void ApplyGens(Sf2Zone& z, const uint8_t* gens, size_t count) {
      for (size_t i = 0; i < count; ++i) {
        const uint16_t oper = LeU16(gens + i * 4);
        const int16_t amount = LeI16(gens + i * 4 + 2);
        switch (oper) {
          case 0: z.start_off += amount; break;
          case 1: z.end_off += amount; break;
          case 2: z.loop_start_off += amount; break;
          case 3: z.loop_end_off += amount; break;
          case 4: z.coarse = amount; break;
          case 5: z.fine = amount; break;
          case 17: z.pan = amount; break;
          case 34: z.attack = amount; break;
          case 35: z.hold = amount; break;
          case 36: z.decay = amount; break;
          case 37: z.sustain = amount; break;
          case 38: z.release = amount; break;
          case 41: z.instrument = amount; break;
          case 43: z.key_lo = amount & 0xFF; z.key_hi = (amount >> 8) & 0xFF; break;
          case 44: z.vel_lo = amount & 0xFF; z.vel_hi = (amount >> 8) & 0xFF; break;
          case 48: z.attenuation = amount; break;
          case 53: z.sample = amount; break;
          case 54: z.modes = amount; break;
          case 58: z.root = amount; break;
          default: break; // неподдержанные генераторы/модуляторы игнорируются
        }
      }
    }

    /// Пресетный генератор поверх инструментального (относительные поля).
    static void MergeZone(const Sf2Zone& over, Sf2Zone& base) {
      const auto add_gen = [](int over_val, int base_val) {
        return over_val == Sf2Zone::Unset ? base_val
          : (base_val == Sf2Zone::Unset ? over_val : base_val + over_val);
      };
      base.coarse = add_gen(over.coarse, base.coarse);
      base.fine = add_gen(over.fine, base.fine);
      base.attenuation = add_gen(over.attenuation, base.attenuation);
      if (over.pan != Sf2Zone::Unset) {
        const int p = add_gen(over.pan, base.pan);
        base.pan = p < -500 ? -500 : (p > 500 ? 500 : p);
      }
      if (over.root != Sf2Zone::Unset) base.root = over.root;
      if (over.attack != Sf2Zone::Unset) base.attack = over.attack;
      if (over.hold != Sf2Zone::Unset) base.hold = over.hold;
      if (over.decay != Sf2Zone::Unset) base.decay = over.decay;
      if (over.sustain != Sf2Zone::Unset) base.sustain = over.sustain;
      if (over.release != Sf2Zone::Unset) base.release = over.release;
      if (over.modes != Sf2Zone::Unset) base.modes = over.modes;
      base.start_off += over.start_off;
      base.end_off += over.end_off;
      base.loop_start_off += over.loop_start_off;
      base.loop_end_off += over.loop_end_off;
      if (over.key_lo > base.key_lo) base.key_lo = over.key_lo;
      if (over.key_hi < base.key_hi) base.key_hi = over.key_hi;
      if (over.vel_lo > base.vel_lo) base.vel_lo = over.vel_lo;
      if (over.vel_hi < base.vel_hi) base.vel_hi = over.vel_hi;
    }

    /// timecents → секунды (2^(tc/1200)), диапазон SF2 [-12000, 8000].
    static float TcToSeconds(int tc) {
      if (tc == Sf2Zone::Unset) tc = -12000;
      if (tc < -12000) tc = -12000;
      if (tc > 8000) tc = 8000;
      return __builtin_powf(2.0f, static_cast<float>(tc) / 1200.0f);
    }

    Sf2RenderZone MakeRenderZone(const Sf2Zone& z, const Sf2Sample& s) const {
      Sf2RenderZone r;
      r.data = samples_.data();
      const int64_t total = static_cast<int64_t>(samples_.size());
      int64_t start = static_cast<int64_t>(s.start) + z.start_off;
      int64_t end = static_cast<int64_t>(s.end) + z.end_off;
      if (start < 0) start = 0;
      if (end > total) end = total;
      if (end < start) end = start;
      r.start = static_cast<uint32_t>(start);
      r.end = static_cast<uint32_t>(end);
      int64_t ls = static_cast<int64_t>(s.loop_start) + z.loop_start_off;
      int64_t le = static_cast<int64_t>(s.loop_end) + z.loop_end_off;
      if (ls < start) ls = start;
      if (le > end) le = end;
      r.loop_start = static_cast<uint32_t>(ls);
      r.loop_end = static_cast<uint32_t>(le);
      r.rate = s.rate;
      r.root = z.root != Sf2Zone::Unset ? z.root : s.root;
      r.coarse = z.coarse != Sf2Zone::Unset ? z.coarse : 0;
      r.fine = (z.fine != Sf2Zone::Unset ? z.fine : 0) + s.correction;
      r.attenuation_db = (z.attenuation != Sf2Zone::Unset ? z.attenuation : 0) / 10.0f;
      r.pan = Clamp((z.pan != Sf2Zone::Unset ? z.pan : 0) / 1000.0f, -0.5f, 0.5f);
      r.attack_s = TcToSeconds(z.attack);
      r.hold_s = TcToSeconds(z.hold);
      r.decay_s = TcToSeconds(z.decay);
      const int sustain = z.sustain != Sf2Zone::Unset ? z.sustain : 0;
      r.sustain_level = Clamp(__builtin_powf(10.0f, -static_cast<float>(sustain) / 200.0f), 0.0f, 1.0f);
      r.release_s = TcToSeconds(z.release);
      r.modes = static_cast<uint16_t>(z.modes != Sf2Zone::Unset ? z.modes : 0);
      if (r.loop_end <= r.loop_start || r.loop_end > r.end) r.modes = 0;
      return r;
    }

    bool BuildInstruments(const Chunk& inst, const Chunk& ibag, const Chunk& igen) {
      const size_t inst_count = inst.n / 22 - 1; // последняя — терминальная
      const size_t bag_count = ibag.n / 4;
      const size_t gen_count = igen.n / 4;
      for (size_t i = 0; i < inst_count; ++i) {
        const uint8_t* p = inst.p + i * 22;
        Sf2Instrument in;
        in.name = Name20(p);
        const size_t bag_begin = LeU16(p + 20);
        const size_t bag_end = LeU16(inst.p + (i + 1) * 22 + 20);
        if (bag_begin > bag_end || bag_end > bag_count) return false;
        bool first = true;
        for (size_t b = bag_begin; b < bag_end; ++b) {
          const size_t gen_begin = LeU16(ibag.p + b * 4);
          const size_t gen_end = b + 1 < bag_count
            ? LeU16(ibag.p + (b + 1) * 4) : gen_count;
          if (gen_begin > gen_end || gen_end > gen_count) return false;
          Sf2Zone z;
          ApplyGens(z, igen.p + gen_begin * 4, gen_end - gen_begin);
          if (first && z.sample < 0) { in.global = z; } // глобальная зона
          else if (z.sample >= 0) { in.zones.push_back(z); }
          first = false;
        }
        inst_.push_back(Kernel::Util::move(in));
      }
      return true;
    }

    bool BuildPresets(const Chunk& phdr, const Chunk& pbag, const Chunk& pgen) {
      const size_t preset_count = phdr.n / 38 - 1;
      const size_t bag_count = pbag.n / 4;
      const size_t gen_count = pgen.n / 4;
      for (size_t i = 0; i < preset_count; ++i) {
        const uint8_t* p = phdr.p + i * 38;
        Sf2Preset pr;
        pr.name = Name20(p);
        pr.program = LeU16(p + 20);
        pr.bank = LeU16(p + 22);
        const size_t bag_begin = LeU16(p + 24);
        const size_t bag_end = LeU16(phdr.p + (i + 1) * 38 + 24);
        if (bag_begin > bag_end || bag_end > bag_count) return false;
        bool first = true;
        for (size_t b = bag_begin; b < bag_end; ++b) {
          const size_t gen_begin = LeU16(pbag.p + b * 4);
          const size_t gen_end = b + 1 < bag_count
            ? LeU16(pbag.p + (b + 1) * 4) : gen_count;
          if (gen_begin > gen_end || gen_end > gen_count) return false;
          Sf2Zone z;
          ApplyGens(z, pgen.p + gen_begin * 4, gen_end - gen_begin);
          if (first && z.instrument < 0) { pr.global = z; }
          else if (z.instrument >= 0) { pr.zones.push_back(z); }
          first = false;
        }
        presets_.push_back(Kernel::Util::move(pr));
      }
      return true;
    }

    /// Имя SF2: char[20], не обязано быть NUL-терминированным.
    static Kernel::String Name20(const uint8_t* p) {
      size_t n = 0;
      while (n < 20 && p[n] != 0) ++n;
      return Kernel::String(reinterpret_cast<const char*>(p),
                            reinterpret_cast<const char*>(p) + n);
    }
  };

} // namespace Rinegine::Sound