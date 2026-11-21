#include "FinanceSystem.h"
#include <iostream>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // [ТЗ 1]: Настройка кодировки консоли Windows на UTF-8 для корректного отображения русского языка и символов
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    try {
        // Гарантированное создание директории data
        std::filesystem::create_directories("data");

        // [ТЗ 4.14]: Запуск через паттерн Singleton
        ZenMoneyApp::FinanceSystem::getInstance().run();
    } catch (const std::exception& ex) {
        std::cerr << "\n[КРИТИЧЕСКАЯ ОШИБКА]: " << ex.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "\n[НЕИЗВЕСТНАЯ КРИТИЧЕСКАЯ ОШИБКА]" << std::endl;
        return 2;
    }

    return 0;
}
