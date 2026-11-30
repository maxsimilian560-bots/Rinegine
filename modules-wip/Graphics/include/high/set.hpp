#pragma once
/**
 * @file
 * @brief Высокий уровень WIP Graphics: иерархия Object + Scene/Camera.
 *
 * Object (база) → Sprite / Object3D / MeshObject / Text / Background.
 * MeshObject — «мэш» иерархии (имя Mesh занято структурой данных в
 * backend/api.hpp). Зависит от med/ (Renderer/GetRenderer).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

#include "gui.hpp"
#include "object.hpp"
#include "sprite.hpp"
#include "object3d.hpp"
#include "mesh.hpp"
#include "text.hpp"
#include "background.hpp"
#include "camera.hpp"
#include "scene.hpp"