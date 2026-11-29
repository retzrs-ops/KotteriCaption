cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" OFF)
option(ENABLE_QT "Use Qt functionality" OFF)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

if(ENABLE_FRONTEND_API)
  find_package(obs-frontend-api REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
endif()

if(ENABLE_QT)
  find_package(Qt6 COMPONENTS Widgets Core Gui)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
  target_compile_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
  )
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    src/plugin-main.cpp
    src/caption-source.cpp
    src/caption-dock.cpp
    src/caption-dock.h
    src/renderer.cpp
    src/renderer.h
    src/pop.h
    src/templates.h
)
if(MSVC)
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE /utf-8)
endif()
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})

# 見た目の確かめ用 exe（OBS には依存しない）
if(ENABLE_QT)
  add_executable(render-test tools/render-test/main.cpp src/renderer.cpp src/renderer.h src/templates.h)
  target_link_libraries(render-test PRIVATE Qt6::Core Qt6::Gui)
  set_target_properties(
    render-test
    PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON AUTOMOC OFF
  )
  if(MSVC)
    target_compile_options(render-test PRIVATE /utf-8 /W4)
  endif()
  # windeployqt は無いので、Qt の dll と platforms/qwindows.dll を exe の隣へ写す
  if(WIN32)
    get_target_property(_qt_core_loc Qt6::Core IMPORTED_LOCATION_RELEASE)
    get_filename_component(_qt_bin "${_qt_core_loc}" DIRECTORY)
    get_filename_component(_qt_root "${_qt_bin}/.." ABSOLUTE)
    add_custom_command(
      TARGET render-test
      POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_qt_bin}/Qt6Core.dll" "${_qt_bin}/Qt6Gui.dll" "$<TARGET_FILE_DIR:render-test>"
      COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:render-test>/platforms"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_qt_root}/plugins/platforms/qwindows.dll" "$<TARGET_FILE_DIR:render-test>/platforms"
    )
  endif()
  # 説明ページの絵の素材を描く exe（tools/render-docs/make_docs.py が使う）
  add_executable(render-docs tools/render-docs/main.cpp src/renderer.cpp src/renderer.h src/pop.h)
  target_link_libraries(render-docs PRIVATE Qt6::Core Qt6::Gui)
  set_target_properties(render-docs PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON AUTOMOC OFF)
  if(MSVC)
    target_compile_options(render-docs PRIVATE /utf-8)
  endif()
  if(WIN32)
    add_custom_command(
      TARGET render-docs
      POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_qt_bin}/Qt6Core.dll" "${_qt_bin}/Qt6Gui.dll" "$<TARGET_FILE_DIR:render-docs>"
      COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:render-docs>/platforms"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_qt_root}/plugins/platforms/qwindows.dll" "$<TARGET_FILE_DIR:render-docs>/platforms"
    )
  endif()
endif()
