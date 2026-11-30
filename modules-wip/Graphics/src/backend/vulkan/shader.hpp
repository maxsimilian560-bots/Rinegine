#pragma once
/**
 * @file
 * @brief Vulkan: шейдеры — GLSL 450 → SPIR-V (shaderc), пайплайны по топологиям.
 *
 * UBO (set=0, binding=0): viewProj/model/setTexture/ColorSet. Атрибуты
 * location 0/1/2 = rg_Vertex/rg_Color/rg_TextureCoord — как в OpenGL.
 * Произвольные uniform'ы по имени — этап 2; этап 1 поддерживает матричные
 * слоты и флаги setTexture/ColorSet.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {

  ShaderSource DefaultShaderSource() {
    ShaderSource out;
    out.vertex =
      "#version 450\n"
      "layout(set=0, binding=0) uniform UBO {\n"
      "  mat4 viewProj;\n"
      "  mat4 model;\n"
      "  int setTexture;\n"
      "  int ColorSet;\n"
      "} ubo;\n"
      "layout(location=0) in vec3 rg_Vertex;\n"
      "layout(location=1) in vec4 rg_Color;\n"
      "layout(location=2) in vec2 rg_TextureCoord;\n"
      "layout(location=0) out vec4 color;\n"
      "layout(location=1) out vec2 texCoord;\n"
      "void main() {\n"
      "  color = rg_Color;\n"
      "  texCoord = rg_TextureCoord;\n"
      "  gl_Position = ubo.viewProj * ubo.model * vec4(rg_Vertex, 1.0);\n"
      "}\n";
    out.fragment =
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
      "  Frag = color;\n"
      "  if (ubo.setTexture > 0) {\n"
      "    Frag *= texture(tex_2d, texCoord);\n"
      "    if (ubo.ColorSet == 1) Frag.rgb = color.rgb;\n"
      "  }\n"
      "}\n";
    return out;
  }

  ShaderHandle CreateShader(const ShaderSource& src) {
    using namespace detail;
    State& s = GetState();
    if (!s.device) return 0;
    ShaderRecord rec;
    rec.vs = CompileGLSL(src.vertex.c_str(), src.vertex.size(), true);
    if (!rec.vs) return 0;
    rec.fs = CompileGLSL(src.fragment.c_str(), src.fragment.size(), false);
    if (!rec.fs) {
      vkDestroyShaderModule(s.device, rec.vs, nullptr);
      return 0;
    }
    s.shaders.push_back(rec);
    return static_cast<ShaderHandle>(s.shaders.size());
  }

  bool RecompileShader(ShaderHandle sh, const ShaderSource& src) {
    using namespace detail;
    State& s = GetState();
    ShaderRecord& rec = ShaderByHandle(sh);
    if (!rec.vs) return false;
    VkShaderModule vs = CompileGLSL(src.vertex.c_str(), src.vertex.size(), true);
    if (!vs) return false;
    VkShaderModule fs = CompileGLSL(src.fragment.c_str(), src.fragment.size(), false);
    if (!fs) { vkDestroyShaderModule(s.device, vs, nullptr); return false; }
    vkDeviceWaitIdle(s.device);
    for (int t = 0; t < 6; ++t)
      if (rec.pipelines[t]) { vkDestroyPipeline(s.device, rec.pipelines[t], nullptr); rec.pipelines[t] = VK_NULL_HANDLE; }
    vkDestroyShaderModule(s.device, rec.vs, nullptr);
    vkDestroyShaderModule(s.device, rec.fs, nullptr);
    rec.vs = vs;
    rec.fs = fs;
    return true;
  }

  void UseShader(ShaderHandle sh) {
    detail::State& s = detail::GetState();
    const ShaderHandle target = sh != 0 ? sh : s.default_shader;
    if (!detail::ShaderByHandle(target).vs) return;
    s.current_shader = target;
  }

  void DestroyShader(ShaderHandle sh) {
    using namespace detail;
    State& s = GetState();
    ShaderRecord& rec = ShaderByHandle(sh);
    if (!rec.vs) return;
    vkDeviceWaitIdle(s.device);
    for (int t = 0; t < 6; ++t)
      if (rec.pipelines[t]) vkDestroyPipeline(s.device, rec.pipelines[t], nullptr);
    vkDestroyShaderModule(s.device, rec.vs, nullptr);
    vkDestroyShaderModule(s.device, rec.fs, nullptr);
    rec = ShaderRecord{};
    if (s.current_shader == sh) s.current_shader = 0;
  }

  void SetUniformMat4(ShaderHandle, const char* name, const mat4& m) {
    detail::State& s = detail::GetState();
    const Kernel::String n(name);
    if (n == "modelMat") s.model = m;
    else if (n == "viewMat") s.view = m;
    else if (n == "projMat") s.projection = m;
    else RG_LOGPOST_WARN(Kernel::String(Kernel::String("Vulkan: uniform mat4 '") + name + "' not supported yet (stage 2)").c_str());
  }
  void SetUniformVec4(ShaderHandle, const char* name, Kernel::vec4<float>) {
    RG_LOGPOST_WARN(Kernel::String(Kernel::String("Vulkan: uniform vec4 '") + name + "' not supported yet (stage 2)").c_str());
  }
  void SetUniformFloat(ShaderHandle, const char* name, float) {
    RG_LOGPOST_WARN(Kernel::String(Kernel::String("Vulkan: uniform float '") + name + "' not supported yet (stage 2)").c_str());
  }
  void SetUniformInt(ShaderHandle, const char* name, int v) {
    detail::State& s = detail::GetState();
    const Kernel::String n(name);
    if (n == "setTexture") s.ubo_setTexture = v;
    else if (n == "ColorSet") s.ubo_colorSet = v;
    else RG_LOGPOST_WARN(Kernel::String(Kernel::String("Vulkan: uniform int '") + name + "' not supported yet (stage 2)").c_str());
  }

} // namespace Rinegine::Graphics::Vulkan