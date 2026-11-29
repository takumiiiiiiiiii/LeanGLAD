cmake_minimum_required(VERSION 3.16)

if(WIN32)
    project(OpenGLTest LANGUAGES C CXX)
elseif(APPLE)
    project(OpenGLTest)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/external/imgui)
set(SHAPES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Shapes")

if(APPLE)
    find_package(glfw3 REQUIRED)
    find_package(OpenCV REQUIRED CONFIG)
    find_package(Freetype REQUIRED)
    find_package(assimp CONFIG REQUIRED
        HINTS /opt/homebrew/opt/assimp /usr/local/opt/assimp)
    find_package(nlohmann_json CONFIG REQUIRED)
    find_package(ZLIB REQUIRED)
    get_target_property(_assimp_link_libraries assimp::assimp INTERFACE_LINK_LIBRARIES)
    set(_assimp_has_stale_zlib FALSE)
    foreach(_assimp_link_library IN LISTS _assimp_link_libraries)
        if(_assimp_link_library MATCHES "(/[^:;<>]*MacOSX[^/]*\\.sdk/usr/lib/libz\\.tbd)")
            set(_assimp_zlib_path "${CMAKE_MATCH_1}")
            if(NOT EXISTS "${_assimp_zlib_path}")
                set(_assimp_has_stale_zlib TRUE)
            endif()
        endif()
    endforeach()
    if(_assimp_has_stale_zlib)
        list(FILTER _assimp_link_libraries EXCLUDE REGEX "MacOSX[^/]*\\.sdk/usr/lib/libz\\.tbd")
        list(APPEND _assimp_link_libraries ZLIB::ZLIB)
        set_property(TARGET assimp::assimp PROPERTY INTERFACE_LINK_LIBRARIES "${_assimp_link_libraries}")
    endif()
elseif(WIN32)
    add_subdirectory(external/glfw/glfw-3.4)
    find_package(OpenCV REQUIRED)
    find_package(Freetype REQUIRED)
    find_package(assimp CONFIG REQUIRED)
    find_package(nlohmann_json CONFIG REQUIRED)
endif()
if(APPLE)
    find_package(OpenAL CONFIG QUIET
        PATHS /opt/homebrew/opt/openal-soft /usr/local/opt/openal-soft)
endif()
if(NOT TARGET OpenAL::OpenAL)
    find_package(OpenAL REQUIRED)
endif()

add_executable(OpenGLTest
    main.cpp
    Audio.cpp
    Shader.cpp
    Camera.cpp
    external/glad/src/glad.c
    stb_image.h
    Objects.cpp
    "${SHAPES_DIR}/Plane.cpp"
    "${SHAPES_DIR}/Cube.cpp"
    Entity/Transform.cpp
    Entity/Object.cpp
    Entity/Player.cpp
    Core/Input.cpp
    global.cpp
    Game.cpp
    Collision/CollisionMesh.cpp
    Collision/Triangle.h
    Collision/RayCast.cpp
    BlockWrold.cpp
    Entity/PlayerManager.cpp
    StageEditor.h
    StageEditor.cpp
    Texture.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    Entity/Goal.cpp
    Collision/AABB.cpp
    StageSelecter.cpp
    VideoTexture.cpp
    IrisTransition.cpp
    Sequencer.cpp
    "${SHAPES_DIR}/Sprite2D.cpp"
    CharTexture.cpp
    AudioManager.cpp
    Mesh.cpp
    Model.cpp
    Entity/ModelObject.cpp
    LightManager.cpp
    PointLight.cpp
    PlayerBlockSelect.cpp
    "${SHAPES_DIR}/DefaultCubeBehavior.cpp"
    "${SHAPES_DIR}/CubeBehavior.h"
    Shapes/CubeGroup.cpp
)
if(APPLE AND OpenAL_CONFIG)
    target_compile_definitions(OpenGLTest PRIVATE LEANGLAD_OPENAL_SOFT)
endif()
target_include_directories(OpenGLTest PRIVATE
    external/glfw/glfw-3.4/include
    external/glad/include
    ${CMAKE_SOURCE_DIR}
    ${SHAPES_DIR}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${OpenCV_INCLUDE_DIRS}
    ${FREETYPE_INCLUDE_DIRS}
)
if(APPLE)
    target_link_libraries(OpenGLTest PRIVATE
        nlohmann_json::nlohmann_json
        glfw
        ${OpenCV_LIBS}
        OpenAL::OpenAL
        Freetype::Freetype
        assimp::assimp
        "-framework OpenGL"
    )
elseif(WIN32)
    target_link_libraries(OpenGLTest PRIVATE
        nlohmann_json::nlohmann_json
        glfw
        ${OpenCV_LIBS}
        OpenAL::OpenAL
        Freetype::Freetype
        assimp::assimp
        opengl32
    )
endif()
