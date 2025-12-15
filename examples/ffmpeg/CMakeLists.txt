cmake_minimum_required(VERSION 3.13)

project(demo_wrapper)

set(CMAKE_CXX_STANDARD 11)

add_executable(demo_wrapper ffmpeg_ui_manager.c)
target_compile_options(demo_wrapper PRIVATE -g -Wall -Wextra)


find_package(PkgConfig)
foreach(LIB mpeghdec libavformat libavcodec)
  pkg_search_module(${LIB} REQUIRED ${LIB})
  target_include_directories(demo_wrapper PRIVATE ${${LIB}_INCLUDE_DIRS})
  target_compile_options(demo_wrapper PRIVATE ${${LIB}_CFLAGS_OTHER})
  target_link_libraries(demo_wrapper ${${LIB}_LIBRARIES})
  target_link_directories(demo_wrapper PRIVATE ${${LIB}_LIBRARY_DIRS})
endforeach()
