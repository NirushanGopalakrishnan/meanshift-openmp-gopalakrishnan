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

# build di controllo, in una cartella a parte: cmake -S . -B build-asan -DSANITIZE=address,undefined
set(SANITIZE "" CACHE STRING "thread oppure address,undefined")
if(SANITIZE)
  add_compile_options(-fsanitize=${SANITIZE} -g -O1 -fno-omit-frame-pointer)
  add_link_options(-fsanitize=${SANITIZE})
endif()

add_executable(meanshift src/main.cpp src/mean_shift.cpp src/mean_shift_simd.cpp)
target_link_libraries(meanshift PRIVATE OpenMP::OpenMP_CXX)
target_compile_options(meanshift PRIVATE -Wall)

# stesso programma con la vettorizzazione spenta, per vedere quanto conta
add_executable(meanshift_senza_simd src/main.cpp src/mean_shift.cpp src/mean_shift_simd.cpp)
target_link_libraries(meanshift_senza_simd PRIVATE OpenMP::OpenMP_CXX)
target_compile_definitions(meanshift_senza_simd PRIVATE VETTORIZZA=false)
target_compile_options(meanshift_senza_simd PRIVATE -Wall -fno-tree-vectorize -fno-tree-slp-vectorize)

# prova separata: critical, atomic e reduction
add_executable(sincronizzazione src/sincronizzazione.cpp)
target_link_libraries(sincronizzazione PRIVATE OpenMP::OpenMP_CXX)
target_compile_options(sincronizzazione PRIVATE -Wall)

# istruzioni specifiche della CPU, servono per la vettorizzazione
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
  set(OPZIONE_CPU -mcpu=native)
else()
  set(OPZIONE_CPU -march=native)
endif()
target_compile_options(meanshift PRIVATE ${OPZIONE_CPU})
target_compile_options(meanshift_senza_simd PRIVATE ${OPZIONE_CPU})

# con -ffast-math il compilatore può vettorizzare anche exp; solo per la versione SIMD
set(OPZIONI_SIMD -ffast-math)
if(APPLE)
  # exp vettorizzata della libreria di sistema di Apple, se il compilatore la supporta
  include(CheckCXXCompilerFlag)
  check_cxx_compiler_flag("-fveclib=Darwin_libsystem_m" HA_EXP_VETTORIZZATA)
  if(HA_EXP_VETTORIZZATA)
    list(APPEND OPZIONI_SIMD -fveclib=Darwin_libsystem_m)
  endif()
endif()
set_source_files_properties(src/mean_shift_simd.cpp PROPERTIES COMPILE_OPTIONS "${OPZIONI_SIMD}")