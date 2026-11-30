#pragma once
/**
 * @file
 * @brief Sprite — 2D-объект с текстурой и покадровой анимацией
 * (референс 0.2.1 RG_Object::Sprite: массив текстур-кадров, FrPeSe/maxFrames).
 *
 * Кадры хранятся CPU-копиями пикселей и лениво загружаются в GPU текущего
 * бэкенда; при переключении API пересоздаются автоматически. Quad рисуется
 * в плоскости XY вокруг начала координат объекта, размер — size (мировые
 * единицы). Для пиксельных координат настройте орто-проекцию (Camera).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// 2D-спрайт: текстурированный quad + анимация кадров.
  class Sprite : public Object {
  public:
    /// CPU-копия кадра (переживает переключение бэкенда).
    struct Frame {
      Kernel::Array<BYTE> pixels;
      uint32_t width = 0, height = 0;
      TextureFormat format = TextureFormat::RGBA8;
      bool linear_filter = true;
      TextureHandle tex = 0; ///< GPU-хэндл в текущем бэкенде (0 = не загружен)
    };

    Kernel::vec2<float> size{ 1, 1 }; ///< размер quad в мировых единицах
    float fps = 0;                    ///< кадров анимации в секунду (0 = статичный)
    size_t frame_index = 0;           ///< текущий кадр

    /// Добавить кадр анимации (пиксели копируются).
    void AddFrame(const TextureDesc& desc) {
      Frame f;
      f.width = desc.width;
      f.height = desc.height;
      f.format = desc.format;
      f.linear_filter = desc.linear_filter;
      size_t bpp = desc.format == TextureFormat::R8 ? 1
                 : desc.format == TextureFormat::RGB8 ? 3 : 4;
      size_t n = static_cast<size_t>(desc.width) * desc.height * bpp;
      f.pixels.resize(n);
      if (desc.pixels && n)
        Kernel::Algo::copy(desc.pixels, desc.pixels + n, f.pixels.data());
      m_frames.push_back(Kernel::Algo::move(f));
    }

    size_t FrameCount() const { return m_frames.size(); }

    /**
     * @brief Обновить пиксели кадра (динамические текстуры: plasma/видео).
     * CPU-копия обновляется всегда; если кадр уже загружен в GPU текущего
     * бэкенда — данные сразу уходят в TextureData.
     */
    void UpdateFramePixels(size_t idx, const BYTE* pixels) {
      if (idx >= m_frames.size() || !pixels)
        return;
      Frame& f = m_frames[idx];
      size_t bpp = f.format == TextureFormat::R8 ? 1
                 : f.format == TextureFormat::RGB8 ? 3 : 4;
      size_t n = static_cast<size_t>(f.width) * f.height * bpp;
      Kernel::Algo::copy(pixels, pixels + n, f.pixels.data());
      if (f.tex != 0)
        GetRenderer().TextureData(f.tex, 0, 0, f.width, f.height, pixels);
    }

    /// Продвинуть анимацию на dt секунд (вызывать раз в кадр).
    void Update(float dt) {
      if (fps <= 0 || m_frames.size() < 2)
        return;
      m_anim += dt * fps;
      while (m_anim >= 1.0f) {
        m_anim -= 1.0f;
        frame_index = (frame_index + 1) % m_frames.size();
      }
    }

    void Draw() override {
      if (!visible || m_frames.empty())
        return;
      if (frame_index >= m_frames.size())
        frame_index = 0;
      Frame& f = m_frames[frame_index];
      EnsureTexture(f);
      ApplyTransform();
      Renderer& r = GetRenderer();
      r.BindTexture(f.tex);
      r.DrawPolygons(DrawMode::Triangles, Quad(), 6);
      r.BindTexture(0);
    }

    void OnBackendChanged() override {
      for (size_t i = 0; i < m_frames.size(); ++i)
        m_frames[i].tex = 0; // старые хэндлы умерли вместе с бэкендом
    }

  private:
    Kernel::Array<Frame> m_frames;
    float m_anim = 0;

    void EnsureTexture(Frame& f) {
      if (f.tex != 0 || f.pixels.empty())
        return;
      TextureDesc d;
      d.width = f.width;
      d.height = f.height;
      d.format = f.format;
      d.pixels = f.pixels.data();
      d.linear_filter = f.linear_filter;
      f.tex = GetRenderer().CreateTexture(d);
    }

    /// Quad [-size/2, +size/2] в XY, два треугольника, uv 0..1.
    const Vertex* Quad() {
      float hx = size.x * 0.5f, hy = size.y * 0.5f;
      static Vertex q[6];
      const float xs[6] = { -hx, hx, hx, -hx, hx, -hx };
      const float ys[6] = { -hy, -hy, hy, -hy, hy, hy };
      const float us[6] = { 0, 1, 1, 0, 1, 0 };
      const float vs[6] = { 0, 0, 1, 0, 1, 1 };
      for (int i = 0; i < 6; ++i) {
        q[i].position = Kernel::vec3<float>(xs[i], ys[i], 0);
        q[i].color = color;
        q[i].texcoord = Kernel::vec2<float>(us[i], vs[i]);
      }
      return q;
    }
  };

} // namespace Rinegine::Graphics