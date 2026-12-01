#pragma once
/**
 * @file
 * @brief OpenGL: текстуры — создание/загрузка/привязка/удаление.
 *
 * Форматы: RGBA8/RGB8/R8. В профиле 2.0 R8 загружается как GL_LUMINANCE
 * (GL_RED появился в 3.0); сэмплирование .r в шейдере работает одинаково.
 * BindTexture включает сэмплирование во встроенном шейдере (setTexture)
 * и задаёт sampler tex_2d — поведение старого API BindTexture сохранено.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    static TextureRecord& TextureByHandle(TextureHandle h) {
      static TextureRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.textures.size()) return invalid;
      return s.textures[h - 1];
    }

    /// GL internal format / format / type для формата текстуры и профиля.
    /// В OpenGL ES 3.0 всегда core-форматы (GL_LUMINANCE отсутствует).
    static void TextureFormats(TextureFormat fmt, bool core330,
                               GLint& internal, GLenum& format) {
#ifdef RG_OPENGL_ES
      (void)core330;
      switch (fmt) {
        case TextureFormat::R8: internal = GL_R8; format = GL_RED; break;
        case TextureFormat::RGB8: internal = GL_RGB8; format = GL_RGB; break;
        default: internal = GL_RGBA8; format = GL_RGBA; break;
      }
#else
      switch (fmt) {
        case TextureFormat::R8:
          internal = core330 ? GL_R8 : GL_LUMINANCE;
          format = core330 ? GL_RED : GL_LUMINANCE;
          break;
        case TextureFormat::RGB8:
          internal = core330 ? GL_RGB8 : GL_RGB;
          format = GL_RGB;
          break;
        default:
          internal = core330 ? GL_RGBA8 : GL_RGBA;
          format = GL_RGBA;
          break;
      }
#endif
    }

    static uint32_t FormatChannels(TextureFormat fmt) {
      switch (fmt) {
        case TextureFormat::R8: return 1;
        case TextureFormat::RGB8: return 3;
        default: return 4;
      }
    }

  } // namespace detail

  TextureHandle CreateTexture(const TextureDesc& desc) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || desc.width == 0 || desc.height == 0) return 0;
    GLuint id = 0;
    glGenTextures(1, &id);
    if (!id) return 0;
    glBindTexture(GL_TEXTURE_2D, id);
    GLint internal = 0;
    GLenum format = GL_RGBA;
    TextureFormats(desc.format, s.version >= 330, internal, format);
    glTexImage2D(GL_TEXTURE_2D, 0, internal,
      static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), 0,
      format, GL_UNSIGNED_BYTE, desc.pixels);
    const GLint filter = desc.linear_filter ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    const GLint wrap = desc.repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glBindTexture(GL_TEXTURE_2D, 0);
    TextureRecord rec;
    rec.id = id;
    rec.width = desc.width;
    rec.height = desc.height;
    rec.format = desc.format;
    s.textures.push_back(rec);
    return static_cast<TextureHandle>(s.textures.size());
  }

  void TextureData(TextureHandle tex, int x, int y, uint32_t width, uint32_t height, const BYTE* pixels) {
    using namespace detail;
    State& s = GetState();
    TextureRecord& rec = TextureByHandle(tex);
    if (!rec.id || !pixels || width == 0 || height == 0) return;
    GLint internal = 0;
    GLenum format = GL_RGBA;
    TextureFormats(rec.format, s.version >= 330, internal, format);
    GLint prev = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
    glBindTexture(GL_TEXTURE_2D, rec.id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y,
      static_cast<GLsizei>(width), static_cast<GLsizei>(height),
      format, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(prev));
  }

  void BindTexture(TextureHandle tex, int unit) {
    using namespace detail;
    State& s = GetState();
    TextureRecord& rec = TextureByHandle(tex);
    if (unit < 0) return;
    if (glActiveTexture)
      glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D, rec.id);
    if (s.version < 330) {
      if (rec.id) glEnable(GL_TEXTURE_2D);
      else glDisable(GL_TEXTURE_2D);
    }
    // Поведение старого API: привязка включает сэмплирование.
    // В 2.0 сэмплирование управляется glEnable(GL_TEXTURE_2D), uniform'ы
    // не нужны (активация программы сломала бы fixed-function отрисовку).
    if (s.version >= 330) {
      const ShaderHandle active = ActiveShader();
      SetUniformInt(active, "tex_2d", unit);
      SetUniformInt(active, "setTexture", rec.id ? 1 : 0);
    }
  }

  void DestroyTexture(TextureHandle tex) {
    detail::TextureRecord& rec = detail::TextureByHandle(tex);
    if (!rec.id) return;
    glDeleteTextures(1, &rec.id);
    rec.id = 0;
  }

} // namespace Rinegine::Graphics::OpenGL