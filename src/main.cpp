// Точка входа в программу

#include "FinanceSystem.h"
#include <iostream>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
    // На Windows переключаем консоль в UTF-8, чтобы кириллица и таблицы отображались без кракозябр
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    // Глобальный перехват критических исключений, чтобы программа завершалась аккуратно
    try {
        std::filesystem::create_directories("data"); // гарантируем наличие папки под файлы БД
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
