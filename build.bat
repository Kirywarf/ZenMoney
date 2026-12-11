@echo off
setlocal
chcp 65001 > nul

if not exist data mkdir data

set SRC_FILES=src\main.cpp src\Common.cpp src\Models.cpp src\Services.cpp src\FinanceSystem.cpp

g++ -std=c++17 -Wall -Wextra -Iinclude %SRC_FILES% -o ZenMoney.exe
if errorlevel 1 goto error

echo Сборка завершена: ZenMoney.exe
goto end

:error
echo Ошибка компиляции!
exit /b 1

:end
endlocal
