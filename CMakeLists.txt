


cmake_minimum_required(VERSION 3.10)
project(malloc_lab C)

# Set C standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Set compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Werror -g")

# Create executable
add_executable(code test.c mm.c memlib.c)

# Link with necessary libraries
target_link_libraries(code m)

# Install the executable
install(TARGETS code DESTINATION bin)

