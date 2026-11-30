#pragma once
/**
 * @file
 * @brief Background — фон сцены (референс 0.2.1 RG_Object::Background):
 * цвет очистки кадра + опциональная полноэкранная текстура.
 *
 * Draw() очищает буферы цветом color и, если задана текстура, рисует
 * полноэкранный quad в NDC (единичные матрицы — не зависит от камеры).
 * Добавляйте фон в сцену первым.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// Фон: цвет очистки + опциональная полноэкранная текстура.
  class Background : public Object {
  public:
    Background() { color = Kernel::vec4<float>(0, 0, 0, 1); }
    explicit Background(Kernel::vec4<float> clear_color) { color = clear_color; }

    /// Задать полноэкранную текстуру (пиксели копируются).
    void SetTexture(const TextureDesc& desc) {
      m_desc = desc;
      size_t bpp = desc.format == TextureFormat::R8 ? 1
                 : desc.format == TextureFormat::RGB8 ? 3 : 4;
      size_t n = static_cast<size_t>(desc.width) * desc.height * bpp;
      m_pixels.resize(n);
      if (desc.pixels && n)
        Kernel::Algo::copy(desc.pixels, desc.pixels + n, m_pixels.data());
      m_desc.pixels = nullptr;
      m_tex = 0;
      m_has_texture = desc.width > 0 && desc.height > 0;
    }

    void Draw() override {
      if (!visible)
        return;
      Renderer& r = GetRenderer();
      r.Clear(static_cast<uint32_t>(ClearBits::Color) | static_cast<uint32_t>(ClearBits::Depth), color);
      if (!m_has_texture)
        return;
      if (m_tex == 0 && !m_pixels.empty()) {
        TextureDesc d = m_desc;
        d.pixels = m_pixels.data();
        m_tex = r.CreateTexture(d);
      }
      // полноэкранный quad в NDC: временно единичные матрицы, затем
      // восстанавливаем слоты камеры (сцена применяет её один раз)
      mat4 save_proj = r.GetMatrix(MatrixMode::Projection);
      mat4 save_view = r.GetMatrix(MatrixMode::View);
      mat4 save_model = r.GetMatrix(MatrixMode::Model);
      r.SetMatrixMode(MatrixMode::Projection);
      r.LoadIdentity();
      r.SetMatrixMode(MatrixMode::View);
      r.LoadIdentity();
      r.SetMatrixMode(MatrixMode::Model);
      r.LoadIdentity();
      Vertex q[6];
      const float xs[6] = { -1, 1, 1, -1, 1, -1 };
      const float ys[6] = { -1, -1, 1, -1, 1, 1 };
      const float us[6] = { 0, 1, 1, 0, 1, 0 };
      const float vs[6] = { 0, 0, 1, 0, 1, 1 };
      for (int i = 0; i < 6; ++i) {
        q[i].position = Kernel::vec3<float>(xs[i], ys[i], 0.999f);
        q[i].color = Kernel::vec4<float>(1, 1, 1, 1);
        q[i].texcoord = Kernel::vec2<float>(us[i], vs[i]);
      }
      r.BindTexture(m_tex);
      r.DrawPolygons(DrawMode::Triangles, q, 6);
      r.BindTexture(0);
      r.SetMatrixMode(MatrixMode::Projection);
      r.LoadMatrixf(save_proj);
      r.SetMatrixMode(MatrixMode::View);
      r.LoadMatrixf(save_view);
      r.SetMatrixMode(MatrixMode::Model);
      r.LoadMatrixf(save_model);
    }

    void OnBackendChanged() override { m_tex = 0; }

  private:
    Kernel::Array<BYTE> m_pixels;
    TextureDesc m_desc;
    TextureHandle m_tex = 0;
    bool m_has_texture = false;
  };

} // namespace Rinegine::Graphics