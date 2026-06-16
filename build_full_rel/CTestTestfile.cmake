# CMake generated Testfile for 
# Source directory: E:/VibeCoding/quick-phrase
# Build directory: E:/VibeCoding/quick-phrase/build_full_rel
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[phrase]=] "E:/VibeCoding/quick-phrase/build_full_rel/test_phrase.exe")
set_tests_properties([=[phrase]=] PROPERTIES  _BACKTRACE_TRIPLES "E:/VibeCoding/quick-phrase/CMakeLists.txt;96;add_test;E:/VibeCoding/quick-phrase/CMakeLists.txt;0;")
add_test([=[storage]=] "E:/VibeCoding/quick-phrase/build_full_rel/test_storage.exe")
set_tests_properties([=[storage]=] PROPERTIES  _BACKTRACE_TRIPLES "E:/VibeCoding/quick-phrase/CMakeLists.txt;101;add_test;E:/VibeCoding/quick-phrase/CMakeLists.txt;0;")
subdirs("spdlog")
subdirs("catch2")
