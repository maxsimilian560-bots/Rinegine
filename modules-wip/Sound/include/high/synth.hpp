#pragma once
/**
 * @file
 * @brief MIDI-синтезатор на SoundFont 2: пул голосов (32), ADSR-огибающая
 * зоны, лупы, pitch bend, sustain-педаль, громкость канала, voice stealing.
 * Offline-рендер (Render) и проигрывание MIDI-файла (MidiSequence); живая
 * подача в микшер — через ProSound (пример pro_sound). Без std.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /**
   * @brief Синтезатор: NoteOn/NoteOff/ProgramChange/ControlChange/PitchBend
   * + аддитивный Render в interleaved float. SoundFont не владеет.
   */
  class Synth {
  public:
    static constexpr uint32_t MaxVoices = 32;

    /// Подготовить синтезатор (font может быть nullptr — тогда тишина).
    void Init(SoundFont* font, float rate) {
      font_ = font;
      rate_ = rate > 0 ? rate : 48000.0f;
      for (uint32_t i = 0; i < MaxVoices; ++i) voices_[i] = Voice{};
      for (uint32_t c = 0; c < 16; ++c) {
        program_[c] = 0; bank_[c] = 0; bend_[c] = 0;
        volume_[c] = 1.0f; sustain_[c] = false;
      }
      age_ = 0;
    }

    /// Нота: velocity 0 эквивалентен NoteOff (конвенция MIDI).
    void NoteOn(uint8_t channel, uint8_t key, uint8_t vel) {
      if (vel == 0) { NoteOff(channel, key); return; }
      if (font_ == nullptr || channel >= 16) return;
      const Sf2Preset* preset = font_->FindPreset(bank_[channel], program_[channel]);
      if (preset == nullptr) return;
      font_->ZonesFor(*preset, key, vel, zones_buf_);
      for (size_t i = 0; i < zones_buf_.size(); ++i)
        StartVoice(channel, key, vel, zones_buf_[i]);
    }

    /// Отпустить ноту (с учётом sustain-педали).
    void NoteOff(uint8_t channel, uint8_t key) {
      for (uint32_t i = 0; i < MaxVoices; ++i) {
        Voice& v = voices_[i];
        if (v.active && v.channel == channel && v.key == key && v.stage < 4) {
          if (sustain_[channel]) v.sustained = true;
          else ReleaseVoice(v);
        }
      }
    }

    void ProgramChange(uint8_t channel, uint8_t program) {
      if (channel < 16) program_[channel] = program;
    }

    /// CC: 0 bank select, 7 volume, 64 sustain, 120/123 all notes off.
    void ControlChange(uint8_t channel, uint8_t controller, uint8_t value) {
      if (channel >= 16) return;
      switch (controller) {
        case 0: bank_[channel] = value; break;
        case 7: volume_[channel] = static_cast<float>(value) / 127.0f; break;
        case 64:
          sustain_[channel] = value >= 64;
          if (!sustain_[channel]) {
            for (uint32_t i = 0; i < MaxVoices; ++i) {
              Voice& v = voices_[i];
              if (v.active && v.channel == channel && v.sustained) {
                v.sustained = false;
                ReleaseVoice(v);
              }
            }
          }
          break;
        case 120: case 123:
          for (uint32_t i = 0; i < MaxVoices; ++i) {
            Voice& v = voices_[i];
            if (v.active && v.channel == channel) v.active = false;
          }
          break;
        default: break;
      }
    }

    /// Pitch bend: 14 бит, центр 8192, диапазон ±2 полутона.
    void PitchBend(uint8_t channel, uint8_t lsb, uint8_t msb) {
      if (channel >= 16) return;
      const int raw = (static_cast<int>(msb) << 7) | lsb;
      bend_[channel] = static_cast<float>(raw - 8192) / 8192.0f * 2.0f;
    }

    /// Погасить все голоса немедленно.
    void AllNotesOff() {
      for (uint32_t i = 0; i < MaxVoices; ++i) voices_[i].active = false;
    }

    uint32_t ActiveVoices() const {
      uint32_t n = 0;
      for (uint32_t i = 0; i < MaxVoices; ++i) if (voices_[i].active) ++n;
      return n;
    }

    /// Аддитивный рендер frames кадров (out не очищается).
    void Render(float* out, uint32_t frames, uint32_t channels) {
      const float dt = 1.0f / rate_;
      for (uint32_t i = 0; i < frames; ++i) {
        float acc[MaxChannels] = { 0, 0 };
        for (uint32_t vi = 0; vi < MaxVoices; ++vi) {
          Voice& v = voices_[vi];
          if (!v.active) continue;
          // Bend действует и на звучащие голоса (пересчёт только при смене).
          if (bend_[v.channel] != v.last_bend) {
            v.last_bend = bend_[v.channel];
            v.step = __builtin_powf(2.0f, (v.base_semitones + v.last_bend) / 12.0f)
              * (static_cast<double>(v.zone.rate) / rate_);
            if (v.step <= 0) v.step = 1e-6;
          }
          const float s = SampleVoice(v);
          AdvanceEnvelope(v, dt);
          const float g = v.level * v.vel_gain * volume_[v.channel];
          acc[0] += s * g * v.gain_l;
          if (channels >= 2) acc[1] += s * g * v.gain_r;
          AdvancePosition(v);
        }
        out[i * channels] += acc[0];
        if (channels >= 2) out[i * channels + 1] += acc[1];
      }
    }

  private:
    struct Voice {
      bool active = false;
      uint8_t channel = 0, key = 0;
      Sf2RenderZone zone;
      double pos = 0;        ///< позиция в сэмплах (дробная)
      double step = 1;       ///< приращение позиции за кадр устройства
      float base_semitones = 0; ///< высота без bend (key-root+coarse+fine)
      float last_bend = 0;   ///< bend на момент последнего пересчёта step
      int stage = 0;         ///< 0 attack, 1 hold, 2 decay, 3 sustain, 4 release
      float level = 0;       ///< огибающая (0..1)
      float stage_time = 0;  ///< время в текущей стадии (с)
      float release_from = 0;
      float vel_gain = 1;
      float gain_l = 0.7071f, gain_r = 0.7071f;
      uint64_t age = 0;      ///< для voice stealing
      bool sustained = false;
    };

    Voice voices_[MaxVoices];
    SoundFont* font_ = nullptr;
    float rate_ = 48000.0f;
    uint8_t program_[16] = { 0 };
    uint8_t bank_[16] = { 0 };
    float bend_[16] = { 0 };
    float volume_[16] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    bool sustain_[16] = { false };
    uint64_t age_ = 0;
    Kernel::Array<Sf2RenderZone> zones_buf_;

    void ReleaseVoice(Voice& v) {
      v.stage = 4;
      v.stage_time = 0;
      v.release_from = v.level;
    }

    void StartVoice(uint8_t channel, uint8_t key, uint8_t vel,
                    const Sf2RenderZone& zone) {
      if (zone.end <= zone.start || zone.data == nullptr) return;
      uint32_t slot = MaxVoices;
      for (uint32_t i = 0; i < MaxVoices; ++i)
        if (!voices_[i].active) { slot = i; break; }
      if (slot == MaxVoices) {
        // Voice stealing: самый старый голос.
        uint64_t oldest = ~0ULL;
        for (uint32_t i = 0; i < MaxVoices; ++i)
          if (voices_[i].age < oldest) { oldest = voices_[i].age; slot = i; }
      }
      Voice& v = voices_[slot];
      v = Voice{};
      v.active = true;
      v.channel = channel;
      v.key = key;
      v.zone = zone;
      v.pos = static_cast<double>(zone.start);
      v.base_semitones = static_cast<float>(key - zone.root + zone.coarse)
        + static_cast<float>(zone.fine) / 100.0f;
      v.last_bend = bend_[channel];
      v.step = __builtin_powf(2.0f, (v.base_semitones + v.last_bend) / 12.0f)
        * (static_cast<double>(zone.rate) / rate_);
      if (v.step <= 0) v.step = 1e-6;
      v.vel_gain = static_cast<float>(vel) / 127.0f
        * DbToGain(-zone.attenuation_db);
      const float angle = (zone.pan + 0.5f) * (Pi / 2.0f);
      v.gain_l = __builtin_cosf(angle);
      v.gain_r = __builtin_sinf(angle);
      v.age = age_++;
      v.stage = 0;
      v.level = 0;
      v.stage_time = 0;
    }

    /// Линейная интерполяция сэмпла (s16 → float).
    static float SampleVoice(const Voice& v) {
      const size_t i0 = static_cast<size_t>(v.pos);
      if (i0 + 1 >= v.zone.end) {
        return i0 < v.zone.end
          ? static_cast<float>(v.zone.data[i0]) * (1.0f / 32768.0f) : 0.0f;
      }
      const float frac = static_cast<float>(v.pos - static_cast<double>(i0));
      const float a = static_cast<float>(v.zone.data[i0]);
      const float b = static_cast<float>(v.zone.data[i0 + 1]);
      return Lerp(a, b, frac) * (1.0f / 32768.0f);
    }

    void AdvanceEnvelope(Voice& v, float dt) {
      v.stage_time += dt;
      switch (v.stage) {
        case 0: // attack
          if (v.zone.attack_s <= 0 || v.stage_time >= v.zone.attack_s) {
            v.level = 1; v.stage = 1; v.stage_time = 0;
          } else v.level = v.stage_time / v.zone.attack_s;
          break;
        case 1: // hold
          if (v.stage_time >= v.zone.hold_s) { v.stage = 2; v.stage_time = 0; }
          break;
        case 2: // decay → sustain
          if (v.zone.decay_s <= 0 || v.stage_time >= v.zone.decay_s) {
            v.level = v.zone.sustain_level; v.stage = 3; v.stage_time = 0;
          } else {
            v.level = Lerp(1.0f, v.zone.sustain_level,
                           v.stage_time / v.zone.decay_s);
          }
          break;
        case 3: // sustain
          v.level = v.zone.sustain_level;
          break;
        case 4: // release
          if (v.zone.release_s <= 0 || v.stage_time >= v.zone.release_s) {
            v.active = false; v.level = 0;
          } else {
            v.level = v.release_from * (1.0f - v.stage_time / v.zone.release_s);
          }
          break;
        default: v.active = false; break;
      }
    }

    void AdvancePosition(Voice& v) {
      v.pos += v.step;
      const bool loop = v.zone.modes == 1
        || (v.zone.modes == 3 && v.stage < 4);
      if (loop && v.zone.loop_end > v.zone.loop_start) {
        if (v.pos >= static_cast<double>(v.zone.loop_end)) {
          const double span = static_cast<double>(v.zone.loop_end - v.zone.loop_start);
          double over = v.pos - static_cast<double>(v.zone.loop_start);
          over = __builtin_fmod(over, span);
          v.pos = static_cast<double>(v.zone.loop_start) + over;
        }
      }
      if (v.pos >= static_cast<double>(v.zone.end)) {
        if (loop && v.zone.loop_end > v.zone.loop_start) {
          v.pos = static_cast<double>(v.zone.loop_start);
        } else {
          v.active = false;
        }
      }
    }
  };

  /**
   * @brief Проигрывание MIDI-файла через Synth: события применяются по
   * мере рендера (событие действует с блока, в который попало его время).
   */
  class MidiSequence {
  public:
    /// Подготовить секвенцию (font/file не владеет; живут дольше неё).
    void Init(SoundFont* font, const MidiFile* file, float rate) {
      file_ = file;
      rate_ = rate > 0 ? rate : 48000.0f;
      synth_.Init(font, rate_);
      next_ = 0;
      time_ = 0;
    }

    /// Рендер frames кадров с продвижением времени и событий.
    void Render(float* out, uint32_t frames, uint32_t channels) {
      if (file_ == nullptr) return;
      const double end = time_ + static_cast<double>(frames) / rate_;
      while (next_ < file_->events.size()
             && file_->events[next_].seconds < end) {
        const MidiEvent& e = file_->events[next_++];
        switch (e.status) {
          case 0x90: synth_.NoteOn(e.channel, e.data1, e.data2); break;
          case 0x80: synth_.NoteOff(e.channel, e.data1); break;
          case 0xB0: synth_.ControlChange(e.channel, e.data1, e.data2); break;
          case 0xC0: synth_.ProgramChange(e.channel, e.data1); break;
          case 0xE0: synth_.PitchBend(e.channel, e.data1, e.data2); break;
          default: break; // meta (tempo уже учтён в seconds) и прочее
        }
      }
      synth_.Render(out, frames, channels);
      time_ = end;
    }

    /// Все события применены и голоса погашены.
    bool Done() const {
      return file_ != nullptr && next_ >= file_->events.size()
        && synth_.ActiveVoices() == 0;
    }

    double Position() const { return time_; }
    Synth& synth() { return synth_; }

    /// Начать сначала.
    void Restart() {
      next_ = 0;
      time_ = 0;
      synth_.AllNotesOff();
    }

  private:
    Synth synth_;
    const MidiFile* file_ = nullptr;
    size_t next_ = 0;
    double time_ = 0;
    float rate_ = 48000.0f;
  };

} // namespace Rinegine::Sound