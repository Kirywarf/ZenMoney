#pragma once

#include "Services.h"
#include <memory>
#include <string>

namespace ZenMoneyApp {

    // [ТЗ 4.14]: Паттерн проектирования ООП - Singleton (Одиночка)
    // Главный контроллер системы личных финансов
    class FinanceSystem {
    private:
        UserManager userManager;
        AccountManager accountManager;
        CategoryManager categoryManager;
        TransactionManager transactionManager;
        BudgetManager budgetManager;
        ReportManager reportManager;

        std::shared_ptr<User> currentUser;
        bool isRunning;

        // [ТЗ 4.14]: Приватный конструктор для реализации паттерна Singleton
        FinanceSystem();

    public:
        // Запрет копирования и присваивания (правило Singleton)
        FinanceSystem(const FinanceSystem&) = delete;
        FinanceSystem& operator=(const FinanceSystem&) = delete;
        FinanceSystem(FinanceSystem&&) = delete;
        FinanceSystem& operator=(FinanceSystem&&) = delete;

        ~FinanceSystem();

        // Точка доступа к единственному экземпляру Singleton
        static FinanceSystem& getInstance();

        void run();
        void saveAll();

    private:
        // Меню
        void showAuthMenu();
        void handleLogin();
        void handleRegistration();
        void showAbout();

        void showUserMenu();
        void showAdminMenu();

        // Функции пользователя
        void menuManageAccounts();
        void menuAddAccount();
        void menuEditAccount();
        void menuTransferFunds();

        void menuManageIncome();
        void menuAddIncome();
        void menuEditIncome();
        void menuSearchFilterIncome();

        void menuManageExpense();
        void menuAddExpense();
        void menuEditExpense();
        void menuSearchFilterExpense();

        void menuManageBudget();
        void menuCreateBudget();
        void menuSetLimits();
        void menuMonitorBudget();

        void menuReports();
        void menuGenerateSummaryReport();
        void menuExportReport();

        void menuViewCategories();
        void menuUserProfile();

        // Функции администратора
        void adminManageUsers();
        void adminManageCategories();
        void adminViewAllTransactions();
        void adminSystemStats();
    };

} // namespace ZenMoneyApp
