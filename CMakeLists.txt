cmake_minimum_required(VERSION 3.22)
project(BlantoWave VERSION 2.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(BlantoWave
  COMPANY_NAME "Blanto"
  PLUGIN_MANUFACTURER_CODE Blnt
  PLUGIN_CODE Bwav
  FORMATS VST3 Standalone
  PRODUCT_NAME "Blanto Wave"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth)

juce_add_binary_data(BlantoAssets SOURCES Assets/Serif.ttf Assets/SerifItalic.ttf Assets/Mono.ttf Assets/MonoMedium.ttf)
set_target_properties(BlantoAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

set(SRC Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(BlantoWave PRIVATE ${SRC})
target_compile_definitions(BlantoWave PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BlantoWave PRIVATE BlantoAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)

option(BUILD_TESTS "offline test" OFF)
if(BUILD_TESTS)
  juce_add_console_app(RenderTest)
  target_sources(RenderTest PRIVATE tests/render.cpp ${SRC})
  target_compile_definitions(RenderTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Blanto Wave" JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(RenderTest PRIVATE BlantoAssets juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()
