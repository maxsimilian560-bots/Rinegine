#pragma once
/**
 * @file
 * @brief Vulkan: текст — FreeType-растр глифов в атлас R8 + квады.
 *
 * Аналог OpenGL-текста: атлас 512×512, shelf packing, кэш по кодпоинту,
 * сброс при переполнении. Текстовый шейдер: alpha = color.a * растр .r.
 * UTF-8 → кодпоинты конвертером ядра + суррогатные пары.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    inline constexpr int AtlasSize = 512;

    static FontRecord& FontByHandle(FontHandle h) {
      static FontRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.fonts.size()) return invalid;
      return s.fonts[h - 1];
    }

    static Kernel::String TextFragmentSource() {
      return
        "#version 450\n"
        "layout(set=0, binding=0) uniform UBO {\n"
        "  mat4 viewProj;\n"
        "  mat4 model;\n"
        "  int setTexture;\n"
        "  int ColorSet;\n"
        "} ubo;\n"
        "layout(set=0, binding=1) uniform sampler2D tex_2d;\n"
        "layout(location=0) in vec4 color;\n"
        "layout(location=1) in vec2 texCoord;\n"
        "layout(location=0) out vec4 Frag;\n"
        "void main() {\n"
        "  Frag = vec4(color.rgb, color.a * texture(tex_2d, texCoord).r);\n"
        "}\n";
    }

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
    if (!s.device || !path || pixel_height == 0) return 0;
    if (!s.ft) {
      if (FT_Init_FreeType(&s.ft) != 0) {
        RG_LOGPOST_ERROR(Kernel::String("Vulkan::LoadFont: FT_Init_FreeType failed").c_str());
        return 0;
      }
    }
    FT_Face face = nullptr;
    if (FT_New_Face(s.ft, path, 0, &face) != 0) {
      RG_LOGPOST_ERROR(Kernel::String(Kernel::String("Vulkan::LoadFont: cannot open font ") + path).c_str());
      return 0;
    }
    FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(pixel_height));
    TextureDesc desc;
    desc.width = AtlasSize;
    desc.height = AtlasSize;
    desc.format = TextureFormat::R8;
    desc.pixels = nullptr;
    desc.linear_filter = true;
    const TextureHandle atlas = CreateTexture(desc);
    if (!atlas) { FT_Done_Face(face); return 0; }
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
    FontRecord& f = s.fonts[0];
    if (!f.face) return;
    if (!s.text_shader) {
      ShaderSource src;
      src.vertex = DefaultShaderSource().vertex;
      src.fragment = TextFragmentSource();
      s.text_shader = CreateShader(src);
      if (!s.text_shader) return;
    }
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

    EnsureFrame();
    if (!s.frame_open) return;
    ShaderRecord& rec = ShaderByHandle(s.text_shader);
    if (!rec.pipelines[3])
      rec.pipelines[3] = CreatePipeline(rec, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    if (!rec.pipelines[3]) return;
    VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, rec.pipelines[3]);
    // Текст не должен оставлять состояние сэмплирования следующим draw'ам
    // (иначе следующий кадр/объект сэмплит атлас шрифта — чёрный рендер).
    const VkDescriptorSet save_set = s.bound_set;
    const int save_setTexture = s.ubo_setTexture;
    const int save_colorSet = s.ubo_colorSet;
    BindTexture(f.atlas, 0);
    UploadMatrices();
    UploadVertices(verts.data(), verts.size());
    vkCmdDraw(cmd, static_cast<uint32_t>(verts.size()), 1, 0, 0);
    s.bound_set = save_set;
    s.ubo_setTexture = save_setTexture;
    s.ubo_colorSet = save_colorSet;
  }

} // namespace Rinegine::Graphics::Vulkan