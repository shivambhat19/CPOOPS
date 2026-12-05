cmake_minimum_required(VERSION 3.20)
project(ElementalLegends VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32 AND NOT CMAKE_PREFIX_PATH)
    if(EXISTS "C:/msys64/ucrt64/lib/cmake/SFML")
        list(APPEND CMAKE_PREFIX_PATH "C:/msys64/ucrt64")
    elseif(EXISTS "C:/msys64/mingw64/lib/cmake/SFML")
        list(APPEND CMAKE_PREFIX_PATH "C:/msys64/mingw64")
    endif()
endif()

find_package(SFML 3.0.2 COMPONENTS Graphics Window System Audio REQUIRED)

set(GAME_SOURCES
    src/main.cpp
    src/Game.cpp
    src/Character.cpp
    src/Warrior.cpp
    src/Mage.cpp
    src/Assassin.cpp
    src/FrostKnight.cpp
    src/Enemy.cpp
    src/Boss.cpp
    src/BattleSystem.cpp
    src/Inventory.cpp
    src/UIManager.cpp
)

add_executable(ElementalLegends ${GAME_SOURCES})

target_include_directories(ElementalLegends PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(ElementalLegends PRIVATE
    EL_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(ElementalLegends PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Audio
)

if(MSVC)
    target_compile_options(ElementalLegends PRIVATE /W4 /permissive-)
else()
    target_compile_options(ElementalLegends PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy assets folder beside the built executable
add_custom_command(TARGET ElementalLegends POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:ElementalLegends>/assets"
    COMMENT "Copying assets directory to output directory"
)

# Copy SFML and MinGW runtime DLLs beside the executable on Windows so it runs standalone
if(WIN32)
    add_custom_command(TARGET ElementalLegends POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:ElementalLegends>
            $<TARGET_FILE_DIR:ElementalLegends>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying direct runtime DLLs"
    )

    if(EXISTS "C:/msys64/ucrt64/bin")
        set(MSYS_BIN_DIR "C:/msys64/ucrt64/bin")
    elseif(EXISTS "C:/msys64/mingw64/bin")
        set(MSYS_BIN_DIR "C:/msys64/mingw64/bin")
    endif()

    if(DEFINED MSYS_BIN_DIR)
        foreach(DEP_DLL
            libgcc_s_seh-1.dll
            libstdc++-6.dll
            libwinpthread-1.dll
            libfreetype-6.dll
            libharfbuzz-0.dll
            libgraphite2.dll
            libglib-2.0-0.dll
            libintl-8.dll
            libiconv-2.dll
            libpcre2-8-0.dll
            libpng16-16.dll
            libbz2-1.dll
            libbrotlidec.dll
            libbrotlicommon.dll
            zlib1.dll
            libFLAC.dll
            libogg-0.dll
            libvorbis-0.dll
            libvorbisenc-2.dll
            libvorbisfile-3.dll
        )
            if(EXISTS "${MSYS_BIN_DIR}/${DEP_DLL}")
                add_custom_command(TARGET ElementalLegends POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${MSYS_BIN_DIR}/${DEP_DLL}"
                        "$<TARGET_FILE_DIR:ElementalLegends>/${DEP_DLL}"
                )
            endif()
        endforeach()
    endif()
endif()
