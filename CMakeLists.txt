cmake_minimum_required(VERSION 3.15)
project(kernel_sim LANGUAGES CXX)

# 🔹 Estándar C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 🔹 Incluir encabezados
include_directories(${CMAKE_SOURCE_DIR}/include)

# 🔹 Buscar automáticamente todos los .cpp
file(GLOB SOURCES "src/*.cpp")

# 🔹 Encontrar soporte de threads en MSVC
set(CMAKE_THREAD_PREFER_PTHREAD TRUE)
find_package(Threads REQUIRED)

# Forzar el runtime library para MSVC
if(MSVC)
    # Opciones: /MT = static, /MD = dynamic (DLL)
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MT")
    set(CMAKE_CXX_FLAGS_DEBUG   "${CMAKE_CXX_FLAGS_DEBUG} /MTd")
endif()


# 🔹 Crear ejecutable
add_executable(kernel_sim ${SOURCES})

# 🔹 Enlazar librerías de hilos y CRT
target_link_libraries(kernel_sim PRIVATE Threads::Threads)

# 🔹 Forzar compilación multihilo estática (evita error con _beginthreadex)
if(MSVC)
    target_compile_options(kernel_sim PRIVATE /EHsc /MT)
endif()

# 🔹 Intentar cerrar proceso antes de recompilar
add_custom_target(kill_kernel_sim
    COMMAND ${CMAKE_COMMAND} -E echo "Intentando cerrar kernel_sim.exe..."
    COMMAND taskkill /F /IM kernel_sim.exe >NUL 2>&1 || exit 0
    COMMENT "Terminando kernel_sim.exe si está corriendo..."
)

add_dependencies(kernel_sim kill_kernel_sim)
