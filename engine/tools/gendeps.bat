@echo off
cd %~dp0..

REM Detectar perfil si no existe

@echo off

conan install tools\build -of=build/deps/Debug ^
    --profile:host=default ^
    --profile:build=default ^
    --build=missing ^
    --update ^
    -s build_type=Debug ^
    -s compiler=msvc ^
    -s compiler.version=193 ^
    -s compiler.runtime=dynamic ^
    -s compiler.cppstd=20

conan install tools\build -of=build/deps/Release ^
    --profile:host=default ^
    --profile:build=default ^
    --build=missing ^
    --update ^
    -s build_type=Release ^
    -s compiler=msvc ^
    -s compiler.version=193 ^
    -s compiler.runtime=dynamic ^
    -s compiler.cppstd=20

conan install tools\build -of=build/deps/RelWithDebInfo ^
    --profile:host=default ^
    --profile:build=default ^
    --build=missing ^
    --update ^
    -s build_type=RelWithDebInfo ^
    -s compiler=msvc ^
    -s compiler.version=193 ^
    -s compiler.runtime=dynamic ^
    -s compiler.cppstd=20