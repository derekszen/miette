cmake_minimum_required(VERSION 3.21)
project(miette LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 Multimedia Svg Test)
find_package(LayerShellQt REQUIRED)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB miette_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM miette_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(miette_core STATIC ${miette_sources})
target_include_directories(miette_core PUBLIC src)
target_link_libraries(miette_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2
  Qt6::Multimedia Qt6::Svg LayerShellQt::Interface)
target_compile_options(miette_core PUBLIC -Wall -Wextra)

add_executable(miette src/main.cpp src/resources.qrc)
target_link_libraries(miette PRIVATE miette_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(miette_tests tests/miette_tests.cpp src/resources.qrc)
target_link_libraries(miette_tests PRIVATE miette_core Qt6::Test)
add_test(NAME miette_tests COMMAND miette_tests)
add_executable(companion_tests tests/companion_tests.cpp)
target_link_libraries(companion_tests PRIVATE miette_core Qt6::Test)
add_test(NAME companion_tests COMMAND companion_tests)
set_tests_properties(miette_tests companion_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS miette RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/miette.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/miette.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/miette)
