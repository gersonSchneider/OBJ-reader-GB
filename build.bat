@echo off
echo Building OpenGL Project...
g++ src/main.cpp src/obj.cpp src/glad.c -Iinclude -Llib -lglfw3 -lopengl32 -lgdi32 -o app.exe
if %errorlevel% neq 0 (
    echo Build Failed!
    pause
) else (
    echo Build Successful! app.exe created.
)