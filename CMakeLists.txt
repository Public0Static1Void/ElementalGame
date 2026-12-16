cmake_minimum_required(VERSION 3.24)
project(ElementalGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

# raylib configuration
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
	raylib
	GIT_REPOSITORY https://github.com/raysan5/raylib.git
	GIT_TAG 5.5
	GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)

add_executable(
	Main
	Source/main.cpp
	Source/Game.cpp
	Source/Game.h
	Source/Scene.h
 "Source/TestScene.h" "Source/Object.h" "Source/Object.cpp" "Source/ObjectRenderer.h" "Source/Player.h" "Source/Player.cpp" "Source/PhysicsSettings.h" "Source/PhysicsComponent.h" "Source/PhysicsComponent.cpp" "Source/ObjectTransform.h" "Source/ObjectCollisions.h" "Source/ObjectCollisions.cpp" "Source/ObjectHandler.h" "Source/ObjectHandler.cpp" "Source/PixelSimulation.h")

# Target raylib
target_link_libraries(Main PRIVATE raylib)

if(MSVC)
    target_compile_options(Main PRIVATE
        $<$<CONFIG:Debug>:/Zi>
        $<$<CONFIG:Debug>:/Od>
        $<$<CONFIG:Debug>:/W4>
    )

    target_link_options(Main PRIVATE
        $<$<CONFIG:Debug>:/DEBUG>
    )
endif()