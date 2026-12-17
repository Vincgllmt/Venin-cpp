cmake_minimum_required(VERSION 3.25)
project(Venin VERSION 0.1.0 DESCRIPTION "Trainer pour jeux solo" LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Venin utilise l'API Windows : Windows uniquement.")
endif()
if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Compile en 64 bits (x64) : un build 32 bits ne peut pas lire un jeu 64 bits.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Cœur générique : tout ce qui marche sur n'importe quel processus ---------
add_library(venin_core STATIC
    src/core/Text.cpp
    src/core/Error.cpp
    src/core/Process.cpp
    src/core/Address.cpp
)
target_include_directories(venin_core PUBLIC include)
target_compile_definitions(venin_core PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
if(MSVC)
    target_compile_options(venin_core PUBLIC /utf-8 /permissive- /W4)
endif()

# --- Interface en ligne de commande (en attendant l'interface ImGui) ----------
add_executable(venin src/cli/main.cpp)
target_link_libraries(venin PRIVATE venin_core)
target_compile_definitions(venin PRIVATE VENIN_VERSION="${PROJECT_VERSION}")

# --- Tests ---------------------------------------------------------------------
option(VENIN_BUILD_TESTS "Compiler les tests" ON)
if(VENIN_BUILD_TESTS)
    enable_testing()
    add_executable(venin_tests tests/test_core.cpp)
    target_link_libraries(venin_tests PRIVATE venin_core)
    add_test(NAME core COMMAND venin_tests)
endif()
