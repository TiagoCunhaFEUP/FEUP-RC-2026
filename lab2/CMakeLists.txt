cmake_minimum_required(VERSION 4.4)
project(lab2 C)

set(CMAKE_C_STANDARD 11)

include_directories(src)

add_executable(lab2
        src/connection.c
        src/connection.h
        src/ftp.c
        src/ftp.h
        src/main.c
        src/parser.c
        src/parser.h
        src/resolver.c
        src/resolver.h)
