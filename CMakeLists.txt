cmake_minimum_required(VERSION 3.31)

project(Plus2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(pruebas_plus2
	tests/pruebas.cpp
	tests/implementacion.cpp
	tests/prueba_string.cpp
	tests/prueba_lista.cpp
	tests/prueba_dicc.cpp
	tests/prueba_ref.cpp
	tests/prueba_func.cpp
	tests/prueba_archivo.cpp
	tests/prueba_buffer.cpp
	tests/prueba_tablahash.cpp
	tests/prueba_conj.cpp
	tests/prueba_ruta.cpp
	tests/prueba_test.cpp
)

target_include_directories(pruebas_plus2 PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/plus2
)

enable_testing()
add_test(NAME pruebas_plus2 COMMAND pruebas_plus2)
