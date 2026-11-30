#pragma once
/**
 * @file
 * @brief Scene — список объектов + камера; отрисовка всего списка через
 * текущий бэкенд и runtime-переключение API с авто-пересозданием ресурсов.
 *
 * Scene владеет объектами (Add принимает владение, деструктор удаляет).
 * Порядок отрисовки — порядок добавления (фон добавляйте первым).
 * SwitchBackend(api) = Renderer::SwitchBackend + OnBackendChanged всем
 * объектам; вызывать на границе кадра (после EndFrame).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// Сцена: владеет объектами, применяет камеру, рисует список.
  class Scene {
  public:
    Camera camera; ///< камера сцены
    float gui_scale = 1.0f; ///< масштаб GUI-единиц (2*gui_scale на высоту экрана)

    Scene() = default;
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;
    ~Scene() { Clear(); }

    /// Добавить объект (сцена берёт владение). Возвращает тот же указатель.
    Object* Add(Object* obj) {
      m_objects.push_back(obj);
      return obj;
    }

    /// Убрать объект из сцены и удалить его.
    void Remove(Object* obj) {
      for (size_t i = 0; i < m_objects.size(); ++i) {
        if (m_objects[i] == obj) {
          m_objects.erase(i);
          delete obj;
          return;
        }
      }
    }

    /// Удалить все объекты.
    void Clear() {
      for (size_t i = 0; i < m_objects.size(); ++i)
        delete m_objects[i];
      m_objects.resize(0);
    }

    size_t Count() const { return m_objects.size(); }
    Object* At(size_t i) { return m_objects[i]; }

    /// Применить камеру и отрисовать все видимые объекты: сначала обычные
    /// (3D/2D с камерой), затем GUI-проход — объекты с gui_link != None
    /// со своей орто-матрицей крепления (View-слот, Projection единичная).
    void Draw() {
      Renderer& r = GetRenderer();
      camera.Apply();
      for (size_t i = 0; i < m_objects.size(); ++i)
        if (m_objects[i]->visible && m_objects[i]->gui_link == GuiLink::NoLink)
          m_objects[i]->Draw();
      for (size_t i = 0; i < m_objects.size(); ++i) {
        Object* obj = m_objects[i];
        if (!obj->visible || obj->gui_link == GuiLink::NoLink)
          continue;
        r.SetMatrixMode(MatrixMode::View);
        r.LoadMatrixf(GuiMatrix(obj->gui_link, r.Params().width, r.Params().height, gui_scale));
        r.SetMatrixMode(MatrixMode::Projection);
        r.LoadIdentity();
        obj->Draw();
      }
    }

    /// Сообщить объектам о смене бэкенда (хэндлы обнуляются).
    void OnBackendChanged() {
      for (size_t i = 0; i < m_objects.size(); ++i)
        m_objects[i]->OnBackendChanged();
    }

    /**
     * @brief Переключить бэкенд и пересоздать ресурсы объектов.
     * @return false если кадр открыт или Init нового бэкенда провален.
     */
    bool SwitchBackend(Api api) {
      if (!GetRenderer().SwitchBackend(api))
        return false;
      OnBackendChanged();
      return true;
    }

  private:
    Kernel::Array<Object*> m_objects;
  };

} // namespace Rinegine::Graphics