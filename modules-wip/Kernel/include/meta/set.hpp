#pragma once
/**
 * @file
 * @brief Umbrella include for the Meta config subsystem
 * (Rinegine::Kernel::Meta): lexer + Meta_Parser.
 *
 * Wired into the kernel chain after files.hpp (parse_file uses
 * FileLoad / RG_IsFile).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#include "lexer.hpp"
#include "parser.hpp"
#include "writer.hpp"