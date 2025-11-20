cmake_minimum_required(VERSION 3.10)

project(threadpool)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SRC
	threadpool.cpp
	test.cpp
)

add_executable(threadpool ${SRC})