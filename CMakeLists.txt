cmake_minimum_required(VERSION 3.19)

# ============================================================================
#  Explayer — медиаплеер на Qt 6.9 / C++20 с бэкендом libVLC
# ============================================================================

# ---- Версия (4 компонента — совместимость с Windows FILEVERSION) ----
set(EXPLAYER_VERSION_MAJOR 0)
set(EXPLAYER_VERSION_MINOR 2)
set(EXPLAYER_VERSION_PATCH 1)
set(EXPLAYER_VERSION_TWEAK 0)

project(explayer
    VERSION ${EXPLAYER_VERSION_MAJOR}.${EXPLAYER_VERSION_MINOR}.${EXPLAYER_VERSION_PATCH}.${EXPLAYER_VERSION_TWEAK}
    DESCRIPTION "Explayer - media player based on Qt 6 and libVLC"
    LANGUAGES CXX
)

# ---- Qt autogen ----
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- C++20 ----
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---- Версия приложения ----
set(ver "${PROJECT_VERSION}")
set(VER_FULL "${PROJECT_VERSION}")
string(REPLACE "." ";" VER_LIST "${VER_FULL}")
list(GET VER_LIST 0 VER_MAJOR)
list(GET VER_LIST 1 VER_MINOR)
list(GET VER_LIST 2 VER_PATCH)
list(GET VER_LIST 3 VER_TWEAK)

# Числовая версия через запятые — для Windows VERSIONINFO / FILEVERSION
set(APPLICATION_VERSION_RC "${VER_MAJOR},${VER_MINOR},${VER_PATCH},${VER_TWEAK}")

# ---- App metadata ----
set(APPLICATION_NAME "explayer")
set(APPLICATION_VERSION "${ver}")
set(APPLICATION_COMPANY "Typestart")
set(APPLICATION_PRODUCT "Explayer")
set(APPLICATION_COPYRIGHT "Ivan <mail@typestart.ru>")
set(APPLICATION_DESCRIPTION "Explayer media player")
string(MD5 APPLICATION_NAME_HASH "${APPLICATION_NAME}.${PROJECT_VERSION}")

add_compile_definitions(
    APPLICATION_NAME="${APPLICATION_NAME}"
    APPLICATION_VERSION="${APPLICATION_VERSION}"
    APPLICATION_COMPANY="${APPLICATION_COMPANY}"
    APPLICATION_PRODUCT="${APPLICATION_PRODUCT}"
    APPLICATION_COPYRIGHT="${APPLICATION_COPYRIGHT}"
    APPLICATION_DESCRIPTION="${APPLICATION_DESCRIPTION}"
    APPLICATION_NAME_HASH="${APPLICATION_NAME_HASH}"
    APPLICATION_VERSION_RC="${APPLICATION_VERSION_RC}"
)

# ============================================================================
#  Платформа и каталоги вывода
#  Все промежуточные файлы (obj, lib, pdb и т.п.) -> build/<OS>/tmp
#  Исполняемый файл (и только он) -> build/<OS>/(release|debug)
# ============================================================================
if(WIN32)
    set(EXPLAYER_OS "win32")
    set(VLC_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/windows/vlc")
elseif(UNIX AND NOT APPLE)
    set(EXPLAYER_OS "linux")
else()
    message(FATAL_ERROR "Explayer: поддерживаются только Windows и Linux")
endif()

set(EXPLAYER_BUILD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/${EXPLAYER_OS}")
set(EXPLAYER_TMP_DIR "${EXPLAYER_BUILD_ROOT}/tmp")

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${EXPLAYER_TMP_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${EXPLAYER_TMP_DIR}")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${EXPLAYER_TMP_DIR}")

if(CMAKE_CONFIGURATION_TYPES)
    # Многоконфигурационные генераторы (Visual Studio, Ninja Multi-Config, Xcode)
    foreach(cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        if(cfg STREQUAL "DEBUG")
            set(_cfg_dir "debug")
        else()
            set(_cfg_dir "release")
        endif()
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfg} "${EXPLAYER_BUILD_ROOT}/${_cfg_dir}")
        set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${cfg} "${EXPLAYER_TMP_DIR}")
        set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${cfg} "${EXPLAYER_TMP_DIR}")
        set(CMAKE_PDB_OUTPUT_DIRECTORY_${cfg} "${EXPLAYER_TMP_DIR}")
    endforeach()
else()
    # Одноконфигурационные генераторы (Ninja, Makefiles, MinGW)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(EXPLAYER_CONFIG_DIR "debug")
    else()
        set(EXPLAYER_CONFIG_DIR "release")
    endif()
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${EXPLAYER_BUILD_ROOT}/${EXPLAYER_CONFIG_DIR}")
endif()

file(MAKE_DIRECTORY "${EXPLAYER_TMP_DIR}")

# ============================================================================
#  Qt 6
# ============================================================================
find_package(Qt6 6.9 REQUIRED COMPONENTS Core Widgets Network Sql LinguistTools)

# ============================================================================
#  Исходники: всё из /src (cpp, h, ui, qrc)
# ============================================================================
set(EXPLAYER_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${EXPLAYER_SRC_DIR}/*.cpp"
    "${EXPLAYER_SRC_DIR}/*.h"
    "${EXPLAYER_SRC_DIR}/*.ui"
    "${EXPLAYER_SRC_DIR}/*.qrc"
)

if(NOT PROJECT_SOURCES)
    message(FATAL_ERROR "Explayer: в каталоге src/ не найдено ни одного файла (cpp/h/ui/qrc)")
endif()

# Поиск .ui для AUTOUIC по всему дереву src/
set(CMAKE_AUTOUIC_SEARCH_PATHS "${EXPLAYER_SRC_DIR}")
foreach(_ui_file IN LISTS PROJECT_SOURCES)
    if(_ui_file MATCHES "\\.ui$")
        get_filename_component(_ui_dir "${_ui_file}" DIRECTORY)
        list(APPEND CMAKE_AUTOUIC_SEARCH_PATHS "${_ui_dir}")
    endif()
endforeach()
list(REMOVE_DUPLICATES CMAKE_AUTOUIC_SEARCH_PATHS)

# ============================================================================
#  Цель
# ============================================================================
qt_add_executable("${APPLICATION_NAME}"
    ${PROJECT_SOURCES}
)

target_compile_features("${APPLICATION_NAME}" PRIVATE cxx_std_20)

target_include_directories("${APPLICATION_NAME}" PRIVATE
    "${EXPLAYER_SRC_DIR}"
)

target_link_libraries("${APPLICATION_NAME}" PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
)

# ============================================================================
#  Сторонние библиотеки: libVLC
# ============================================================================
if(WIN32)
    # Windows: SDK лежит в third_party/windows/vlc
    target_include_directories("${APPLICATION_NAME}" PRIVATE
        "${VLC_SDK_DIR}/include"
    )
    target_link_libraries("${APPLICATION_NAME}" PRIVATE
        "${VLC_SDK_DIR}/lib/libvlc.lib"
        "${VLC_SDK_DIR}/lib/libvlccore.lib"
    )

    set_target_properties("${APPLICATION_NAME}" PROPERTIES
        WIN32_EXECUTABLE TRUE
    )

    if(MSVC)
        add_compile_options(/utf-8)
    endif()
elseif(UNIX AND NOT APPLE)
    # Linux: libVLC берём из установленных пакетов через pkg-config
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBVLC REQUIRED IMPORTED_TARGET libvlc)
    target_link_libraries("${APPLICATION_NAME}" PRIVATE
        PkgConfig::LIBVLC
    )
endif()

# ============================================================================
#  Переводы (Qt Linguist): .ts -> .qm, .qm встраиваются в ресурсы :/i18n
#  Обновление .ts: цель update_translations (lupdate)
# ============================================================================
set(EXPLAYER_TS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/translations")
set(EXPLAYER_TS_FILES
    "${EXPLAYER_TS_DIR}/explayer_ru.ts"
)

qt_add_translations("${APPLICATION_NAME}"
    TS_FILES ${EXPLAYER_TS_FILES}
    RESOURCE_PREFIX "/i18n"
    LUPDATE_OPTIONS -no-obsolete
)

# ============================================================================
#  Чтобы в build/<OS>/(release|debug) не появлялось ничего кроме exe
# ============================================================================
if(MSVC)
    # отключаем инкрементальный линкер (.ilk-файлы)
    add_link_options(/INCREMENTAL:NO)
endif()
