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

RGT_CASE(folder, remove_recursive) {
  CreateFolder(String(".rgk_tmp/rm_tree"));
  CreateFolder(String(".rgk_tmp/rm_tree/sub"));
  Write(String(".rgk_tmp/rm_tree/a.txt"), String("a"));
  Write(String(".rgk_tmp/rm_tree/sub/b.txt"), String("b"));
  RGT_CHECK(RemoveFolder(String(".rgk_tmp/rm_tree")));
  RGT_CHECK(!isDirectory(String(".rgk_tmp/rm_tree")));
  RGT_CHECK(!RG_IsFile(String(".rgk_tmp/rm_tree/sub/b.txt")));
}

RGT_CASE(folder, remove_missing_ok) {
  RGT_CHECK(RemoveFolder(String(".rgk_tmp/no_such_path")));
}

RGT_CASE(folder, remove_single_file) {
  CreateFolder(String(".rgk_tmp"));
  Write(String(".rgk_tmp/rm_file.txt"), String("x"));
  RGT_CHECK(RG_IsFile(String(".rgk_tmp/rm_file.txt")));
  RGT_CHECK(RemoveFolder(String(".rgk_tmp/rm_file.txt")));
  RGT_CHECK(!RG_IsFile(String(".rgk_tmp/rm_file.txt")));
}
