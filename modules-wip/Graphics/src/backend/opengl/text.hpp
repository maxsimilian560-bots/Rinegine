#pragma once
/**
 * @file
 * @brief OpenGL: текст — FreeType-растр глифов в атлас R8 + отрисовка квадов.
 *
 * Атлас 512×512, упаковка «полками» (shelf packing), глифы кэшируются по
 * кодпоинту. При переполнении атласа кэш сбрасывается и упаковка начинается
 * заново (документированное ограничение первого этапа).
 *
 * Профиль 2.0: fixed-function с GL_TEXTURE_2D (модуляция текстурой цветом).
 * Профили 3.3+: отдельный встроенный текстовый шейдер (alpha из .r атласа).
 *
 * UTF-8 → кодпоинты: конвертер ядра (multi_byte_to_wide_char) + суррогатные
 * пары UTF-16. std не используется.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    inline constexpr int AtlasSize = 512;

    static FontRecord& FontByHandle(FontHandle h) {
      static FontRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.fonts.size()) return invalid;
      return s.fonts[h - 1];
    }

    /// Фрагментный шейдер текста: alpha = u_color.a * растр атласа.
    static Kernel::String TextFragmentSource(uint32_t version) {
#ifdef RG_OPENGL_ES
      (void)version;
      return
        "#version 300 es\n"
        "precision highp float;\n"
        "uniform sampler2D tex_2d;\n"
        "uniform vec4 u_color;\n"
        "in vec4 color;\n"
        "in vec2 texCoord;\n"
        "out vec4 Frag;\n"
        "void main() {\n"
        "  Frag = vec4(u_color.rgb, u_color.a * texture(tex_2d, texCoord).r);\n"
        "}\n";
#else
      if (version < 330) {
        return
          "#version 120\n"
          "uniform sampler2D tex_2d;\n"
          "uniform vec4 u_color;\n"
          "varying vec4 color;\n"
          "varying vec2 texCoord;\n"
          "void main() {\n"
          "  gl_FragColor = vec4(u_color.rgb, u_color.a * texture2D(tex_2d, texCoord).r);\n"
          "}\n";
      }
      return Kernel::String(version >= 460 ? "#version 460 core\n" : "#version 330 core\n") +
        "uniform sampler2D tex_2d;\n"
        "uniform vec4 u_color;\n"
        "in vec4 color;\n"
        "in vec2 texCoord;\n"
        "out vec4 Frag;\n"
        "void main() {\n"
        "  Frag = vec4(u_color.rgb, u_color.a * texture(tex_2d, texCoord).r);\n"
        "}\n";
#endif
    }

    /// Найти/растеризовать глиф; false если глиф недоступен.
    static bool GlyphFor(FontRecord& f, uint32_t cp, GlyphRecord& out) {
      for (size_t i = 0; i < f.glyphs.size(); ++i) {
        if (f.glyphs[i].cp == cp) { out = f.glyphs[i]; return true; }
      }
      if (!f.face || FT_Load_Char(f.face, cp, FT_LOAD_RENDER) != 0) return false;
      FT_GlyphSlot slot = f.face->glyph;
      const int w = static_cast<int>(slot->bitmap.width);
      const int h = static_cast<int>(slot->bitmap.rows);

      if (f.pen_x + w + 1 > AtlasSize) {
        f.pen_x = 0;
        f.pen_y += f.row_h + 1;
        f.row_h = 0;
      }
      if (f.pen_y + h + 1 > AtlasSize) {
        // Атлас переполнен: сброс кэша и упаковки (ограничение этапа 1).
        f.glyphs.clear();
        f.pen_x = f.pen_y = f.row_h = 0;
      }

      if (w > 0 && h > 0) {
        Kernel::Array<BYTE> tmp;
        tmp.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
        for (int r = 0; r < h; ++r)
          for (int c = 0; c < w; ++c)
            tmp[static_cast<size_t>(r) * static_cast<size_t>(w) + static_cast<size_t>(c)] =
              slot->bitmap.buffer[r * slot->bitmap.pitch + c];
        TextureData(f.atlas, f.pen_x, f.pen_y,
          static_cast<uint32_t>(w), static_cast<uint32_t>(h), tmp.data());
      }

      GlyphRecord g;
      g.cp = cp;
      g.width = w;
      g.height = h;
      g.bearing_x = slot->bitmap_left;
      g.bearing_y = slot->bitmap_top;
      g.advance = static_cast<float>(slot->advance.x) / 64.0f;
      g.u0 = static_cast<float>(f.pen_x) / AtlasSize;
      g.u1 = static_cast<float>(f.pen_x + w) / AtlasSize;
      g.v0 = static_cast<float>(f.pen_y) / AtlasSize;
      g.v1 = static_cast<float>(f.pen_y + h) / AtlasSize;
      f.glyphs.push_back(g);

      f.pen_x += w + 1;
      if (h > f.row_h) f.row_h = h;
      out = g;
      return true;
    }

    /// Добавить квад глифа (6 вершин) в массив.
    static void PushGlyphQuad(Kernel::Array<Vertex>& verts, const GlyphRecord& g,
                              float pen, float baseline, float scale,
                              Kernel::vec4<float> color) {
      if (g.width == 0 || g.height == 0) return;
      const float x0 = pen + static_cast<float>(g.bearing_x) * scale;
      const float x1 = x0 + static_cast<float>(g.width) * scale;
      const float y1 = baseline + static_cast<float>(g.bearing_y) * scale;
      const float y0 = y1 - static_cast<float>(g.height) * scale;
      const Kernel::vec2<float> uv00(g.u0, g.v0), uv10(g.u1, g.v0),
        uv11(g.u1, g.v1), uv01(g.u0, g.v1);
      Vertex v;
      v.color = color;
      v.position = Kernel::vec3<float>(x0, y1, 0); v.texcoord = uv00; verts.push_back(v);
      v.position = Kernel::vec3<float>(x1, y1, 0); v.texcoord = uv10; verts.push_back(v);
      v.position = Kernel::vec3<float>(x1, y0, 0); v.texcoord = uv11; verts.push_back(v);
      v.position = Kernel::vec3<float>(x0, y1, 0); v.texcoord = uv00; verts.push_back(v);
      v.position = Kernel::vec3<float>(x1, y0, 0); v.texcoord = uv11; verts.push_back(v);
      v.position = Kernel::vec3<float>(x0, y0, 0); v.texcoord = uv01; verts.push_back(v);
    }

  } // namespace detail

  FontHandle LoadFont(const char* path, uint32_t pixel_height) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !path || pixel_height == 0) return 0;
    if (!s.ft) {
      if (FT_Init_FreeType(&s.ft) != 0) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::LoadFont: FT_Init_FreeType failed").c_str());
        return 0;
      }
    }
    FT_Face face = nullptr;
    if (FT_New_Face(s.ft, path, 0, &face) != 0) {
      RG_LOGPOST_ERROR(Kernel::String(Kernel::String("OpenGL::LoadFont: cannot open font ") + path).c_str());
      return 0;
    }
    FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(pixel_height));
    TextureDesc desc;
    desc.width = AtlasSize;
    desc.height = AtlasSize;
    desc.format = TextureFormat::R8;
    desc.pixels = nullptr;
    desc.linear_filter = true;
    desc.repeat = false;
    const TextureHandle atlas = CreateTexture(desc);
    if (!atlas) {
      FT_Done_Face(face);
      return 0;
    }
    FontRecord f;
    f.face = face;
    f.atlas = atlas;
    f.pixel_height = pixel_height;
    s.fonts.push_back(f);
    return static_cast<FontHandle>(s.fonts.size());
  }

  void DestroyFont(FontHandle font) {
    detail::FontRecord& f = detail::FontByHandle(font);
    if (!f.face) return;
    FT_Done_Face(f.face);
    f.face = nullptr;
    DestroyTexture(f.atlas);
    f.atlas = 0;
    f.glyphs.clear();
  }

  void DrawText(const Kernel::String& text, float x, float y, float scale, Kernel::vec4<float> color) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || text.empty() || s.fonts.empty()) return;
    FontRecord& f = s.fonts[0]; // первый загруженный шрифт (этап 1)
    if (!f.face) return;

    if (!s.text_shader) {
      ShaderSource src;
      src.vertex = DefaultShaderSource(s.version).vertex;
      src.fragment = TextFragmentSource(s.version);
      s.text_shader = CreateShader(src);
      if (!s.text_shader) return;
    }

    // UTF-8 → UTF-16 конвертером ядра, затем кодпоинты (суррогатные пары).
    Kernel::Array<char16_t> u16;
    u16.resize(text.size() + 1);
    const int n = Kernel::Converter::multi_byte_to_wide_char(
      CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
      u16.data(), static_cast<int>(u16.size()));
    if (n <= 0) return;

    Kernel::Array<Vertex> verts;
    float pen = x;
    for (int i = 0; i < n;) {
      uint32_t cp = u16[i++];
      if (cp >= 0xD800 && cp <= 0xDBFF && i < n) {
        const uint32_t lo = u16[i++];
        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
      }
      GlyphRecord g;
      if (!GlyphFor(f, cp, g)) continue;
      PushGlyphQuad(verts, g, pen, y, scale, color);
      pen += g.advance * scale;
    }
    if (verts.empty()) return;

    if (s.version < 330) {
#ifndef RG_OPENGL_ES
      if (glUseProgram) glUseProgram(0); // fixed-function путь
      SyncFixedFunctionMatrices();
      BindTexture(f.atlas, 0);
      glBegin(GL_TRIANGLES);
      for (size_t i = 0; i < verts.size(); ++i) {
        const Vertex& v = verts[i];
        glColor4f(color.x, color.y, color.z, color.w);
        glTexCoord2f(v.texcoord.x, v.texcoord.y);
        glVertex3f(v.position.x, v.position.y, v.position.z);
      }
      glEnd();
      glDisable(GL_TEXTURE_2D);
#endif
      return;
    }

    const ShaderHandle prev = s.current_shader;
    UseShader(s.text_shader);
    SetUniformVec4(s.text_shader, "u_color", color);
    BindTexture(f.atlas, 0);
    UploadMatrices();
    glBindVertexArray(s.scratch_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s.scratch_vbo);
    glBufferData(GL_ARRAY_BUFFER,
      static_cast<GLsizeiptr>(verts.size() * sizeof(Vertex)), verts.data(), GL_DYNAMIC_DRAW);
    SetupVertexAttributes();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size()));
    glBindVertexArray(0);
    UseShader(prev);
  }

} // namespace Rinegine::Graphics::OpenGL