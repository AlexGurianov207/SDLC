cmake_minimum_required(VERSION 3.16)
project(GitSpectre VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test)

# ==============================================================================
# Core Library (Zero UI Dependencies — ADR-0001 / ADR-0004)
# ==============================================================================
add_library(GitSpectreCore STATIC
    src/core/Models.h
    src/core/IIngestionSource.h
    src/core/ZeroCodeGuard.h
    src/core/ZeroCodeGuard.cpp
    src/core/LocalGitReader.h
    src/core/LocalGitReader.cpp
    src/core/AnalyticsEngine.h
    src/core/AnalyticsEngine.cpp
    src/core/AnalysisWorker.h
    src/core/AnalysisWorker.cpp
)

target_include_directories(GitSpectreCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(GitSpectreCore PUBLIC Qt6::Core)

# ==============================================================================
# Desktop GUI Application (Qt 6 Widgets)
# ==============================================================================
add_executable(GitSpectre WIN32
    src/main.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/HeatmapWidget.h
    src/ui/HeatmapWidget.cpp
)

target_link_libraries(GitSpectre PRIVATE GitSpectreCore Qt6::Widgets)

# ==============================================================================
# Unit Tests (CTest)
# ==============================================================================
enable_testing()

add_executable(GitSpectreTests
    tests/test_analytics.cpp
)
target_link_libraries(GitSpectreTests PRIVATE GitSpectreCore Qt6::Test)

add_test(NAME GitSpectreCoreTests COMMAND GitSpectreTests)
