cmake_minimum_required(VERSION 3.16)
project(AudioSpectrumAnalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(SDL2 REQUIRED)
find_package(fftw3f REQUIRED)

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${SDL2_INCLUDE_DIRS})

# Source files
set(SOURCES
    src/main.cpp
    src/audio_capture.cpp
    src/fft_processor.cpp
    src/visualizer.cpp
)

# Create executable
add_executable(audio_spectrum_analyzer ${SOURCES})

# Link libraries
target_link_libraries(audio_spectrum_analyzer
    ${SDL2_LIBRARIES}
    fftw3f
    wmme
    ole32
    oleaut32
    uuid
    avrt
)

# Platform-specific settings
if(WIN32)
    target_link_libraries(audio_spectrum_analyzer
        Mmdevapi
        Avrt
    )
endif()

# Compiler flags
if(MSVC)
    target_compile_options(audio_spectrum_analyzer PRIVATE /W4 /fp:fast)
else()
    target_compile_options(audio_spectrum_analyzer PRIVATE -Wall -Wextra -O3)
endif()

# Output
set_target_properties(audio_spectrum_analyzer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

message(STATUS "Build configuration:")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  SDL2: ${SDL2_LIBRARIES}")
message(STATUS "  FFTW3: fftw3f")
