cmake_minimum_required(VERSION 3.20)
project(BiblioService VERSION 2.0.1 LANGUAGES CXX)

if(NOT MSVC)
  message(FATAL_ERROR "Проєкт використовує Win32 API і збирається компілятором MSVC (Visual Studio 2022).")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Статична CRT: окремо встановлювати VC++ Redistributable не потрібно
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options(/utf-8 /W3)

# Кожен випуск — окремий виконуваний файл зі своїм набором функцій (див. src/version.h).
function(add_biblio_release TARGET RELEASE)
  add_executable(${TARGET} WIN32 src/main.cpp src/version.h src/ui_forms.hpp src/mysql_gateway.hpp src/credentials.hpp)
  target_include_directories(${TARGET} PRIVATE src)
  target_compile_definitions(${TARGET} PRIVATE UNICODE _UNICODE BIBLIO_RELEASE=${RELEASE})
  target_link_libraries(${TARGET} PRIVATE comctl32 crypt32)
endfunction()

add_biblio_release(BiblioService_1_0_0 100)   # Книги, Читачі, Постачальники
add_biblio_release(BiblioService_2_0_0 200)   # + CD/Відео/Аудіо, Конференції, Платні послуги, MySQL, видача
add_biblio_release(BiblioService_2_0_1 201)   # + Журнал аудиту, картка читача, бронювання, прострочені, довідка

# Тести модуля паролів: cmake --build build --config Release --target credentials_tests ; ctest -C Release
enable_testing()
add_executable(credentials_tests tests/credentials_tests.cpp)
target_include_directories(credentials_tests PRIVATE src)
add_test(NAME credentials COMMAND credentials_tests)
