@echo off

cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build-release
if errorlevel 1 exit /b 1

build-release\ECS.exe