#pragma once
/**
 * @file
 * @brief SoundEntity — родитель всех звуковых сущностей (образец —
 * Graphics Object). Наследники: GameSound (игровой SFX), Music (фоновая
 * музыка, стриминг), Ambient (эмбиент-зона), ProSound (ручная подача
 * буферов, профессиональная работа со звуком).
 *
 * 3D-звук организован как цепочка эффектов над сущностью: встроенные
 * окклюзия (LowPass) → HRTF → панорама, затем пользовательские эффекты
 * (AddEffect). Сцена каждый кадр синхронизирует параметры голоса
 * (затухание, Доплер, направление) с микшером.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /**
   * @brief Базовая звуковая сущность.
   *
   * Не копируется (цепочка эффектов хранит указатели на встроенные
   * процессоры). Владение — у AudioScene (Add/Remove).
   */
  class SoundEntity {
  public:
    Kernel::String name;                  ///< имя для отладки/логов
    float volume = 1;                     ///< линейная громкость
    float pitch = 1;                      ///< множитель высоты (0.25..4)
    bool loop = false;                    ///< зацикливание
    bool spatial = false;                 ///< 3D-позиционирование
    Kernel::vec3<float> position{ 0, 0, 0 };  ///< мировая позиция (м)
    Kernel::vec3<float> velocity{ 0, 0, 0 };  ///< скорость (м/с, Доплер)
    float min_distance = 1;               ///< опорная дистанция (gain=1 ближе)
    float max_distance = 100;             ///< граница затухания (Linear)
    float rolloff = 1;                    ///< скорость спада
    AttenuationModel attenuation = AttenuationModel::Inverse;
    float occlusion = 0;                  ///< 0 = открыто, 1 = за стеной
    bool hrtf = false;                    ///< бинаурал вместо панорамы

    // Встроенные процессоры (цепочка: окклюзия → HRTF → панорама → user).
    LowPassEffect occlusion_filter;
    HrtfEffect hrtf_proc;
    PannerEffect panner;
    EffectChain chain;                    ///< цепочка эффектов сущности

    int voice = -1;                       ///< id голоса в микшере (-1 = нет)
    Mixer* mixer = nullptr;               ///< выставляется сценой (Add)

    SoundEntity() {
      occlusion_filter.enabled = false;
      hrtf_proc.enabled = false;
      panner.enabled = false;
      chain.Add(&occlusion_filter);
      chain.Add(&hrtf_proc);
      chain.Add(&panner);
    }

    virtual ~SoundEntity() { Stop(); }

    SoundEntity(const SoundEntity&) = delete;
    SoundEntity& operator=(const SoundEntity&) = delete;

    /// Добавить пользовательский эффект (после встроенных; не владеет).
    void AddEffect(Effect* effect) { chain.Add(effect); }

    /// Запуск (наследники переопределяют; false = нет источника/микшера).
    virtual bool Play() { return false; }

    /// Остановить голос.
    void Stop() {
      if (mixer && voice >= 0) mixer->Stop(voice);
      voice = -1;
    }

    /// Играет ли голос (естественный конец не-loop → false).
    bool IsPlaying() const {
      return mixer && voice >= 0 && mixer->IsActive(voice);
    }

    /// Кадровая синхронизация: наследники добавляют поведение (fade и т.п.).
    virtual void Update(float dt, const Listener& listener) {
      (void)dt;
      SyncSpatial(listener);
    }

    /// Частота источника (для пересчёта pitch в частоту устройства).
    virtual uint32_t SourceSampleRate() const { return 48000; }

    /// Дополнительный множитель громкости (Music: fade-огибающая).
    virtual float GainScale() const { return 1; }

    /// Эффективная высота (Ambient: вариация на лупе).
    virtual float EffectivePitch() const { return pitch; }

  protected:
    /// Запустить голос с текущими параметрами сущности.
    bool StartVoice(VoiceDesc desc) {
      if (!mixer) return false;
      Stop();
      desc.effects = &chain;
      desc.loop = loop;
      const float g = volume * GainScale();
      desc.gain_l = g;
      desc.gain_r = g;
      desc.rate = EffectivePitch() * (static_cast<double>(SourceSampleRate()) /
                           mixer->SampleRate());
      voice = mixer->Play(desc);
      return voice >= 0;
    }

    /// Пересчитать 3D-параметры и записать их в голос/эффекты.
    void SyncSpatial(const Listener& listener) {
      if (!mixer) return;
      if (voice >= 0 && !mixer->IsActive(voice)) voice = -1;
      if (voice < 0) return;

      float g = volume * GainScale();
      double rate = EffectivePitch() * (static_cast<double>(SourceSampleRate()) /
                             mixer->SampleRate());
      occlusion_filter.enabled = occlusion > 0.001f;
      occlusion_filter.cutoff = Lerp(18000.0f, 300.0f, Clamp(occlusion, 0.0f, 1.0f));

      if (spatial) {
        const Direction dir = ComputeDirection(listener.Basis(), position);
        g *= DistanceGain(attenuation, dir.distance, min_distance,
                          max_distance, rolloff);
        const Kernel::vec3<float> to_src = Normalize(position - listener.position);
        rate *= DopplerRatio(velocity, listener.velocity, to_src);
        if (hrtf) {
          hrtf_proc.enabled = true;
          hrtf_proc.SetDirection(dir.azimuth, dir.elevation);
          panner.enabled = false;
          mixer->SetGain(voice, g, g);
        }
        else {
          // Панорама — эффектом цепочки (не дублируем в gain голоса).
          hrtf_proc.enabled = false;
          panner.enabled = true;
          panner.SetAzimuth(dir.azimuth);
          mixer->SetGain(voice, g, g);
        }
      }
      else {
        hrtf_proc.enabled = false;
        panner.enabled = false;
        mixer->SetGain(voice, g, g);
      }
      mixer->SetRate(voice, rate);
    }
  };

} // namespace Rinegine::Sound