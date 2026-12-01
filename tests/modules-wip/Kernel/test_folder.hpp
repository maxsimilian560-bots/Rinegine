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
  // POSIX mkdir (single level): missing parent -> returns false (без throw).
  bool ok = CreateFolder(String(".rgk_tmp/missing_parent/child"));
  RGT_CHECK(!ok);
  RGT_CHECK(isDirectory(String(".rgk_tmp/missing_parent")) == false);
}
