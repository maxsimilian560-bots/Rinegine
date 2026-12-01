#pragma once
/**
 * @file
 * @brief Агрегатор заголовков WIP-модуля Entity.
 *
 * Порядок: зависимости (Graphics+Sound) → определения → transform/коллизии
 * → компоненты → сущность → мир → материал → игрок.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "include.hpp"

#include "defined.hpp"

#include "transform.hpp"

#include "component.hpp"

#include "entity.hpp"

#include "world.hpp"

#include "material.hpp"

#include "player.hpp"