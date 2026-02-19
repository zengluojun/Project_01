@echo off
echo Cleaning build files...

REM 删除编译生成的文件
if exist build (
    rmdir /s /q build
    echo Build directory removed
)

if exist project01.exe (
    del project01.exe
    echo project01.exe removed
)

echo Clean complete!
