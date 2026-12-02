#pragma once
/**
 * @brief Тесты ArgReader (удобное чтение аргументов).
 */

RGT_CASE(argreader, has_value) {
  Array<String> args;
  args.push_back(String("prog"));
  args.push_back(String("--help"));
  args.push_back(String("--target"));
  args.push_back(String("x86-64"));
  ArgReader r(args);
  RGT_CHECK(r.Count() == 4);
  RGT_CHECK(r.At(0) == "prog");
  RGT_CHECK(r.Has("--help"));
  RGT_CHECK(!r.Has("--init"));
  RGT_CHECK(r.Value("--target") == "x86-64");
  RGT_CHECK(r.Value("--missing", "def") == "def");
}

RGT_CASE(argreader, equals_form) {
  Array<String> args;
  args.push_back(String("prog"));
  args.push_back(String("--name=demo"));
  ArgReader r(args);
  RGT_CHECK(r.Value("--name") == "demo");
  RGT_CHECK(r.Has("--name=demo"));
}

RGT_CASE(argreader, positional) {
  Array<String> args;
  args.push_back(String("prog"));
  args.push_back(String("file.rgset"));
  args.push_back(String("--flag"));
  args.push_back(String("other"));
  ArgReader r(args);
  auto pos = r.Positional();
  RGT_CHECK(pos.size() == 2);
  RGT_CHECK(pos[0] == "file.rgset");
  RGT_CHECK(pos[1] == "other");
}

RGT_CASE(argreader, value_no_arg) {
  Array<String> args;
  args.push_back(String("prog"));
  args.push_back(String("--target"));
  ArgReader r(args);
  RGT_CHECK(r.Value("--target", "fallback") == "fallback");
}

RGT_CASE(argreader, main_folder) {
  // InitFolder идемпотентен (вызван EntryPoint при старте): повторный
  // вызов не меняет Folder; каталог всегда с завершающим разделителем.
  Main::InitFolder(String("/some/dir/prog"));
  String f = Main::Folder;
  RGT_CHECK(!f.empty());
  RGT_CHECK(f[f.size() - 1] == '/' || f[f.size() - 1] == '\\');
}