cmake_minimum_required(VERSION 3.20)
project(MeanShiftOpenMP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# per le misure serve sempre la build ottimizzata
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Apple clang non ha OpenMP: uso la libomp installata con Homebrew
if(APPLE)
  set(LIBOMP_DIR "/opt/homebrew/opt/libomp")
  set(OpenMP_CXX_FLAGS "-Xpreprocessor -fopenmp -I${LIBOMP_DIR}/include")
  set(OpenMP_CXX_LIB_NAMES "omp")
  set(OpenMP_omp_LIBRARY "${LIBOMP_DIR}/lib/libomp.dylib")
endif()

find_package(OpenMP REQUIRED)

add_executable(meanshift src/main.cpp src/mean_shift.cpp)
target_link_libraries(meanshift PRIVATE OpenMP::OpenMP_CXX)

# istruzioni specifiche della CPU, servono per la vettorizzazione
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
  target_compile_options(meanshift PRIVATE -mcpu=native)
else()
  target_compile_options(meanshift PRIVATE -march=native)
endif()