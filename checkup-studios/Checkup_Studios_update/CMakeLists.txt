cmake_minimum_required(VERSION 3.22)
# One Mac app for both Apple Silicon and Intel. Must be set before project().
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(CheckupStudios VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Uses a local JUCE checkout if JUCE_DIR is given, otherwise downloads it.
if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory("${JUCE_DIR}" juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_gui_app(CheckupStudios PRODUCT_NAME "Checkup Studios" COMPANY_NAME "Checkup"
  MICROPHONE_PERMISSION_ENABLED TRUE                              # macOS asks before recording
  MICROPHONE_PERMISSION_TEXT "Checkup Studios records from your microphone or audio interface."
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/icon_big.png"      # .exe and .app icon
  ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Source/icon_small.png") # tighter crop for tiny sizes
juce_add_binary_data(CuAssets SOURCES Source/logo.png)           # logo shown inside the app
juce_generate_juce_header(CheckupStudios)
target_sources(CheckupStudios PRIVATE Source/Main.cpp)
target_compile_definitions(CheckupStudios PRIVATE
  JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:CheckupStudios,JUCE_PRODUCT_NAME>"
  JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:CheckupStudios,JUCE_VERSION>")
if(MSVC)
  set_property(TARGET CheckupStudios CuAssets PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
target_link_libraries(CheckupStudios
  PRIVATE CuAssets juce::juce_audio_utils juce::juce_audio_processors juce::juce_audio_formats
  PUBLIC juce::juce_recommended_config_flags)
