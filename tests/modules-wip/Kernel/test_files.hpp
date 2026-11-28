#pragma once
/**
 * @file
 * @brief Tests for file utilities: FileLoad, RG_IsFile, GetTypePath,
 * FileFinder and the Write helper (include/files.hpp, src/files.hpp).
 *
 * Write() is defined in src/files.hpp but not declared in the public
 * header, so it is forward-declared here. The Read() template is only
 * defined in src/files.hpp and cannot be instantiated from a user TU;
 * it is therefore not covered (see README.md).
 */

namespace Rinegine::Kernel {
  void Write(Rinegine::Kernel::String path, const Rinegine::Kernel::String& in);
}

RGT_CASE(files, file_load) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/files_load.txt");
  Write(path, String("line1\nline2\n"));
  String content = FileLoad(path);
  RGT_CHECK(content == "line1\nline2\n");
  RGT_CHECK(content.size() == 12);
}

RGT_CASE(files, file_load_missing) {
  String content = FileLoad(String(".rgk_tmp/no_such_file.txt"));
  RGT_CHECK(content == RG_ERROR_STRING);
  RGT_CHECK(content == "E6filenofound");
}

RGT_CASE(files, file_load_quoted) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/files_quoted.txt");
  Write(path, String("quoted"));
  // FileLoad strips surrounding quotes (and prints the path; capture it)
  Tests::StdoutCapture cap(String(".rgk_tmp/files_quoted_out.txt"));
  String content = FileLoad(String("\"") + path + "\"");
  cap.finish();
  RGT_CHECK(content == "quoted");
}

RGT_CASE(files, is_file) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/files_is.txt");
  Write(path, String("x"));
  RGT_CHECK(RG_IsFile(path) == true);
  RGT_CHECK(RG_IsFile(String(".rgk_tmp/no_such_file.txt")) == false);
  RGT_CHECK(RG_IsFile(String("")) == false);
}

RGT_CASE(files, get_type_path) {
  RGT_CHECK(GetTypePath(String("a/b/c.txt")) == "txt");
  RGT_CHECK(GetTypePath(String("archive.tar.gz")) == "gz");
  RGT_CHECK(GetTypePath(String("noext")) == "");
  RGT_CHECK(GetTypePath(String("")) == "");
  RGT_CHECK(GetTypePath(String(".hidden")) == "hidden");
  // quirk: the scan does not stop at path separators, so a dot in a
  // directory name wins over the (absent) extension of the file name
  RGT_CHECK(GetTypePath(String("dir.d/file")) == "d/file");
}

RGT_CASE(files, file_finder) {
  CreateFolder(String(".rgk_tmp"));
  CreateFolder(String(".rgk_tmp/finder"));
  Write(String(".rgk_tmp/finder/alpha.txt"), String("a"));
  Write(String(".rgk_tmp/finder/beta.txt"), String("b"));

  FileFinder finder;
  RGT_CHECK(finder.eof() == false);
  FileFindType* ent = finder.init(String(".rgk_tmp/finder"));
  RGT_REQUIRE(ent != nullptr);

  bool saw_alpha = false, saw_beta = false;
  int count = 0;
  while (ent != nullptr) {
    String name = ent->get_name();
    if (name == "alpha.txt") saw_alpha = true;
    if (name == "beta.txt") saw_beta = true;
    ++count;
    ent = finder.next();
  }
  RGT_CHECK(saw_alpha);
  RGT_CHECK(saw_beta);
  RGT_CHECK(count >= 2);
  RGT_CHECK(finder.eof() == true);
  finder.close();
  RGT_CHECK(finder.eof() == false);
}

RGT_CASE(files, file_finder_missing_dir) {
  FileFinder finder;
  RGT_CHECK(finder.init(String(".rgk_tmp/no_such_dir")) == nullptr);
  RGT_CHECK(finder.eof() == true);
}

RGT_CASE(files, write_helper) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/files_write.txt");
  Write(path, String("written"));
  RGT_CHECK(FileLoad(path) == "written");
  Write(path, String("over"));
  RGT_CHECK(FileLoad(path) == "over"); // truncates
}
