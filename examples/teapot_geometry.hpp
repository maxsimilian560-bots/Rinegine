/**
 * @file
 * @brief Процедурная геометрия чайника для примеров Graphics: тела
 * вращения по Chaikin-сглаженным профилям (корпус/крышка) + трубки
 * (носик/ручка), аналитические нормали, Lambert-затенение.
 *
 * Используется graphics_teapot.cpp и scene_demo.cpp. Без std.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 */
#pragma once

#include <Rinegine/WIP/Graphics>

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;

namespace {

  using K::vec2;
  using K::vec3;
  using K::vec4;

  const vec3<float> Light = { 0.45f, 0.75f, 0.5f }; // нормализуется ниже

  vec3<float> light_dir() {
    static vec3<float> l = G::normalize(Light);
    return l;
  }

  /// Сглаживание профиля Chaikin (2 прохода достаточно для чайника).
  K::Array<vec2<float>> chaikin(const K::Array<vec2<float>>& in, int passes) {
    K::Array<vec2<float>> pts = in;
    for (int p = 0; p < passes; ++p) {
      K::Array<vec2<float>> out;
      out.push_back(pts[0]);
      for (size_t i = 0; i + 1 < pts.size(); ++i) {
        vec2<float> a = pts[i], b = pts[i + 1];
        out.push_back(vec2<float>(a.x * 0.75f + b.x * 0.25f, a.y * 0.75f + b.y * 0.25f));
        out.push_back(vec2<float>(a.x * 0.25f + b.x * 0.75f, a.y * 0.25f + b.y * 0.75f));
      }
      out.push_back(pts[pts.size() - 1]);
      pts = out;
    }
    return pts;
  }

  float shade(vec3<float> normal) {
    float d = G::dot(normal, light_dir());
    return 0.28f + 0.72f * (d > 0 ? d : 0);
  }

  /// Поверхность вращения профиля (r, y) вокруг оси Y.
  void lathe(const K::Array<vec2<float>>& profile, uint32_t seg,
             vec3<float> base, G::Mesh& m) {
    const uint32_t first = static_cast<uint32_t>(m.vertices.size());
    const size_t n = profile.size();
    const float pi = 3.14159265358979f;
    for (size_t i = 0; i < n; ++i) {
      vec2<float> prev = profile[i > 0 ? i - 1 : 0];
      vec2<float> next = profile[i + 1 < n ? i + 1 : n - 1];
      vec2<float> t = G::normalize(vec2<float>(next.x - prev.x, next.y - prev.y));
      vec2<float> nr(t.y, -t.x); // наружная нормаль профиля
      for (uint32_t s = 0; s <= seg; ++s) {
        float th = 2.0f * pi * static_cast<float>(s) / static_cast<float>(seg);
        float c = __builtin_cosf(th), sn = __builtin_sinf(th);
        G::Vertex v;
        v.position = vec3<float>(profile[i].x * c, profile[i].y, profile[i].x * sn);
        vec3<float> normal(nr.x * c, nr.y, nr.x * sn);
        float k = shade(normal);
        v.color = vec4<float>(base.x * k, base.y * k, base.z * k, 1);
        v.texcoord = vec2<float>(0, 0);
        m.vertices.push_back(v);
      }
    }
    for (uint32_t i = 0; i + 1 < n; ++i)
      for (uint32_t s = 0; s < seg; ++s) {
        uint32_t a = first + i * (seg + 1) + s;
        uint32_t b = a + seg + 1;
        m.indices.push_back(a); m.indices.push_back(b); m.indices.push_back(b + 1);
        m.indices.push_back(a); m.indices.push_back(b + 1); m.indices.push_back(a + 1);
      }
  }

  /// Трубка вдоль плоской кривой (x, y) с радиусами radii.
  void tube(const K::Array<vec2<float>>& path, const K::Array<float>& radii,
            uint32_t seg, vec3<float> base, G::Mesh& m) {
    const uint32_t first = static_cast<uint32_t>(m.vertices.size());
    const size_t n = path.size();
    const float pi = 3.14159265358979f;
    for (size_t i = 0; i < n; ++i) {
      vec2<float> prev = path[i > 0 ? i - 1 : 0];
      vec2<float> next = path[i + 1 < n ? i + 1 : n - 1];
      vec2<float> t = G::normalize(vec2<float>(next.x - prev.x, next.y - prev.y));
      vec3<float> N(t.y, -t.x, 0), B(0, 0, 1);
      for (uint32_t s = 0; s <= seg; ++s) {
        float th = 2.0f * pi * static_cast<float>(s) / static_cast<float>(seg);
        float c = __builtin_cosf(th), sn = __builtin_sinf(th);
        vec3<float> dir(N.x * c + B.x * sn, N.y * c + B.y * sn, N.z * c + B.z * sn);
        G::Vertex v;
        v.position = vec3<float>(path[i].x + dir.x * radii[i],
                                 path[i].y + dir.y * radii[i],
                                 dir.z * radii[i]);
        float k = shade(dir);
        v.color = vec4<float>(base.x * k, base.y * k, base.z * k, 1);
        v.texcoord = vec2<float>(0, 0);
        m.vertices.push_back(v);
      }
    }
    for (uint32_t i = 0; i + 1 < n; ++i)
      for (uint32_t s = 0; s < seg; ++s) {
        uint32_t a = first + i * (seg + 1) + s;
        uint32_t b = a + seg + 1;
        m.indices.push_back(a); m.indices.push_back(b); m.indices.push_back(b + 1);
        m.indices.push_back(a); m.indices.push_back(b + 1); m.indices.push_back(a + 1);
      }
  }

  G::Mesh build_teapot() {
    G::Mesh m;
    const vec3<float> ceramic(0.92f, 0.9f, 0.82f);

    K::Array<vec2<float>> body;
    body.push_back(vec2<float>(0.0f, 0.0f));
    body.push_back(vec2<float>(0.55f, 0.0f));
    body.push_back(vec2<float>(0.85f, 0.12f));
    body.push_back(vec2<float>(1.0f, 0.4f));
    body.push_back(vec2<float>(0.98f, 0.7f));
    body.push_back(vec2<float>(0.8f, 1.0f));
    body.push_back(vec2<float>(0.62f, 1.15f));
    body.push_back(vec2<float>(0.6f, 1.2f));
    lathe(chaikin(body, 2), 32, ceramic, m);

    K::Array<vec2<float>> lid;
    lid.push_back(vec2<float>(0.6f, 1.2f));
    lid.push_back(vec2<float>(0.55f, 1.27f));
    lid.push_back(vec2<float>(0.35f, 1.35f));
    lid.push_back(vec2<float>(0.12f, 1.4f));
    lid.push_back(vec2<float>(0.16f, 1.47f));
    lid.push_back(vec2<float>(0.0f, 1.52f));
    lathe(chaikin(lid, 2), 32, ceramic, m);

    K::Array<vec2<float>> spout;
    spout.push_back(vec2<float>(0.8f, 0.5f));
    spout.push_back(vec2<float>(1.1f, 0.6f));
    spout.push_back(vec2<float>(1.3f, 0.85f));
    spout.push_back(vec2<float>(1.5f, 1.15f));
    K::Array<vec2<float>> sp = chaikin(spout, 2);
    K::Array<float> sr;
    for (size_t i = 0; i < sp.size(); ++i)
      sr.push_back(0.2f - 0.13f * static_cast<float>(i) / static_cast<float>(sp.size() - 1));
    tube(sp, sr, 16, ceramic, m);

    K::Array<vec2<float>> handle;
    handle.push_back(vec2<float>(-0.62f, 1.0f));
    handle.push_back(vec2<float>(-1.15f, 1.05f));
    handle.push_back(vec2<float>(-1.35f, 0.7f));
    handle.push_back(vec2<float>(-1.1f, 0.35f));
    handle.push_back(vec2<float>(-0.8f, 0.3f));
    K::Array<vec2<float>> hp = chaikin(handle, 2);
    K::Array<float> hr;
    for (size_t i = 0; i < hp.size(); ++i) hr.push_back(0.07f);
    tube(hp, hr, 12, ceramic, m);

    return m;
  }

} // namespace
