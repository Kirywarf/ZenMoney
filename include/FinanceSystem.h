#pragma once

#include "Services.h"
#include <memory>

namespace ZenMoneyApp {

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
        bool adminInUserMode;

        FinanceSystem();

    public:
        FinanceSystem(const FinanceSystem&) = delete;
        FinanceSystem& operator=(const FinanceSystem&) = delete;
        FinanceSystem(FinanceSystem&&) = delete;
        FinanceSystem& operator=(FinanceSystem&&) = delete;

        ~FinanceSystem();

        static FinanceSystem& getInstance();

        void run();
        void saveAll();

    private:
        void showAuthMenu();
        void handleLogin();
        void handleRegistration();
        void showAbout();

        void showUserMenu();
        void showAdminMenu();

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

        void adminManageUsers();
        void adminManageCategories();
        void adminViewAllTransactions();
        void adminSystemStats();
    };

}
