@echo off

cmake -S . -B build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
if errorlevel 1 exit /b 1

cmake --build build-debug
if errorlevel 1 exit /b 1

build-debug\ECS.exe