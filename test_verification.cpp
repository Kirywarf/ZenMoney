#include "Common.h"
#include "Models.h"
#include "DataStorage.h"
#include "Services.h"
#include "FinanceSystem.h"

#include <iostream>
#include <cassert>
#include <filesystem>
#include <fstream>

using namespace ZenMoneyApp;

void runAutomatedTests() {
    std::cout << ">>> Запуск автоматизированного тестирования системы ZenMoneyApp...\n";

    // 1. Динамическая память в User (копирование и присваивание)
    {
        std::cout << " [1/10] Тест динамического выделения памяти в User...";
        User u1(101, "test_user", "hash123", "Иванов Иван", "+375291112233", "User", "Динамическая заметка 1");
        assert(u1.getNotes() == "Динамическая заметка 1");

        User u2 = u1;
        assert(u2.getNotes() == "Динамическая заметка 1");
        u2.setNotes("Измененная заметка");
        assert(u1.getNotes() == "Динамическая заметка 1");
        assert(u2.getNotes() == "Измененная заметка");

        User u3;
        u3 = u2;
        assert(u3.getNotes() == "Измененная заметка");
        std::cout << " OK!\n";
    }

    // 2. Шифрование паролей
    {
        std::cout << " [2/10] Тест шифрования паролей (XOR + hex)...";
        std::string rawPass = "MySecurePass2026!";
        std::string enc = InputValidator::encryptPassword(rawPass);
        assert(enc != rawPass);
        std::string dec = InputValidator::decryptPassword(enc);
        assert(dec == rawPass);
        std::cout << " OK!\n";
    }

    // 3. Account и перегрузка операторов
    {
        std::cout << " [3/10] Тест Account и перегрузки операторов...";
        Account acc(201, 101, "Зарплатная карта", "Карта", 500.0, "BYN", "18.10.2026", "Тестовый счет");
        assert(acc.getBalance() == 500.0);

        acc += 250.0;
        assert(acc.getBalance() == 750.0);

        acc -= 150.0;
        assert(acc.getBalance() == 600.0);

        Account acc2 = acc + 100.0;
        assert(acc2.getBalance() == 700.0);
        assert(acc.getBalance() == 600.0);

        bool exceptionCaught = false;
        try {
            acc -= 1000.0;
        } catch (const InsufficientFundsException&) {
            exceptionCaught = true;
        }
        assert(exceptionCaught);

        bool negOpCaught = false;
        try {
            acc += -50.0;
        } catch (const ValidationException&) {
            negOpCaught = true;
        }
        assert(negOpCaught);

        bool negPlusCaught = false;
        try {
            Account accErr = acc + (-10.0);
            (void)accErr;
        } catch (const ValidationException&) {
            negPlusCaught = true;
        }
        assert(negPlusCaught);

        AccountManager accMgr("data/test_acc.txt");
        auto accByn = accMgr.createAccount(101, "Карта BYN", "Карта", 500.0, "BYN");
        auto accUsd = accMgr.createAccount(101, "Карта USD", "Карта", 100.0, "USD");
        bool diffCurrCaught = false;
        try {
            accMgr.transfer(accByn->getAccountId(), accUsd->getAccountId(), 50.0);
        } catch (const ValidationException&) {
            diffCurrCaught = true;
        }
        assert(diffCurrCaught);
        std::filesystem::remove("data/test_acc.txt");
        std::cout << " OK!\n";
    }

    // 4. Полиморфизм и иерархия Record -> Transaction -> Income / Expense
    {
        std::cout << " [4/10] Тест полиморфизма и 3 уровней наследования...";
        std::shared_ptr<Account> acc = std::make_shared<Account>(202, 101, "Кошелек", "Наличные", 300.0, "BYN", "18.10.2026", "");

        std::shared_ptr<Transaction> txIncome = TransactionFactory::createIncome(
            101, 202, 1, 200.0, "18.10.2026", "Премия", "Пополнение"
        );
        std::shared_ptr<Transaction> txExpense = TransactionFactory::createExpense(
            101, 202, 2, 80.0, "18.10.2026", "Евроопт", "Карта", "Покупка продуктов"
        );

        assert(txIncome->getType() == "Income");
        assert(txExpense->getType() == "Expense");

        txIncome->apply(acc);
        assert(acc->getBalance() == 500.0);

        txExpense->apply(acc);
        assert(acc->getBalance() == 420.0);

        txExpense->rollback(acc);
        assert(acc->getBalance() == 500.0);

        txIncome->rollback(acc);
        assert(acc->getBalance() == 300.0);
        std::cout << " OK!\n";
    }

    // 5. Валидация дат
    {
        std::cout << " [5/10] Тест валидации дат ДД.ММ.ГГГГ...";
        assert(InputValidator::isValidDate("18.10.2026") == true);
        assert(InputValidator::isValidDate("29.02.2024") == true);
        assert(InputValidator::isValidDate("29.02.2025") == false);
        assert(InputValidator::isValidDate("32.01.2026") == false);
        assert(InputValidator::isValidDate("10/10/2026") == false);
        assert(InputValidator::isValidDate("не_дата") == false);
        assert(InputValidator::isDateLessOrEqual("не_дата", "18.10.2026") == false);
        std::cout << " OK!\n";
    }

    // 6. TransactionManager и контроль баланса
    {
        std::cout << " [6/10] Тест TransactionManager (контроль баланса)...";
        std::string testTxFile = "data/test_tx.txt";
        TransactionManager txMgr(testTxFile);

        auto acc = std::make_shared<Account>(301, 101, "Карта", "Карта", 100.0, "BYN", "18.10.2026", "");
        auto exp1 = TransactionFactory::createExpense(101, 301, 2, 50.0, "18.10.2026", "Магазин", "Карта", "Траты 1");
        txMgr.addTransaction(exp1, acc);
        assert(acc->getBalance() == 50.0);

        auto expTooMuch = TransactionFactory::createExpense(101, 301, 2, 70.0, "18.10.2026", "Магазин", "Карта", "Овердрафт");
        bool caught = false;
        try {
            txMgr.addTransaction(expTooMuch, acc);
        } catch (const InsufficientFundsException&) {
            caught = true;
        }
        assert(caught);
        assert(acc->getBalance() == 50.0);
        std::cout << " OK!\n";
    }

    // 7. BudgetManager и контроль лимитов категорий
    {
        std::cout << " [7/10] Тест BudgetManager (контроль лимита A3.2.1)...";
        BudgetManager bMgr("data/test_budgets.txt", "data/test_limits.txt");
        auto b = bMgr.createBudget(101, "01.10.2026", "31.10.2026", 2000.0, 1500.0, "Активный", "Тест");
        assert(b != nullptr);

        auto lim = bMgr.setCategoryLimit(b->getBudgetId(), 2, 300.0, "Лимит на еду");
        assert(lim->getLimitAmount() == 300.0);

        std::string warning;
        bool ok = bMgr.checkLimit(101, 2, 100.0, 0.0, warning);
        assert(ok == true);
        assert(warning.empty());

        ok = bMgr.checkLimit(101, 2, 250.0, 100.0, warning);
        assert(ok == false);
        assert(!warning.empty());
        std::cout << " OK!\n";
    }

    // 8. DataStorage: фильтрация, сортировка, загрузка с пустыми строками
    {
        std::cout << " [8/10] Тест шаблона DataStorage<Category> и фильтрации...";
        DataStorage<Category> catStore;
        catStore.add(std::make_shared<Category>(1, "Продукты", "Expense", "[Еда]", "Еда"));
        catStore.add(std::make_shared<Category>(2, "Зарплата", "Income", "[ЗП]", "Доход"));
        catStore.add(std::make_shared<Category>(3, "Транспорт", "Expense", "[Авт]", "Авто"));

        auto expenses = catStore.filter([](const std::shared_ptr<Category>& c) {
            return c && c->isExpense();
        });
        assert(expenses.size() == 2);

        catStore.sort([](const std::shared_ptr<Category>& a, const std::shared_ptr<Category>& b) {
            return a->getCategoryName() < b->getCategoryName();
        });
        assert(catStore.getAll()[0]->getCategoryName() == "Зарплата");

        std::string emptyLinesFile = "data/test_empty_lines.txt";
        {
            std::ofstream ofs(emptyLinesFile);
            ofs << "\n1|Продукты|Expense|[Еда]|Еда\n\n2|Зарплата|Income|[ЗП]|Доход\n\n";
        }
        DataStorage<Category> loadedStore(emptyLinesFile);
        loadedStore.loadFromFile();
        assert(loadedStore.size() == 2);
        std::filesystem::remove(emptyLinesFile);
        std::cout << " OK!\n";
    }

    // 9. ReportManager, сортировка транзакций и системные категории
    {
        std::cout << " [9/10] Тест генерации отчета ReportManager...";
        CategoryManager catMgr("data/test_cat.txt");
        TransactionManager txMgr("data/test_tx2.txt");
        BudgetManager bMgr("data/test_b2.txt", "data/test_l2.txt");
        ReportManager repMgr("data/test_reports.txt");

        auto acc = std::make_shared<Account>(401, 101, "Карта", "Карта", 1000.0, "BYN", "01.10.2026", "");
        auto inc = TransactionFactory::createIncome(101, 401, 1, 1500.0, "05.10.2026", "Работа", "ЗП");
        auto exp = TransactionFactory::createExpense(101, 401, 2, 400.0, "10.10.2026", "Магазин", "Карта", "Покупки");
        txMgr.addTransaction(inc, acc);
        txMgr.addTransaction(exp, acc);

        auto rep = repMgr.generateSummaryReport(101, 0, "01.10.2026", "31.10.2026", txMgr, catMgr, bMgr);
        assert(rep != nullptr);
        std::string originalText = rep->getReportData();
        assert(originalText.find("СВОДНЫЙ ФИНАНСОВЫЙ АНАЛИТИЧЕСКИЙ ОТЧЕТ") != std::string::npos);

        ReportManager repMgrReloaded("data/test_reports.txt");
        auto loadedReps = repMgrReloaded.getUserReports(101);
        assert(loadedReps.size() == 1);
        assert(loadedReps[0]->getReportData() == originalText);

        auto expSameDate = TransactionFactory::createExpense(101, 401, 2, 100.0, "10.10.2026", "Аптека", "Карта", "Лекарства");
        txMgr.addTransaction(expSameDate, acc);
        txMgr.sortByDate(true);
        txMgr.sortByDate(false);

        bool sysCatProtected = false;
        try {
            catMgr.deleteCategory(1);
        } catch (const ValidationException&) {
            sysCatProtected = true;
        }
        assert(sysCatProtected);

        bool badCatTypeCaught = false;
        try {
            catMgr.createCategory("Тест", "InvalidType", "[?]", "Тест");
        } catch (const ValidationException&) {
            badCatTypeCaught = true;
        }
        assert(badCatTypeCaught);

        bool badPeriodCaught = false;
        try {
            repMgr.generateSummaryReport(101, 0, "31.10.2026", "01.10.2026", txMgr, catMgr, bMgr);
        } catch (const ValidationException&) {
            badPeriodCaught = true;
        }
        assert(badPeriodCaught);

        assert(txMgr.hasAccountTransactions(401) == true);
        txMgr.deleteAccountTransactions(401);
        assert(txMgr.hasAccountTransactions(401) == false);

        UserManager uMgr("data/test_users.txt");
        auto adminUser = uMgr.findByLogin("admin");
        assert(adminUser != nullptr);
        bool adminDemoteBlocked = false;
        try {
            uMgr.updateUserRole(adminUser->getUserId(), "User");
        } catch (const ValidationException&) {
            adminDemoteBlocked = true;
        }
        assert(adminDemoteBlocked);

        bool invalidRoleBlocked = false;
        try {
            uMgr.updateUserRole(adminUser->getUserId(), "SuperUser");
        } catch (const ValidationException&) {
            invalidRoleBlocked = true;
        }
        assert(invalidRoleBlocked);
        std::cout << " OK!\n";
    }

    // 10. Singleton FinanceSystem
    {
        std::cout << " [10/10] Тест паттерна Singleton (FinanceSystem)...";
        FinanceSystem& s1 = FinanceSystem::getInstance();
        FinanceSystem& s2 = FinanceSystem::getInstance();
        assert(&s1 == &s2);
        std::cout << " OK!\n";
    }

    std::filesystem::remove("data/test_tx.txt");
    std::filesystem::remove("data/test_budgets.txt");
    std::filesystem::remove("data/test_limits.txt");
    std::filesystem::remove("data/test_cat.txt");
    std::filesystem::remove("data/test_tx2.txt");
    std::filesystem::remove("data/test_b2.txt");
    std::filesystem::remove("data/test_l2.txt");
    std::filesystem::remove("data/test_reports.txt");
    std::filesystem::remove("data/test_users.txt");

    std::cout << "\n>>> ВСЕ 10 БЛОКОВ ТЕСТОВ УСПЕШНО ПРОЙДЕНЫ! ПОЛНОЕ СООТВЕТСТВИЕ ТЗ!\n";
}

int main() {
    runAutomatedTests();
    return 0;
}
