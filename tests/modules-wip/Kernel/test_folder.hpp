#pragma once
/**
 * @file
 * @brief Tests for folder utilities (include/folder.hpp, src/folder.hpp).
 */

RGT_CASE(folder, is_directory) {
  CreateFolder(String(".rgk_tmp"));
  RGT_CHECK(isDirectory(String(".rgk_tmp")) == true);
  RGT_CHECK(isDirectory(String(".rgk_tmp/no_such_dir")) == false);
  Write(String(".rgk_tmp/folder_file.txt"), String("x"));
  RGT_CHECK(isDirectory(String(".rgk_tmp/folder_file.txt")) == false);
}

RGT_CASE(folder, create_folder) {
  RGT_CHECK(CreateFolder(String(".rgk_tmp")) == true); // parent
  RGT_CHECK(CreateFolder(String(".rgk_tmp/new_dir")) == true);
  RGT_CHECK(isDirectory(String(".rgk_tmp/new_dir")) == true);
}

RGT_CASE(folder, create_existing) {
  CreateFolder(String(".rgk_tmp"));
  CreateFolder(String(".rgk_tmp/existing"));
  RGT_CHECK(CreateFolder(String(".rgk_tmp/existing")) == true); // idempotent
}

RGT_CASE(folder, create_nested_fails) {
  CreateFolder(String(".rgk_tmp"));
  // CreateFolder wraps create_directory (single level): with a missing
  // parent the underlying std::filesystem call reports an OS error.
  bool threw = false;
  try {
    CreateFolder(String(".rgk_tmp/missing_parent/child"));
  }
  catch (std::filesystem::filesystem_error&) {
    threw = true;
  }
  RGT_CHECK(threw);
  RGT_CHECK(isDirectory(String(".rgk_tmp/missing_parent")) == false);
}
