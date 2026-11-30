#pragma once
/**
 * @file
 * @brief Object3D — 3D-объект с мешем и опциональной текстурой.
 *
 * Геометрия хранится CPU-копией (Mesh из backend/api.hpp) и рисуется
 * DrawMesh текущего бэкенда; текстура лениво загружается и пересоздаётся
 * при переключении API. Transform — из Object (градусы).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// 3D-объект: меш + опциональная текстура.
  class Object3D : public Object {
  public:
    Mesh geometry; ///< вершины + индексы (CPU-копия, переживает смену API)

    /// Задать текстуру (пиксели копируются; nullptr — без текстуры).
    void SetTexture(const TextureDesc& desc) {
      m_desc = desc;
      size_t bpp = desc.format == TextureFormat::R8 ? 1
                 : desc.format == TextureFormat::RGB8 ? 3 : 4;
      size_t n = static_cast<size_t>(desc.width) * desc.height * bpp;
      m_pixels.resize(n);
      if (desc.pixels && n)
        Kernel::Algo::copy(desc.pixels, desc.pixels + n, m_pixels.data());
      m_desc.pixels = nullptr; // владеем собственной копией
      m_tex = 0;
      m_has_texture = desc.width > 0 && desc.height > 0;
    }

    void Draw() override {
      if (!visible || geometry.vertices.empty())
        return;
      ApplyTransform();
      Renderer& r = GetRenderer();
      if (m_has_texture) {
        EnsureTexture();
        r.BindTexture(m_tex);
      }
      r.DrawMesh(geometry);
      if (m_has_texture)
        r.BindTexture(0);
    }

    void OnBackendChanged() override { m_tex = 0; }

  private:
    Kernel::Array<BYTE> m_pixels;
    TextureDesc m_desc;
    TextureHandle m_tex = 0;
    bool m_has_texture = false;

    void EnsureTexture() {
      if (m_tex != 0 || m_pixels.empty())
        return;
      TextureDesc d = m_desc;
      d.pixels = m_pixels.data();
      m_tex = GetRenderer().CreateTexture(d);
    }
  };

} // namespace Rinegine::Graphics