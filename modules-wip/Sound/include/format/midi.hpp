#pragma once
/**
 * @file
 * @brief Standard MIDI File (SMF): парсер формата 0/1 (и многодорожечного
 * 2 как набора треков), tempo map, running status, meta/sysex..Big-endian
 * поля, VLQ delta-time. События сливаются в один список по абсолютным
 * тикам и пересчитываются в секунды через карту темпа. Без std.
 *
 * Поддержано: note on/off (0x80/0x90), poly/ctrl pressure (0xA0/0xB0),
 * program change (0xC0), channel pressure (0xD0), pitch bend (0xE0),
 * meta tempo (0x51) и end-of-track (0x2F); прочие meta/sysex пропускаются.
 * Division: PPQ (Ticks/quarter) и SMPTE (отрицательный division).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  /// Событие SMF: абсолютный тик + секунды (по tempo map).
  struct MidiEvent {
    uint64_t tick = 0;      ///< абсолютный тик
    double seconds = 0;     ///< время в секундах от начала файла
    uint8_t status = 0;     ///< 0x80..0xE0 (без канала) или 0xFF (meta)
    uint8_t channel = 0;    ///< канал 0..15
    uint8_t data1 = 0;      ///< нота/контроллер/program
    uint8_t data2 = 0;      ///< velocity/значение/bend-старший
    uint8_t meta_type = 0;  ///< тип meta (0x51 = tempo)
    uint32_t tempo_us = 0;  ///< мкс на четверть (для meta 0x51)
    uint32_t order = 0;     ///< порядок внутри тика (стабильность)
  };

  /**
   * @brief Разобранный MIDI-файл: события по времени + карта темпа.
   * Load — из файла, Parse — из памяти.
   */
  class MidiFile {
  public:
    Kernel::Array<MidiEvent> events; ///< все треки, сортированы по (tick, order)
    uint16_t format = 0;             ///< 0/1/2
    uint16_t tracks = 0;             ///< число MTrk
    int16_t division = 480;          ///< >0: PPQ; <0: SMPTE
    double duration = 0;             ///< секунды до последнего события

    /// Загрузить .mid из файла (бинарно, Kernel::File).
    bool Load(const Kernel::String& path) {
      Kernel::Array<uint8_t> bytes;
      if (!LoadBinaryFile(path, bytes)) return false;
      return Parse(bytes.data(), bytes.size());
    }

    /// Разобрать SMF из памяти (с проверкой границ).
    bool Parse(const uint8_t* data, size_t size) {
      events.clear();
      tempo_.clear();
      format = 0; tracks = 0; division = 480; duration = 0;
      smpte_tps_ = 0;
      if (size < 14) return false;
      if (__builtin_memcmp(data, "MThd", 4) != 0) return false;
      const uint32_t hdr_len = BeU32(data + 4);
      if (hdr_len < 6 || size < 8 + hdr_len) return false;
      format = BeU16(data + 8);
      tracks = BeU16(data + 10);
      division = static_cast<int16_t>(BeU16(data + 12));
      if (division == 0) return false;
      if (division < 0) {
        const int frames = -(division >> 8);      // 24/25/29/30
        const int ticks = division & 0xFF;        // тиков на кадр
        if (frames <= 0 || ticks <= 0) return false;
        smpte_tps_ = static_cast<double>(frames) * ticks;
      }
      size_t off = 8 + hdr_len;
      uint32_t order = 0;
      uint16_t parsed_tracks = 0;
      max_end_tick_ = 0;
      while (off + 8 <= size && parsed_tracks < tracks) {
        const uint32_t len = BeU32(data + off + 4);
        const size_t body = off + 8;
        if (__builtin_memcmp(data + off, "MTrk", 4) != 0) {
          off = body + len; // чужой чанк — пропустить (SMF без выравнивания)
          continue;
        }
        if (body + len > size) return false;
        if (!ParseTrack(data + body, len, order)) return false;
        ++parsed_tracks;
        off = body + len;
      }
      if (parsed_tracks == 0) return false;
      Kernel::Algo::sort(events.data(), events.data() + events.size(),
        [](const MidiEvent& a, const MidiEvent& b) {
          return a.tick < b.tick || (a.tick == b.tick && a.order < b.order);
        });
      Kernel::Algo::sort(tempo_.data(), tempo_.data() + tempo_.size(),
        [](const TempoPoint& a, const TempoPoint& b) { return a.tick < b.tick; });
      if (tempo_.size() == 0 || tempo_[0].tick != 0) {
        TempoPoint start;
        start.tick = 0; start.us = 500000; // 120 BPM по умолчанию
        tempo_.insert(0, start);
      }
      for (size_t i = 0; i < events.size(); ++i)
        events[i].seconds = TicksToSeconds(events[i].tick);
      uint64_t last = max_end_tick_;
      if (events.size() && events[events.size() - 1].tick > last)
        last = events[events.size() - 1].tick;
      duration = TicksToSeconds(last);
      return true;
    }

    /// Секунды для тика по карте темпа (PPQ) или SMPTE-сетке.
    double TicksToSeconds(uint64_t tick) const {
      if (smpte_tps_ > 0) return static_cast<double>(tick) / smpte_tps_;
      const double ppq = division > 0 ? division : 480;
      double sec = 0;
      uint64_t prev_tick = 0;
      uint32_t us = 500000;
      for (size_t i = 0; i < tempo_.size(); ++i) {
        if (tempo_[i].tick >= tick) break;
        sec += static_cast<double>(tempo_[i].tick - prev_tick) * us / (ppq * 1e6);
        prev_tick = tempo_[i].tick;
        us = tempo_[i].us;
      }
      sec += static_cast<double>(tick - prev_tick) * us / (ppq * 1e6);
      return sec;
    }

  private:
    struct TempoPoint {
      uint64_t tick = 0;
      uint32_t us = 500000; ///< мкс на четверть
    };
    Kernel::Array<TempoPoint> tempo_;
    double smpte_tps_ = 0; ///< тиков в секунду для SMPTE
    uint64_t max_end_tick_ = 0; ///< конец последнего трека (для duration)

    static uint16_t BeU16(const uint8_t* p) {
      return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }
    static uint32_t BeU32(const uint8_t* p) {
      return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16)
           | (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
    }
    /// Variable-length quantity; false = выход за границы.
    static bool Vlq(const uint8_t* data, size_t size, size_t& pos, uint32_t& out) {
      out = 0;
      for (int i = 0; i < 4; ++i) {
        if (pos >= size) return false;
        const uint8_t b = data[pos++];
        out = (out << 7) | (b & 0x7F);
        if (!(b & 0x80)) return true;
      }
      return false;
    }

    bool ParseTrack(const uint8_t* data, size_t size, uint32_t& order) {
      size_t pos = 0;
      uint64_t tick = 0;
      uint8_t running = 0;
      while (pos < size) {
        uint32_t delta = 0;
        if (!Vlq(data, size, pos, delta)) return false;
        tick += delta;
        if (pos >= size) return false;
        uint8_t status = data[pos];
        if (status < 0x80) {          // running status
          if (running == 0) return false;
          status = running;
        } else {
          ++pos;
          if (status < 0xF0) running = status;
        }
        if (status == 0xFF) {         // meta
          if (pos >= size) return false;
          const uint8_t type = data[pos++];
          uint32_t len = 0;
          if (!Vlq(data, size, pos, len)) return false;
          if (pos + len > size) return false;
          if (type == 0x51 && len == 3) {
            TempoPoint tp;
            tp.tick = tick;
            tp.us = (static_cast<uint32_t>(data[pos]) << 16)
                  | (static_cast<uint32_t>(data[pos + 1]) << 8)
                  | static_cast<uint32_t>(data[pos + 2]);
            if (tp.us == 0) tp.us = 500000;
            tempo_.push_back(tp);
            MidiEvent ev;
            ev.tick = tick; ev.status = 0xFF; ev.meta_type = type;
            ev.tempo_us = tp.us; ev.order = order++;
            events.push_back(ev);
          }
          pos += len;
          if (type == 0x2F) { // end of track
            if (tick > max_end_tick_) max_end_tick_ = tick;
            return true;
          }
        }
        else if (status == 0xF0 || status == 0xF7) { // sysex — пропуск
          uint32_t len = 0;
          if (!Vlq(data, size, pos, len)) return false;
          if (pos + len > size) return false;
          pos += len;
          running = 0;
        }
        else if (status >= 0x80 && status <= 0xEF) {
          const uint8_t kind = status & 0xF0;
          const uint8_t need = (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
          if (pos + need > size) return false;
          MidiEvent ev;
          ev.tick = tick;
          ev.status = kind;
          ev.channel = status & 0x0F;
          ev.data1 = data[pos];
          ev.data2 = need == 2 ? data[pos + 1] : 0;
          ev.order = order++;
          events.push_back(ev);
          pos += need;
        }
        else {
          return false; // системные realtime-сообщения в SMF не встречаются
        }
      }
      if (tick > max_end_tick_) max_end_tick_ = tick;
      return true;
    }
  };

} // namespace Rinegine::Sound