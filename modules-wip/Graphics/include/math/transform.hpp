#pragma once
/**
 * @file
 * @brief Матрицы преобразований: translate/rotate/scale, perspective/ortho/
 * frustum, lookAt. Стиль GLSL: translate(m,v) = m * T(v).
 *
 * Конвенция глубины:
 *  - perspective/ortho/frustum — clip-space z ∈ [-1,1] (OpenGL);
 *  - perspectiveZO/orthoZO — z ∈ [0,1] (Vulkan, DirectX).
 *
 * Все векторы — Kernel::vec3<float>, матрицы — статическая mat4.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsMath
 */

namespace Rinegine::Graphics {

  /// Матрица переноса на v.
  constexpr mat4 translation(Kernel::vec3<float> v) {
    mat4 out;
    out.m[3][0] = v.x;
    out.m[3][1] = v.y;
    out.m[3][2] = v.z;
    return out;
  }
  /// m * T(v) — перенос в локальных координатах m.
  constexpr mat4 translate(const mat4& m, Kernel::vec3<float> v) {
    return m * translation(v);
  }

  /// Матрица масштаба по осям.
  constexpr mat4 scaling(Kernel::vec3<float> v) {
    mat4 out;
    out.m[0][0] = v.x;
    out.m[1][1] = v.y;
    out.m[2][2] = v.z;
    return out;
  }
  /// m * S(v).
  constexpr mat4 scale(const mat4& m, Kernel::vec3<float> v) {
    return m * scaling(v);
  }

  /// Матрица поворота на angle_rad вокруг оси axis (нормализуется внутри).
  /// Формула Родрига; нулевая ось → единичная матрица.
  inline mat4 rotation(float angle_rad, Kernel::vec3<float> axis) {
    const float len = length(axis);
    if (len == 0.0f) return mat4();
    const Kernel::vec3<float> a = axis / len;
    const float c = __builtin_cosf(angle_rad);
    const float s = __builtin_sinf(angle_rad);
    const float t = 1.0f - c;
    mat4 out;
    out.m[0][0] = t * a.x * a.x + c;
    out.m[0][1] = t * a.x * a.y + s * a.z;
    out.m[0][2] = t * a.x * a.z - s * a.y;
    out.m[1][0] = t * a.x * a.y - s * a.z;
    out.m[1][1] = t * a.y * a.y + c;
    out.m[1][2] = t * a.y * a.z + s * a.x;
    out.m[2][0] = t * a.x * a.z + s * a.y;
    out.m[2][1] = t * a.y * a.z - s * a.x;
    out.m[2][2] = t * a.z * a.z + c;
    return out;
  }
  /// m * R(angle, axis).
  inline mat4 rotate(const mat4& m, float angle_rad, Kernel::vec3<float> axis) {
    return m * rotation(angle_rad, axis);
  }

  /// Перспективная проекция (OpenGL, z ∈ [-1,1]).
  /// fovy_rad — вертикальный угол обзора, aspect — width/height.
  inline mat4 perspective(float fovy_rad, float aspect, float znear, float zfar) {
    const float f = 1.0f / __builtin_tanf(fovy_rad * 0.5f);
    mat4 out = mat4::zero();
    out.m[0][0] = f / aspect;
    out.m[1][1] = f;
    out.m[2][2] = (zfar + znear) / (znear - zfar);
    out.m[2][3] = -1.0f;
    out.m[3][2] = (2.0f * zfar * znear) / (znear - zfar);
    return out;
  }

  /// Перспективная проекция (Vulkan/DirectX, z ∈ [0,1]).
  inline mat4 perspectiveZO(float fovy_rad, float aspect, float znear, float zfar) {
    const float f = 1.0f / __builtin_tanf(fovy_rad * 0.5f);
    mat4 out = mat4::zero();
    out.m[0][0] = f / aspect;
    out.m[1][1] = f;
    out.m[2][2] = zfar / (znear - zfar);
    out.m[2][3] = -1.0f;
    out.m[3][2] = (zfar * znear) / (znear - zfar);
    return out;
  }

  /// Ортографическая проекция (OpenGL, z ∈ [-1,1]).
  constexpr mat4 ortho(float left, float right, float bottom, float top,
                       float znear, float zfar) {
    mat4 out;
    out.m[0][0] = 2.0f / (right - left);
    out.m[1][1] = 2.0f / (top - bottom);
    out.m[2][2] = -2.0f / (zfar - znear);
    out.m[3][0] = -(right + left) / (right - left);
    out.m[3][1] = -(top + bottom) / (top - bottom);
    out.m[3][2] = -(zfar + znear) / (zfar - znear);
    return out;
  }

  /// Ортографическая проекция (Vulkan/DirectX, z ∈ [0,1]).
  constexpr mat4 orthoZO(float left, float right, float bottom, float top,
                         float znear, float zfar) {
    mat4 out;
    out.m[0][0] = 2.0f / (right - left);
    out.m[1][1] = 2.0f / (top - bottom);
    out.m[2][2] = -1.0f / (zfar - znear);
    out.m[3][0] = -(right + left) / (right - left);
    out.m[3][1] = -(top + bottom) / (top - bottom);
    out.m[3][2] = -znear / (zfar - znear);
    return out;
  }

  /// Произвольный усечённый конус (OpenGL, z ∈ [-1,1]).
  constexpr mat4 frustum(float left, float right, float bottom, float top,
                         float znear, float zfar) {
    mat4 out = mat4::zero();
    out.m[0][0] = (2.0f * znear) / (right - left);
    out.m[1][1] = (2.0f * znear) / (top - bottom);
    out.m[2][0] = (right + left) / (right - left);
    out.m[2][1] = (top + bottom) / (top - bottom);
    out.m[2][2] = -(zfar + znear) / (zfar - znear);
    out.m[2][3] = -1.0f;
    out.m[3][2] = -(2.0f * zfar * znear) / (zfar - znear);
    return out;
  }

  /// Видовая матрица: камера в eye, смотрит на center, up — направление вверх.
  inline mat4 lookAt(Kernel::vec3<float> eye, Kernel::vec3<float> center,
                     Kernel::vec3<float> up) {
    const Kernel::vec3<float> f = normalize(center - eye);
    const Kernel::vec3<float> s = normalize(cross(f, up));
    const Kernel::vec3<float> u = cross(s, f);
    mat4 out;
    out.m[0][0] = s.x;  out.m[1][0] = s.y;  out.m[2][0] = s.z;
    out.m[0][1] = u.x;  out.m[1][1] = u.y;  out.m[2][1] = u.z;
    out.m[0][2] = -f.x; out.m[1][2] = -f.y; out.m[2][2] = -f.z;
    out.m[3][0] = -dot(s, eye);
    out.m[3][1] = -dot(u, eye);
    out.m[3][2] = dot(f, eye);
    return out;
  }

} // namespace Rinegine::Graphics