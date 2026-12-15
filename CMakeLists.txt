cmake_minimum_required(VERSION 3.20)
project(Logistar_game)
#--------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
#--------------------------------------
set(CMAKE_INSTALL_RPATH "$ORIGIN")
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
#--------------------------------------
option(BUILD_TESTS "Build unit tests" OFF)
#-----find_sources---------------------
file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS "src/*.c" "src/*.cpp" "third_party/*.c" "third_party/*.cpp")
add_executable(${PROJECT_NAME} ${SOURCE_FILES})
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
"${CMAKE_CURRENT_SOURCE_DIR}/third_party" "${CMAKE_CURRENT_SOURCE_DIR}/libs/include" )
#------OS_settings---------------------
if(WIN32)
    set(LIBS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/MSVC_lib")
    target_link_directories(${PROJECT_NAME} PRIVATE ${LIBS_DIR})
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "${LIBS_DIR}/SDL3.lib"
        "${LIBS_DIR}/SDL3_mixer.lib")
elseif(UNIX AND NOT APPLE)
    set(LIBS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/GCC_so")
    target_link_directories(${PROJECT_NAME} PRIVATE ${LIBS_DIR})
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "${LIBS_DIR}/libSDL3.so.0"
        "${LIBS_DIR}/libSDL3_mixer.so.0")
endif()
#------game_entry_point----------------
target_compile_definitions(${PROJECT_NAME} PRIVATE SDL_MAIN_HANDLED)
if(WIN32)
    if(MSVC) #MSVC, Clang-cl
        target_link_options(${PROJECT_NAME} PRIVATE "/SUBSYSTEM:WINDOWS" "/ENTRY:mainCRTStartup")
    elseif(MINGW) #MinGW (GCC/Clang)
        target_link_options(${PROJECT_NAME} PRIVATE "-mwindows>")
    endif()
endif()
#------render_backend------------------
target_compile_definitions(${PROJECT_NAME} PRIVATE RB_OPENGL460)
#------tests---------------------------
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
