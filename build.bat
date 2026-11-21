@echo off
setlocal
echo Compiling ZenMoneyApp C++ Project...

if not exist bin mkdir bin
if not exist bin\data mkdir bin\data
if not exist data mkdir data

set SRC_FILES=src\main.cpp src\Common.cpp src\Models.cpp src\Services.cpp src\FinanceSystem.cpp
set TEST_FILES=test_verification.cpp src\Common.cpp src\Models.cpp src\Services.cpp src\FinanceSystem.cpp

where g++ >nul 2>nul
if %errorlevel%==0 (
    g++ -std=c++17 -Wall -Wextra -Iinclude %SRC_FILES% -o ZenMoney.exe
    if errorlevel 1 goto error
    copy /Y ZenMoney.exe bin\ZenMoney.exe > nul
    g++ -std=c++17 -Wall -Wextra -Iinclude %TEST_FILES% -o bin\test_verification.exe
    if errorlevel 1 goto error
    goto success
)

if exist "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
    cl /EHsc /std:c++17 /utf-8 /Iinclude /Fe:ZenMoney.exe %SRC_FILES%
    if errorlevel 1 goto error
    copy /Y ZenMoney.exe bin\ZenMoney.exe > nul
    cl /EHsc /std:c++17 /utf-8 /Iinclude /Fe:bin\test_verification.exe %TEST_FILES%
    if errorlevel 1 goto error
    del *.obj > nul 2> nul
    goto success
)

:error
echo [ERROR] Compilation failed!
exit /b 1

:success
xcopy /Y /Q data\*.txt bin\data\ > nul 2> nul
echo [SUCCESS] Build completed successfully: ZenMoney.exe and bin\ZenMoney.exe

:end
endlocal
