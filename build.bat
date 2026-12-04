@echo off
setlocal
chcp 65001 > nul

if not exist bin mkdir bin
if not exist bin\data mkdir bin\data
if not exist data mkdir data

set SRC_FILES=src\main.cpp src\Common.cpp src\Models.cpp src\Services.cpp src\FinanceSystem.cpp
set TEST_FILES=test_verification.cpp src\Common.cpp src\Models.cpp src\Services.cpp src\FinanceSystem.cpp

g++ -std=c++17 -Wall -Wextra -Iinclude %SRC_FILES% -o ZenMoney.exe
if errorlevel 1 goto error
copy /Y ZenMoney.exe bin\ZenMoney.exe > nul

g++ -std=c++17 -Wall -Wextra -Iinclude %TEST_FILES% -o bin\test_verification.exe
if errorlevel 1 goto error

xcopy /Y /Q data\*.txt bin\data\ > nul 2> nul
echo Сборка завершена: ZenMoney.exe
goto end

:error
echo Ошибка компиляции!
exit /b 1

:end
endlocal
