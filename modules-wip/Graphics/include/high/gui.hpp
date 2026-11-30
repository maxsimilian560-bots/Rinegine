#pragma once
/**
 * @file
 * @brief GUI-крепление к краям экрана (перенос LINK_GUI_TYPE +
 * rgLoadGuiMatrix из 0.2.1 в новый стиль).
 *
 * GuiMatrix строит ортографическую матрицу с началом координат в выбранном
 * углу/краю/центре экрана: единицы — 2*scale на высоту экрана, X
 * корректируется аспектом (ширина = aspect*2*scale), Y направлен ВНИЗ
 * (top-якоря: y=0 сверху, отрицательные значения вниз; bottom-якоря: y=0
 * снизу, положительные вверх). Матрица грузится в View-слот, Projection
 * остаётся единичной — как rgLoadGuiMatrix грузила в rg_viewMat.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// Якорь GUI-объекта (аналог LINK_GUI_TYPE из 0.2.1).
  enum class GuiLink {
    NoLink,        ///< не GUI — рисуется обычной камерой сцены
    LeftTop,       ///< левый верхний угол
    LeftBottom,    ///< левый нижний угол
    LeftCenter,    ///< левый край, центр по вертикали
    RightTop,      ///< правый верхний угол
    RightBottom,   ///< правый нижний угол
    RightCenter,   ///< правый край, центр по вертикали
    CenterTop,     ///< верхний край, центр по горизонтали
    CenterBottom,  ///< нижний край, центр по горизонтали
    CenterCenter   ///< центр экрана
  };

  /**
   * @brief Ортографическая GUI-матрица с креплением к краю экрана.
   * @param link якорь; NoLink → единичная матрица
   * @param width/height размер поверхности в пикселях
   * @param scale масштаб единиц (2*scale на высоту экрана)
   *
   * Глубина: [0, 200*scale] — z=0 на ближней плоскости (GUI рисуется
   * поверх 3D; depth-функция бэкендов LEQUAL, порядок GUI-объектов —
   * порядок добавления в сцену). Отрицательный z отсекается.
   */
  inline mat4 GuiMatrix(GuiLink link, uint32_t width, uint32_t height,
                        float scale = 1.0f) {
    if (link == GuiLink::NoLink || height == 0)
      return mat4();
    const float aspect = static_cast<float>(width) / static_cast<float>(height);
    const float ax = aspect * 2.0f * scale; // полная ширина в GUI-единицах
    const float ay = 2.0f * scale;          // полная высота
    float l = 0, r = 0, b = 0, t = 0;
    switch (link) {
      case GuiLink::LeftTop:      l = 0;      r = ax;   b = -ay;  t = 0;   break;
      case GuiLink::LeftBottom:   l = 0;      r = ax;   b = 0;    t = ay;  break;
      case GuiLink::LeftCenter:   l = 0;      r = ax;   b = -scale; t = scale; break;
      case GuiLink::RightTop:     l = -ax;    r = 0;    b = -ay;  t = 0;   break;
      case GuiLink::RightBottom:  l = -ax;    r = 0;    b = 0;    t = ay;  break;
      case GuiLink::RightCenter:  l = -ax;    r = 0;    b = -scale; t = scale; break;
      case GuiLink::CenterTop:    l = -ax/2;  r = ax/2; b = -ay;  t = 0;   break;
      case GuiLink::CenterBottom: l = -ax/2;  r = ax/2; b = 0;    t = ay;  break;
      case GuiLink::CenterCenter: l = -ax/2;  r = ax/2; b = -scale; t = scale; break;
      case GuiLink::NoLink: break;
    }
    return ortho(l, r, b, t, 0.0f, 200.0f * scale);
  }

} // namespace Rinegine::Graphics