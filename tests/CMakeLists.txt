include(FetchContent)

FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
        URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
# MSVC: use the same runtime (/MD) as the rest of the project
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

add_executable(core_tests
        color/Mat3Test.cpp
        color/ChromaticityTest.cpp
        color/GammaTest.cpp
        color/ColorProfileTest.cpp
        color/PresetsTest.cpp
        color/ConverterTest.cpp
        color/SpectralLocusTest.cpp
)
target_link_libraries(core_tests PRIVATE color_core GTest::gtest_main)
color_set_warnings(core_tests)
# No Qt in these tests: skip the moc/uic steps added globally by qt_standard_project_setup()
set_target_properties(core_tests PROPERTIES AUTOMOC OFF AUTOUIC OFF)

gtest_discover_tests(core_tests DISCOVERY_MODE POST_BUILD)

# ---------- ui_tests: Qt widgets, rendered offscreen ----------
find_package(Qt6 REQUIRED COMPONENTS Test)
add_executable(ui_tests
        ui/main.cpp
        ui/ProfileEditorTest.cpp
        ui/MainWindowTest.cpp
        ui/ConversionControllerTest.cpp
        ui/ChromaticityDiagramTest.cpp
        ui/ColorSpaceMappingTest.cpp
        ui/EmbeddedProfileTest.cpp
        ui/HelpWindowTest.cpp
)
target_link_libraries(ui_tests PRIVATE color_ui Qt6::Test GTest::gtest)
color_set_warnings(ui_tests)

gtest_discover_tests(ui_tests
        DISCOVERY_MODE PRE_TEST
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
