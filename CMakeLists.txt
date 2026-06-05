cmake_minimum_required(VERSION 3.29)
project(se_c_prog_png_ArtemWhite C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_PREFIX_PATH "C:/Users/aab12/OneDrive/абочий стол/ИТМО/ОП/laba_four/se-c-prog-png-ArtemWhite/vcpkg/installed/x64-windows")

find_package(PNG REQUIRED)
find_package(ZLIB REQUIRED)

include_directories(include)

add_executable(se_c_prog_png_ArtemWhite
    src/main.c
    src/image_process.c
    src/utils.c
)

target_include_directories(se_c_prog_png_ArtemWhite PRIVATE
    include
    ${PNG_INCLUDE_DIRS}
    ${ZLIB_INCLUDE_DIRS}
)

target_link_libraries(se_c_prog_png_ArtemWhite PRIVATE
    ${PNG_LIBRARIES}
    ${ZLIB_LIBRARIES}
)
