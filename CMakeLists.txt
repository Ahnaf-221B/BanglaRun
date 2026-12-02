cmake_minimum_required(VERSION 3.10)
project(TempleDash3D CXX)

if(POLICY CMP0072)
    cmake_policy(SET CMP0072 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(Threads REQUIRED)

file(GLOB SOURCES "src/*.cpp")

add_executable(game ${SOURCES})

target_include_directories(game PRIVATE ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR})
target_link_libraries(game PRIVATE ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES} Threads::Threads)

if (WIN32)
    target_link_libraries(game PRIVATE winmm)
endif()

# Copy the working directory's leaderboard alongside the binary so
# running from the build folder still finds/creates it in one place.
set_target_properties(game PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
