cmake_minimum_required(VERSION 3.24)
project(KMSCAdventure VERSION 0.2.1 LANGUAGES C CXX)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
if(APPLE)
  set(SDL_SHARED OFF)
  set(SDL_STATIC ON)
endif()
FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.2.16/SDL3-3.2.16.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(SDL3 json)
add_library(engine engine/world.cpp)
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(engine PUBLIC nlohmann_json::nlohmann_json)
add_executable(kmsc_game game/main.cpp)
target_link_libraries(kmsc_game PRIVATE engine SDL3::SDL3)
if(WIN32)
  set_target_properties(kmsc_game PROPERTIES WIN32_EXECUTABLE TRUE)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/app.ico")
    target_sources(kmsc_game PRIVATE packaging/windows/app.rc)
    target_include_directories(kmsc_game PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows")
  endif()
  add_custom_command(TARGET kmsc_game POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:kmsc_game>)
endif()
set(game_asset_dir "$<TARGET_FILE_DIR:kmsc_game>/assets")
if(APPLE)
  set_target_properties(kmsc_game PROPERTIES
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "KMSC Adventure"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.seadevs.kmscadventure"
    MACOSX_BUNDLE_BUNDLE_NAME "KMSC Adventure"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_COPYRIGHT "SeaDevs")
  set(game_asset_dir "$<TARGET_BUNDLE_CONTENT_DIR:kmsc_game>/Resources/assets")
endif()
add_custom_command(TARGET kmsc_game POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "${game_asset_dir}"
  VERBATIM)
add_custom_target(copy_game_assets ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "${game_asset_dir}"
  DEPENDS kmsc_game
  COMMENT "Copying game assets"
  VERBATIM)
enable_testing()
add_executable(engine_tests tests/test_world.cpp)
target_link_libraries(engine_tests PRIVATE engine)
target_compile_definitions(engine_tests PRIVATE KMSC_TEST_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/assets")
add_test(NAME engine_tests COMMAND engine_tests)

# Keep the compiler runtime inside the application instead of requiring a
# separate Visual C++ redistributable installer on the target machine.
install(TARGETS kmsc_game RUNTIME DESTINATION . BUNDLE DESTINATION .)
if(WIN32)
  install(FILES $<TARGET_FILE:SDL3::SDL3> DESTINATION .)
  install(FILES packaging/windows/Check-for-updates.cmd packaging/windows/Check-for-updates.ps1 DESTINATION .)
endif()
if(NOT APPLE)
  install(DIRECTORY assets DESTINATION .)
endif()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/installed-version.txt" "${PROJECT_VERSION}\n")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/installed-version.txt" DESTINATION .)
set(CPACK_PACKAGE_NAME "KMSC Adventure")
set(CPACK_PACKAGE_VENDOR "SeaDevs")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "KMSC Adventure by SeaDevs")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "SeaDevs/KMSC Adventure")
set(CPACK_PACKAGE_EXECUTABLES "kmsc_game;KMSC Adventure")
set(CPACK_GENERATOR "WIX")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/app.ico")
  set(CPACK_WIX_PRODUCT_ICON "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/app.ico")
endif()
set(CPACK_WIX_UPGRADE_GUID "CD91965D-A0D2-4AC9-949B-1DAF9B8C6D92")
set(CPACK_WIX_PROPERTY_ARPURLINFOABOUT "https://github.com/v4jas2020/kmsc_game")
include(CPack)
