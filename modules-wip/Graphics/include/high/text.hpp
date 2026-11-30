#pragma once
/**
 * @file
 * @brief Text — текстовый объект сцены (FreeType-растр текущего бэкенда).
 *
 * Шрифт загружается лениво при первой отрисовке и пересоздаётся после
 * переключения API. DrawText работает в текущей проекции: для пиксельных
 * координат настройте орто-проекцию (Camera::Mode::Ortho); position.x/y —
 * базовая линия левого края. Поворот/масштаб Object не применяются к
 * растру (ограничение backend DrawText) — используйте scale.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// Текстовый объект: строка + шрифт + кегль.
  class Text : public Object {
  public:
    Kernel::String content;                       ///< текст (UTF-8)
    Kernel::String font_path = "/usr/share/fonts/TTF/DejaVuSans.ttf"; ///< TTF/OTF
    uint32_t pixel_height = 24;                   ///< кегль растра
    float text_scale = 1.0f;                      ///< множитель кегля при отрисовке

    Text() = default;
    explicit Text(const Kernel::String& text) : content(text) {}

    void Draw() override {
      if (!visible || content.empty())
        return;
      Renderer& r = GetRenderer();
      if (m_font == 0)
        m_font = r.LoadFont(font_path.c_str(), pixel_height);
      if (m_font == 0)
        return;
      r.DrawText(content, position.x, position.y, text_scale, color);
    }

    void OnBackendChanged() override { m_font = 0; }

  private:
    FontHandle m_font = 0;
  };

} // namespace Rinegine::Graphics