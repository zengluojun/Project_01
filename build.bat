@echo off
echo Building Project_01...

REM 创建 build 目录
if not exist build mkdir build

REM 编译源文件
gcc -Wall -g -DUNICODE -D_UNICODE -I Project_01/include -c Project_01/src/main.c -o build/main.o

REM 编译资源文件
windres -i Project_01/src/resource.rc -o build/resource.o

REM 链接生成可执行文件
gcc build/main.o build/resource.o -o project01.exe -mwindows -lshell32

if %ERRORLEVEL% EQU 0 (
    echo Build successful!
    echo Executable: project01.exe
) else (
    echo Build failed!
)
