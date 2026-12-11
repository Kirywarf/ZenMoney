#pragma once

// Главный класс приложения (паттерны Singleton и Facade).
// Объединяет все менеджеры и отвечает за консольное меню и сценарии работы пользователя/админа.

#include "Services.h"
#include <memory>

namespace ZenMoneyApp {

    // Singleton: в программе всегда существует только один экземпляр системы.
    // Конструктор спрятан в private, копирование и перемещение запрещены.
    class FinanceSystem {
    private:
        // Все подсистемы (менеджеры данных) собраны здесь как в фасаде
        UserManager userManager;
        AccountManager accountManager;
        CategoryManager categoryManager;
        TransactionManager transactionManager;
        BudgetManager budgetManager;
        ReportManager reportManager;

        std::shared_ptr<User> currentUser; // кто сейчас авторизован (nullptr = гость)
        bool isRunning;
        bool adminInUserMode;              // флаг, чтобы админ мог переключиться в обычный личный кабинет

        FinanceSystem();

    public:
        FinanceSystem(const FinanceSystem&) = delete;
        FinanceSystem& operator=(const FinanceSystem&) = delete;
        FinanceSystem(FinanceSystem&&) = delete;
        FinanceSystem& operator=(FinanceSystem&&) = delete;

        ~FinanceSystem();

        // Единственная точка входа для получения объекта системы
        static FinanceSystem& getInstance();

        void run();     // главный цикл программы
        void saveAll(); // принудительный сброс всех данных на диск

    private:
        // Экран входа и регистрации
        void showAuthMenu();
        void handleLogin();
        void handleRegistration();
        void showAbout();

        // Разделение меню по ролям
        void showUserMenu();
        void showAdminMenu();

        // Ветка счетов и переводов
        void menuManageAccounts();
        void menuAddAccount();
        void menuEditAccount();
        void menuTransferFunds();

        // Ветка доходов
        void menuManageIncome();
        void menuAddIncome();
        void menuEditIncome();
        void menuSearchFilterIncome();

        // Ветка расходов (с проверкой лимитов)
        void menuManageExpense();
        void menuAddExpense();
        void menuEditExpense();
        void menuSearchFilterExpense();

        // Ветка бюджетов и лимитов
        void menuManageBudget();
        void menuCreateBudget();
        void menuSetLimits();
        void menuMonitorBudget();

        // Отчеты и экспорт
        void menuReports();
        void menuGenerateSummaryReport();
        void menuExportReport();

        void menuViewCategories();
        void menuUserProfile();

        // Функции только для администратора
        void adminManageUsers();
        void adminManageCategories();
        void adminViewAllTransactions();
        void adminSystemStats();
    };

}
