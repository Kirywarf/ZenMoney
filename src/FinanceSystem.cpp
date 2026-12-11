#include "FinanceSystem.h"
#include "Services.h"
#include "Common.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <map>

namespace ZenMoneyApp {

    // --- Инициализация, Singleton и главный цикл приложения ---

    FinanceSystem::FinanceSystem()
        : userManager("data/users.txt"),
          accountManager("data/accounts.txt"),
          categoryManager("data/categories.txt"),
          transactionManager("data/transactions.txt"),
          budgetManager("data/budgets.txt", "data/limits.txt"),
          reportManager("data/reports.txt"),
          currentUser(nullptr),
          isRunning(true),
          adminInUserMode(false) {}

    FinanceSystem::~FinanceSystem() {}

    FinanceSystem& FinanceSystem::getInstance() {
        static FinanceSystem instance;
        return instance;
    }

    void FinanceSystem::saveAll() {
        userManager.save();
        accountManager.save();
        categoryManager.save();
        transactionManager.save();
        budgetManager.save();
        reportManager.save();
    }

    // В зависимости от того, кто сейчас вошел (гость / админ / админ в режиме пользователя), показываем нужное меню
    void FinanceSystem::run() {
        while (isRunning) {
            if (!currentUser) {
                adminInUserMode = false;
                showAuthMenu();
            } else if (currentUser->isAdmin() && !adminInUserMode) {
                showAdminMenu();
            } else {
                showUserMenu();
            }
        }
        saveAll();
        std::cout << "\nСпасибо за использование системы учета личных финансов!\n";
    }

    // --- Главное меню (до входа) и авторизация ---

    void FinanceSystem::showAuthMenu() {
        InputValidator::clearScreen();
        std::cout << "\n======================================================\n";
        std::cout << "   СИСТЕМА УЧЕТА ЛИЧНЫХ ДОХОДОВ И РАСХОДОВ («ДЗЕН-МАНИ»)\n";
        std::cout << "======================================================\n";
        std::cout << " 1. Авторизация (Вход в систему)\n";
        std::cout << " 2. Регистрация нового пользователя\n";
        std::cout << " 3. О программе и разработчике\n";
        std::cout << " 0. Выход из программы\n";
        std::cout << "------------------------------------------------------\n";

        int choice = InputValidator::readInt("Выберите действие [0-3]: ", 0, 3);
        InputValidator::clearScreen();
        switch (choice) {
            case 1: handleLogin(); break;
            case 2: handleRegistration(); break;
            case 3: showAbout(); break;
            case 0: isRunning = false; break;
        }
    }

    void FinanceSystem::handleLogin() {
        std::cout << "\n--- АВТОРИЗАЦИЯ ---\n";
        std::string login = InputValidator::readString("Введите логин: ");
        std::string password = InputValidator::readString("Введите пароль: ");

        try {
            currentUser = userManager.authenticate(login, password);
            std::cout << "\n[OK] Успешный вход! Добро пожаловать, " << currentUser->getFullName()
                      << " (Роль: " << currentUser->getRoleDisplayName() << ")!\n";
            InputValidator::pauseConsole();
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
            InputValidator::pauseConsole();
        }
    }

    void FinanceSystem::handleRegistration() {
        std::cout << "\n--- РЕГИСТРАЦИЯ НОВОГО ПОЛЬЗОВАТЕЛЯ ---\n";
        std::string login = InputValidator::readString("Придумайте логин: ");
        std::string password = InputValidator::readString("Придумайте пароль: ");
        std::string fullName = InputValidator::readString("Введите Ваше ФИО: ");
        std::string phone = InputValidator::readString("Введите номер телефона (+375...): ");
        std::string notes = InputValidator::readString("Заметки к профилю (необязательно): ", true);

        try {
            currentUser = userManager.registerUser(login, password, fullName, phone, "Пользователь", notes);
            std::cout << "\n[OK] Регистрация успешно завершена! Создана учетная запись с ID="
                      << currentUser->getUserId() << ".\n";

            // Предлагаем сразу создать начальный счет
            std::cout << "Создать начальный счет «Кошелек (Наличные)»? (1 - Да, 0 - Позже): ";
            int createAcc = InputValidator::readInt("", 0, 1);
            if (createAcc == 1) {
                double initBal = InputValidator::readDouble("Введите начальный остаток (BYN): ", 0.0);
                accountManager.createAccount(currentUser->getUserId(), "Наличные (Кошелек)", "Наличные", initBal, "BYN", "Основной кошелек");
                std::cout << "[OK] Начальный счет создан!\n";
            }
            InputValidator::pauseConsole();
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
            InputValidator::pauseConsole();
        }
    }

    void FinanceSystem::showAbout() {
        std::cout << "\n======================================================\n";
        std::cout << "                   О ПРОГРАММЕ\n";
        std::cout << "======================================================\n";
        std::cout << " Курсовой проект по дисциплине:\n";
        std::cout << " «Объектно-ориентированное проектирование и программирование»\n";
        std::cout << " Тема: Разработка автоматизированной системы учета личных доходов\n";
        std::cout << "       и расходов (аналог «Дзен-мани»)\n";
        std::cout << " Разработчик: Студент БГУИР группы 577901 Чернецкий К.В.\n";
        std::cout << " Руководитель: Салапура М.Н.\n";
        std::cout << " Год выполнения: 2026\n";
        std::cout << " Язык: C++ (Стандарт C++17, библиотека STL)\n";
        std::cout << "======================================================\n";
        InputValidator::pauseConsole();
    }

    // --- Меню обычного пользователя и администратора ---

    void FinanceSystem::showUserMenu() {
        InputValidator::clearScreen();
        std::cout << "\n======================================================\n";
        std::cout << " ЛИЧНЫЙ КАБИНЕТ: " << currentUser->getFullName() << " (ID=" << currentUser->getUserId() << ")\n";
        std::cout << "======================================================\n";
        std::cout << " 1. Мои счета и балансы (Просмотр / Создание / Перевод)\n";
        std::cout << " 2. Учет доходов (Регистрация / Журнал / Фильтры)\n";
        std::cout << " 3. Учет расходов (Регистрация с контролем лимитов)\n";
        std::cout << " 4. Бюджетное планирование и лимиты категорий\n";
        std::cout << " 5. Аналитические финансовые отчеты и экспорт\n";
        std::cout << " 6. Просмотр категорий доходов и расходов\n";
        std::cout << " 7. Мой профиль\n";
        if (adminInUserMode) {
            std::cout << " 0. Вернуться в панель администратора\n";
        } else {
            std::cout << " 0. Сменить пользователя / Выход в главное меню\n";
        }
        std::cout << "------------------------------------------------------\n";

        int choice = InputValidator::readInt("Выберите пункт меню [0-7]: ", 0, 7);
        InputValidator::clearScreen();
        switch (choice) {
            case 1: menuManageAccounts(); break;
            case 2: menuManageIncome(); break;
            case 3: menuManageExpense(); break;
            case 4: menuManageBudget(); break;
            case 5: menuReports(); break;
            case 6: menuViewCategories(); break;
            case 7: menuUserProfile(); break;
            case 0:
                if (adminInUserMode) {
                    adminInUserMode = false;
                } else {
                    currentUser = nullptr;
                }
                break;
        }
    }

    void FinanceSystem::showAdminMenu() {
        InputValidator::clearScreen();
        std::cout << "\n======================================================\n";
        std::cout << " ПАНЕЛЬ АДМИНИСТРАТОРА СИСТЕМЫ («ДЗЕН-МАНИ»)\n";
        std::cout << " Пользователь: " << currentUser->getFullName() << " (Роль: Администратор)\n";
        std::cout << "======================================================\n";
        std::cout << " 1. Управление учетными записями пользователей\n";
        std::cout << " 2. Управление справочником категорий (CRUD)\n";
        std::cout << " 3. Просмотр всех транзакций в системе\n";
        std::cout << " 4. Системная сводка и статистика\n";
        std::cout << " 5. Перейти в режим личного кабинета пользователя\n";
        std::cout << " 0. Сменить пользователя / Выход в главное меню\n";
        std::cout << "------------------------------------------------------\n";

        int choice = InputValidator::readInt("Выберите пункт меню [0-5]: ", 0, 5);
        InputValidator::clearScreen();
        switch (choice) {
            case 1: adminManageUsers(); break;
            case 2: adminManageCategories(); break;
            case 3: adminViewAllTransactions(); break;
            case 4: adminSystemStats(); break;
            case 5: adminInUserMode = true; break;
            case 0:
                adminInUserMode = false;
                currentUser = nullptr;
                break;
        }
    }

    // --- Раздел счетов и межсчетных переводов ---

    void FinanceSystem::menuManageAccounts() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- МОИ СЧЕТА И БАЛАНСЫ ---\n";
            auto accounts = accountManager.getUserAccounts(currentUser->getUserId());

            if (accounts.empty()) {
                std::cout << "У Вас пока нет открытых счетов!\n";
            } else {
                ConsoleTable tbl({ "ID", "Название счета", "Тип", "Баланс", "Валюта", "Дата создания", "Заметки" });
                for (const auto& a : accounts) {
                    std::ostringstream balStream;
                    balStream << std::fixed << std::setprecision(2) << a->getBalance();
                    tbl.addRow({
                        std::to_string(a->getAccountId()),
                        a->getAccountName(),
                        a->getAccountType(),
                        balStream.str(),
                        a->getCurrency(),
                        a->getCreatedDate(),
                        a->getNotes()
                    });
                }
                tbl.print();
                std::cout << "Итого по валютам: ";
                bool firstCurr = true;
                for (const std::string c : { "BYN", "USD", "EUR", "RUB" }) {
                    double tot = accountManager.getTotalBalanceByCurrency(currentUser->getUserId(), c);
                    bool hasThisCurr = false;
                    for (const auto& a : accounts) {
                        if (a->getCurrency() == c) { hasThisCurr = true; break; }
                    }
                    if (hasThisCurr || tot != 0.0) {
                        if (!firstCurr) std::cout << " | ";
                        std::cout << std::fixed << std::setprecision(2) << tot << " " << c;
                        firstCurr = false;
                    }
                }
                std::cout << "\n";
            }

            std::cout << "\nДействия: 1 - Добавить счет | 2 - Редактировать счет | 3 - Межсчетный перевод | 4 - Удалить счет | 0 - Назад\n";
            int action = InputValidator::readInt("Ваш выбор: ", 0, 4);
            if (action == 1) {
                menuAddAccount();
            } else if (action == 2) {
                menuEditAccount();
            } else if (action == 3) {
                menuTransferFunds();
            } else if (action == 4) {
                int accId = InputValidator::readInt("Введите ID удаляемого счета: ");
                auto acc = accountManager.findById(accId);
                if (acc && acc->getUserId() == currentUser->getUserId()) {
                    if (transactionManager.hasAccountTransactions(accId)) {
                        std::cout << "[!] К этому счету привязаны финансовые транзакции.\n";
                        std::cout << "Удалить счет вместе со всеми связанными транзакциями? (1 - Да, 0 - Отмена): ";
                        int confirmDel = InputValidator::readInt("", 0, 1);
                        if (confirmDel == 0) {
                            std::cout << "Удаление отменено.\n";
                            InputValidator::pauseConsole();
                            continue;
                        }
                        transactionManager.deleteAccountTransactions(accId);
                    }
                    accountManager.deleteAccount(accId);
                    std::cout << "[OK] Счет успешно удален.\n";
                } else {
                    std::cout << "[!] Счет не найден или принадлежит другому пользователю.\n";
                }
                InputValidator::pauseConsole();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::menuEditAccount() {
        std::cout << "\n--- РЕДАКТИРОВАНИЕ СЧЕТА ---\n";
        int accId = InputValidator::readInt("Введите ID редактируемого счета: ");
        auto acc = accountManager.findById(accId);
        if (!acc || acc->getUserId() != currentUser->getUserId()) {
            std::cout << "[!] Счет не найден или принадлежит другому пользователю.\n";
            InputValidator::pauseConsole();
            return;
        }

        std::string newName = InputValidator::readString("Новое название счета [" + acc->getAccountName() + "] (Enter - оставить): ", true);
        std::string newType = InputValidator::readString("Новый тип счета [" + acc->getAccountType() + "] (Enter - оставить): ", true);
        std::string newNotes = InputValidator::readString("Новое примечание [" + acc->getNotes() + "] (Enter - оставить): ", true);

        if (accountManager.updateAccount(accId, newName, newType, newNotes)) {
            std::cout << "[OK] Параметры счета успешно обновлены!\n";
        } else {
            std::cout << "[!] Не удалось обновить счет.\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuAddAccount() {
        InputValidator::clearScreen();
        std::cout << "\n--- ДОБАВЛЕНИЕ НОВОГО СЧЕТА ---\n";
        std::string name = InputValidator::readString("Название счета (напр., «Зарплатная карта», «Наличные»): ");
        std::string type = InputValidator::readString("Тип (Наличные / Карта / Вклад / Инвестиции): ");
        double bal = InputValidator::readDouble("Начальный остаток средств: ", 0.0);
        std::string curr = InputValidator::readString("Валюта (BYN / RUB / USD / EUR) [по умолчанию BYN]: ", true);
        if (curr.empty()) curr = "BYN";
        std::transform(curr.begin(), curr.end(), curr.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        std::string notes = InputValidator::readString("Примечание / банк: ", true);

        try {
            if (curr != "BYN" && curr != "RUB" && curr != "USD" && curr != "EUR") {
                throw ValidationException("Неподдерживаемая валюта «" + curr + "». Допустимые: BYN, RUB, USD, EUR.");
            }
            auto acc = accountManager.createAccount(currentUser->getUserId(), name, type, bal, curr, notes);
            std::cout << "[OK] Счет «" << acc->getAccountName() << "» успешно создан с ID=" << acc->getAccountId() << "!\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuTransferFunds() {
        std::cout << "\n--- МЕЖСЧЕТНЫЙ ПЕРЕВОД СРЕДСТВ ---\n";
        int fromId = InputValidator::readInt("Введите ID счета списания: ");
        int toId = InputValidator::readInt("Введите ID счета зачисления: ");
        double amount = InputValidator::readDouble("Сумма перевода: ", 0.01);
        std::string note = InputValidator::readString("Примечание: ", true);

        try {
            auto fromAcc = accountManager.findById(fromId);
            auto toAcc = accountManager.findById(toId);
            if (!fromAcc || fromAcc->getUserId() != currentUser->getUserId() ||
                !toAcc || toAcc->getUserId() != currentUser->getUserId()) {
                throw ValidationException("Один из счетов не принадлежит Вам!");
            }

            accountManager.transfer(fromId, toId, amount, note);
            std::cout << "[OK] Перевод " << std::fixed << std::setprecision(2) << amount
                      << " " << fromAcc->getCurrency() << " успешно выполнен!\n";
            if (!note.empty()) {
                std::cout << "  Примечание: " << note << "\n";
            }
            std::cout << "  Новый остаток на счете «" << fromAcc->getAccountName() << "»: " << fromAcc->getBalance() << "\n";
            std::cout << "  Новый остаток на счете «" << toAcc->getAccountName() << "»: " << toAcc->getBalance() << "\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    // --- Раздел учета доходов ---

    void FinanceSystem::menuManageIncome() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- ЖУРНАЛ ДОХОДОВ ---\n";
            auto allTx = transactionManager.getUserTransactions(currentUser->getUserId());

            ConsoleTable tbl({ "ID", "Дата", "Сумма", "Счет", "Категория", "Источник", "Описание" });
            int incCount = 0;
            std::map<std::string, double> sumIncByCurr;

            for (const auto& tx : allTx) {
                auto inc = std::dynamic_pointer_cast<Income>(tx);
                if (inc) {
                    incCount++;
                    auto acc = accountManager.findById(inc->getAccountId());
                    std::string accName = acc ? acc->getAccountName() : ("ID=" + std::to_string(inc->getAccountId()));
                    std::string curr = acc ? acc->getCurrency() : "BYN";
                    sumIncByCurr[curr] += inc->getAmount();
                    std::string catName = categoryManager.getCategoryName(inc->getCategoryId());

                    std::ostringstream sAmt;
                    sAmt << std::fixed << std::setprecision(2) << inc->getAmount() << " " << curr;

                    tbl.addRow({
                        std::to_string(inc->getIncomeId()),
                        inc->getDate(),
                        sAmt.str(),
                        accName,
                        catName,
                        inc->getSource(),
                        inc->getDescription()
                    });
                }
            }

            if (incCount == 0) {
                std::cout << "Записей о доходах пока нет.\n";
            } else {
                tbl.print();
                std::cout << "Всего поступлений: " << incCount << " на общую сумму ";
                bool firstC = true;
                for (const auto& kv : sumIncByCurr) {
                    if (!firstC) std::cout << ", ";
                    std::cout << std::fixed << std::setprecision(2) << kv.second << " " << kv.first;
                    firstC = false;
                }
                std::cout << "\n";
            }

            std::cout << "\nДействия:\n"
                      << "  1 - Зарегистрировать доход   | 2 - Редактировать доход | 3 - Удалить доход\n"
                      << "  4 - Сортировка по сумме      | 5 - Сортировка по дате  | 6 - Поиск и фильтрация\n"
                      << "  0 - Назад\n";
            int act = InputValidator::readInt("Ваш выбор: ", 0, 6);
            if (act == 1) {
                menuAddIncome();
            } else if (act == 2) {
                menuEditIncome();
            } else if (act == 3) {
                int txId = InputValidator::readInt("Введите ID удаляемой транзакции дохода: ");
                auto tx = transactionManager.find(txId);
                auto inc = std::dynamic_pointer_cast<Income>(tx);
                if (inc && inc->getUserId() == currentUser->getUserId()) {
                    auto acc = accountManager.findById(inc->getAccountId());
                    try {
                        if (transactionManager.removeTransaction(txId, acc)) {
                            accountManager.save();
                            std::cout << "[OK] Доход удален, баланс счета скорректирован.\n";
                        }
                    } catch (const FinanceException& ex) {
                        std::cout << "\n" << ex.what() << "\n";
                    }
                } else {
                    std::cout << "[!] Транзакция дохода с таким ID не найдена.\n";
                }
                InputValidator::pauseConsole();
            } else if (act == 4) {
                transactionManager.sortByAmount(false);
                std::cout << "[OK] Транзакции отсортированы по сумме (по убыванию).\n";
            } else if (act == 5) {
                transactionManager.sortByDate(false);
                std::cout << "[OK] Транзакции отсортированы по дате (сначала новые).\n";
            } else if (act == 6) {
                menuSearchFilterIncome();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::menuEditIncome() {
        std::cout << "\n--- РЕДАКТИРОВАНИЕ ТРАНЗАКЦИИ ДОХОДА ---\n";
        int txId = InputValidator::readInt("Введите ID транзакции дохода: ");
        auto tx = transactionManager.find(txId);
        auto inc = std::dynamic_pointer_cast<Income>(tx);
        if (!inc || inc->getUserId() != currentUser->getUserId()) {
            std::cout << "[!] Транзакция дохода не найдена!\n";
            InputValidator::pauseConsole();
            return;
        }

        auto acc = accountManager.findById(inc->getAccountId());
        std::string curr = acc ? acc->getCurrency() : "BYN";
        double newAmt = InputValidator::readDouble("Новая сумма поступления (" + curr + "): ", 0.01);
        std::string newDate = InputValidator::readDate("Новая дата (ДД.ММ.ГГГГ)");
        std::cout << "Категории доходов:\n";
        for (const auto& c : categoryManager.getIncomeCategories()) {
            std::cout << "  [" << c->getCategoryId() << "] " << c->getCategoryName() << "\n";
        }
        int newCatId = InputValidator::readInt("Выберите ID категории: ");
        auto cat = categoryManager.findById(newCatId);
        if (!cat || !cat->isIncome()) {
            std::cout << "[!] Некорректная категория дохода!\n";
            InputValidator::pauseConsole();
            return;
        }
        std::string newSource = InputValidator::readString("Новый источник дохода [" + inc->getSource() + "] (Enter - оставить): ", true);
        std::string newDesc = InputValidator::readString("Новое описание [" + inc->getDescription() + "] (Enter - оставить): ", true);

        try {
            if (transactionManager.updateIncome(txId, newAmt, newDate, newCatId, newSource, newDesc, acc)) {
                accountManager.save();
                std::cout << "[OK] Запись о доходе успешно обновлена!\n";
            }
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuSearchFilterIncome() {
        InputValidator::clearScreen();
        std::cout << "\n--- ПОИСК И ФИЛЬТРАЦИЯ ДОХОДОВ ---\n";
        std::cout << " 1. Поиск по ID операции\n";
        std::cout << " 2. Поиск по ключевому слову в описании\n";
        std::cout << " 3. Фильтрация по периоду дат\n";
        std::cout << " 4. Фильтрация по категории\n";
        std::cout << " 5. Фильтрация по диапазону суммы\n";
        std::cout << " 0. Назад\n";

        int mode = InputValidator::readInt("Выберите режим [0-5]: ", 0, 5);
        if (mode == 0) return;

        std::vector<std::shared_ptr<Transaction>> filtered;
        if (mode == 1) {
            int id = InputValidator::readInt("Введите ID операции: ");
            auto tx = transactionManager.find(id);
            if (tx && tx->getUserId() == currentUser->getUserId()) filtered.push_back(tx);
        } else if (mode == 2) {
            std::string kw = InputValidator::readString("Введите текст для поиска: ");
            for (const auto& tx : transactionManager.find(kw)) {
                if (tx && tx->getUserId() == currentUser->getUserId()) filtered.push_back(tx);
            }
        } else if (mode == 3) {
            std::string sDate = InputValidator::readDate("Начальная дата (ДД.ММ.ГГГГ)");
            std::string eDate = InputValidator::readDate("Конечная дата (ДД.ММ.ГГГГ)");
            if (!InputValidator::isDateLessOrEqual(sDate, eDate)) {
                std::cout << "\n[!] Дата начала периода не может быть позже даты окончания!\n";
                InputValidator::pauseConsole();
                return;
            }
            filtered = transactionManager.filterByDateRange(currentUser->getUserId(), sDate, eDate);
        } else if (mode == 4) {
            for (const auto& c : categoryManager.getIncomeCategories()) {
                std::cout << "  [" << c->getCategoryId() << "] " << c->getCategoryName() << "\n";
            }
            int cId = InputValidator::readInt("Введите ID категории: ");
            filtered = transactionManager.filterByCategory(currentUser->getUserId(), cId);
        } else if (mode == 5) {
            double minA = InputValidator::readDouble("Минимальная сумма: ", 0.0);
            double maxA = InputValidator::readDouble("Максимальная сумма: ", minA);
            filtered = transactionManager.filterByAmountRange(currentUser->getUserId(), minA, maxA);
        }

        ConsoleTable tbl({ "ID", "Дата", "Сумма", "Счет", "Категория", "Источник", "Описание" });
        int count = 0;
        for (const auto& tx : filtered) {
            auto inc = std::dynamic_pointer_cast<Income>(tx);
            if (inc) {
                count++;
                auto acc = accountManager.findById(inc->getAccountId());
                std::string accName = acc ? acc->getAccountName() : ("ID=" + std::to_string(inc->getAccountId()));
                std::string curr = acc ? acc->getCurrency() : "BYN";
                std::ostringstream sAmt;
                sAmt << std::fixed << std::setprecision(2) << inc->getAmount() << " " << curr;
                tbl.addRow({
                    std::to_string(inc->getIncomeId()),
                    inc->getDate(),
                    sAmt.str(),
                    accName,
                    categoryManager.getCategoryName(inc->getCategoryId()),
                    inc->getSource(),
                    inc->getDescription()
                });
            }
        }

        if (count == 0) {
            std::cout << "\nПо заданным критериям записей о доходах не найдено.\n";
        } else {
            std::cout << "\nНайдено записей: " << count << "\n";
            tbl.print();
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuAddIncome() {
        InputValidator::clearScreen();
        std::cout << "\n--- РЕГИСТРАЦИЯ ДОХОДА ---\n";
        auto userAccounts = accountManager.getUserAccounts(currentUser->getUserId());
        if (userAccounts.empty()) {
            std::cout << "[!] Сначала создайте хотя бы один счет для начисления средств!\n";
            InputValidator::pauseConsole();
            return;
        }

        std::cout << "Доступные счета зачисления:\n";
        for (const auto& a : userAccounts) {
            std::cout << "  [" << a->getAccountId() << "] " << a->getAccountName()
                      << " (Остаток: " << std::fixed << std::setprecision(2) << a->getBalance()
                      << " " << a->getCurrency() << ")\n";
        }
        int accId = InputValidator::readInt("Выберите ID счета: ");
        auto targetAcc = accountManager.findById(accId);
        if (!targetAcc || targetAcc->getUserId() != currentUser->getUserId()) {
            std::cout << "[!] Некорректный ID счета!\n";
            InputValidator::pauseConsole();
            return;
        }

        std::cout << "\nКатегории доходов:\n";
        auto inCategories = categoryManager.getIncomeCategories();
        for (const auto& c : inCategories) {
            std::cout << "  [" << c->getCategoryId() << "] " << c->getIcon() << " " << c->getCategoryName() << "\n";
        }
        int catId = InputValidator::readInt("Выберите ID категории: ");
        auto cat = categoryManager.findById(catId);
        if (!cat || !cat->isIncome()) {
            std::cout << "[!] Некорректная категория дохода!\n";
            InputValidator::pauseConsole();
            return;
        }

        double amount = InputValidator::readDouble("Сумма поступления: ", 0.01);
        std::string date = InputValidator::readDate("Дата поступления (ДД.ММ.ГГГГ)");
        std::string source = InputValidator::readString("Источник дохода (Компания, Клиент, Банк): ");
        std::string desc = InputValidator::readString("Описание: ", true);

        try {
            auto income = TransactionFactory::createIncome(
                currentUser->getUserId(), accId, catId, amount, date, source, desc
            );

            transactionManager.addTransaction(income, targetAcc);
            accountManager.save();

            std::cout << "\n[OK] Доход успешно зарегистрирован! Новый остаток счета «"
                      << targetAcc->getAccountName() << "»: "
                      << std::fixed << std::setprecision(2) << targetAcc->getBalance() << " "
                      << targetAcc->getCurrency() << "\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    // --- Раздел учета расходов (с контролем баланса и лимитов) ---

    void FinanceSystem::menuManageExpense() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- ЖУРНАЛ РАСХОДОВ ---\n";
            auto allTx = transactionManager.getUserTransactions(currentUser->getUserId());

            ConsoleTable tbl({ "ID", "Дата", "Сумма", "Счет", "Категория", "Магазин/Получатель", "Метод", "Описание" });
            int expCount = 0;
            std::map<std::string, double> sumExpByCurr;

            for (const auto& tx : allTx) {
                auto exp = std::dynamic_pointer_cast<Expense>(tx);
                if (exp) {
                    expCount++;
                    auto acc = accountManager.findById(exp->getAccountId());
                    std::string accName = acc ? acc->getAccountName() : ("ID=" + std::to_string(exp->getAccountId()));
                    std::string curr = acc ? acc->getCurrency() : "BYN";
                    sumExpByCurr[curr] += exp->getAmount();
                    std::string catName = categoryManager.getCategoryName(exp->getCategoryId());

                    std::ostringstream sAmt;
                    sAmt << std::fixed << std::setprecision(2) << exp->getAmount() << " " << curr;

                    tbl.addRow({
                        std::to_string(exp->getExpenseId()),
                        exp->getDate(),
                        sAmt.str(),
                        accName,
                        catName,
                        exp->getMerchant(),
                        exp->getPaymentMethod(),
                        exp->getDescription()
                    });
                }
            }

            if (expCount == 0) {
                std::cout << "Записей о расходах пока нет.\n";
            } else {
                tbl.print();
                std::cout << "Всего расходов: " << expCount << " на общую сумму ";
                bool firstC = true;
                for (const auto& kv : sumExpByCurr) {
                    if (!firstC) std::cout << ", ";
                    std::cout << std::fixed << std::setprecision(2) << kv.second << " " << kv.first;
                    firstC = false;
                }
                std::cout << "\n";
            }

            std::cout << "\nДействия:\n"
                      << "  1 - Добавить расход (с контролем лимитов) | 2 - Редактировать расход | 3 - Удалить расход\n"
                      << "  4 - Сортировать по сумме                  | 5 - Сортировать по дате  | 6 - Поиск и фильтрация\n"
                      << "  0 - Назад\n";
            int act = InputValidator::readInt("Ваш выбор: ", 0, 6);
            if (act == 1) {
                menuAddExpense();
            } else if (act == 2) {
                menuEditExpense();
            } else if (act == 3) {
                int txId = InputValidator::readInt("Введите ID удаляемой транзакции расхода: ");
                auto tx = transactionManager.find(txId);
                auto exp = std::dynamic_pointer_cast<Expense>(tx);
                if (exp && exp->getUserId() == currentUser->getUserId()) {
                    auto acc = accountManager.findById(exp->getAccountId());
                    if (transactionManager.removeTransaction(txId, acc)) {
                        accountManager.save();
                        std::cout << "[OK] Расход удален, средства возвращены на баланс счета.\n";
                    }
                } else {
                    std::cout << "[!] Транзакция расхода с таким ID не найдена.\n";
                }
                InputValidator::pauseConsole();
            } else if (act == 4) {
                transactionManager.sortByAmount(false);
                std::cout << "[OK] Транзакции отсортированы по сумме расходов (по убыванию).\n";
            } else if (act == 5) {
                transactionManager.sortByDate(false);
                std::cout << "[OK] Транзакции отсортированы по дате.\n";
            } else if (act == 6) {
                menuSearchFilterExpense();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::menuEditExpense() {
        std::cout << "\n--- РЕДАКТИРОВАНИЕ ТРАНЗАКЦИИ РАСХОДА ---\n";
        int txId = InputValidator::readInt("Введите ID транзакции расхода: ");
        auto tx = transactionManager.find(txId);
        auto exp = std::dynamic_pointer_cast<Expense>(tx);
        if (!exp || exp->getUserId() != currentUser->getUserId()) {
            std::cout << "[!] Транзакция расхода не найдена!\n";
            InputValidator::pauseConsole();
            return;
        }

        auto acc = accountManager.findById(exp->getAccountId());
        std::string curr = acc ? acc->getCurrency() : "BYN";
        double newAmt = InputValidator::readDouble("Новая сумма расхода (" + curr + "): ", 0.01);
        std::string newDate = InputValidator::readDate("Новая дата (ДД.ММ.ГГГГ)");
        std::cout << "Категории расходов:\n";
        for (const auto& c : categoryManager.getExpenseCategories()) {
            std::cout << "  [" << c->getCategoryId() << "] " << c->getCategoryName() << "\n";
        }
        int newCatId = InputValidator::readInt("Выберите ID категории: ");
        auto cat = categoryManager.findById(newCatId);
        if (!cat || !cat->isExpense()) {
            std::cout << "[!] Некорректная категория расхода!\n";
            InputValidator::pauseConsole();
            return;
        }
        std::string newMerch = InputValidator::readString("Новый магазин/получатель [" + exp->getMerchant() + "] (Enter - оставить): ", true);
        std::string newPay = InputValidator::readString("Новый метод оплаты [" + exp->getPaymentMethod() + "] (Enter - оставить): ", true);
        std::string newDesc = InputValidator::readString("Новое описание [" + exp->getDescription() + "] (Enter - оставить): ", true);

        try {
            if (acc && acc->getBalance() + exp->getAmount() < newAmt) {
                throw InsufficientFundsException(acc->getBalance() + exp->getAmount(), newAmt);
            }

            // Проверка лимита активного бюджета при редактировании расхода (только BYN и в пределах периода бюджета)
            auto activeBudget = budgetManager.getActiveBudget(currentUser->getUserId());
            if (activeBudget && curr == "BYN" &&
                InputValidator::isDateLessOrEqual(activeBudget->getStartDate(), newDate) &&
                InputValidator::isDateLessOrEqual(newDate, activeBudget->getEndDate())) {

                std::string bStart = activeBudget->getStartDate();
                std::string bEnd = activeBudget->getEndDate();
                double currentSpent = transactionManager.getCategoryExpenseSum(
                    currentUser->getUserId(), newCatId, bStart, bEnd, accountManager, "BYN"
                );
                // Если старая версия этого же расхода уже входила в период бюджета и эту же категорию —
                // вычитаем её из уже потраченного, чтобы не посчитать её дважды при проверке лимита
                if (exp->getCategoryId() == newCatId &&
                    InputValidator::isDateLessOrEqual(bStart, exp->getDate()) &&
                    InputValidator::isDateLessOrEqual(exp->getDate(), bEnd)) {
                    currentSpent = (currentSpent > exp->getAmount()) ? (currentSpent - exp->getAmount()) : 0.0;
                }

                std::string warning;
                if (!budgetManager.checkLimit(currentUser->getUserId(), newCatId, newAmt, currentSpent, warning, cat->getCategoryName())) {
                    std::cout << "\n" << warning << "\n";
                    std::cout << "Желаете подтвердить изменение, несмотря на превышение лимита? (1 - Да, 0 - Отмена): ";
                    int confirm = InputValidator::readInt("", 0, 1);
                    if (confirm == 0) {
                        std::cout << "Редактирование отменено пользователем.\n";
                        InputValidator::pauseConsole();
                        return;
                    }
                }
            }

            if (transactionManager.updateExpense(txId, newAmt, newDate, newCatId, newMerch, newPay, newDesc, acc)) {
                accountManager.save();
                std::cout << "[OK] Запись о расходе успешно обновлена!\n";
            }
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuSearchFilterExpense() {
        InputValidator::clearScreen();
        std::cout << "\n--- ПОИСК И ФИЛЬТРАЦИЯ РАСХОДОВ ---\n";
        std::cout << " 1. Поиск по ID операции\n";
        std::cout << " 2. Поиск по ключевому слову в описании\n";
        std::cout << " 3. Фильтрация по периоду дат\n";
        std::cout << " 4. Фильтрация по категории\n";
        std::cout << " 5. Фильтрация по диапазону суммы\n";
        std::cout << " 0. Назад\n";

        int mode = InputValidator::readInt("Выберите режим [0-5]: ", 0, 5);
        if (mode == 0) return;

        std::vector<std::shared_ptr<Transaction>> filtered;
        if (mode == 1) {
            int id = InputValidator::readInt("Введите ID операции: ");
            auto tx = transactionManager.find(id);
            if (tx && tx->getUserId() == currentUser->getUserId()) filtered.push_back(tx);
        } else if (mode == 2) {
            std::string kw = InputValidator::readString("Введите текст для поиска: ");
            for (const auto& tx : transactionManager.find(kw)) {
                if (tx && tx->getUserId() == currentUser->getUserId()) filtered.push_back(tx);
            }
        } else if (mode == 3) {
            std::string sDate = InputValidator::readDate("Начальная дата (ДД.ММ.ГГГГ)");
            std::string eDate = InputValidator::readDate("Конечная дата (ДД.ММ.ГГГГ)");
            if (!InputValidator::isDateLessOrEqual(sDate, eDate)) {
                std::cout << "\n[!] Дата начала периода не может быть позже даты окончания!\n";
                InputValidator::pauseConsole();
                return;
            }
            filtered = transactionManager.filterByDateRange(currentUser->getUserId(), sDate, eDate);
        } else if (mode == 4) {
            for (const auto& c : categoryManager.getExpenseCategories()) {
                std::cout << "  [" << c->getCategoryId() << "] " << c->getCategoryName() << "\n";
            }
            int cId = InputValidator::readInt("Введите ID категории: ");
            filtered = transactionManager.filterByCategory(currentUser->getUserId(), cId);
        } else if (mode == 5) {
            double minA = InputValidator::readDouble("Минимальная сумма: ", 0.0);
            double maxA = InputValidator::readDouble("Максимальная сумма: ", minA);
            filtered = transactionManager.filterByAmountRange(currentUser->getUserId(), minA, maxA);
        }

        ConsoleTable tbl({ "ID", "Дата", "Сумма", "Счет", "Категория", "Магазин/Получатель", "Метод", "Описание" });
        int count = 0;
        for (const auto& tx : filtered) {
            auto exp = std::dynamic_pointer_cast<Expense>(tx);
            if (exp) {
                count++;
                auto acc = accountManager.findById(exp->getAccountId());
                std::string accName = acc ? acc->getAccountName() : ("ID=" + std::to_string(exp->getAccountId()));
                std::string curr = acc ? acc->getCurrency() : "BYN";
                std::ostringstream sAmt;
                sAmt << std::fixed << std::setprecision(2) << exp->getAmount() << " " << curr;
                tbl.addRow({
                    std::to_string(exp->getExpenseId()),
                    exp->getDate(),
                    sAmt.str(),
                    accName,
                    categoryManager.getCategoryName(exp->getCategoryId()),
                    exp->getMerchant(),
                    exp->getPaymentMethod(),
                    exp->getDescription()
                });
            }
        }

        if (count == 0) {
            std::cout << "\nПо заданным критериям записей о расходах не найдено.\n";
        } else {
            std::cout << "\nНайдено записей: " << count << "\n";
            tbl.print();
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuAddExpense() {
        InputValidator::clearScreen();
        std::cout << "\n--- РЕГИСТРАЦИЯ РАСХОДА (С КОНТРОЛЕМ БАЛАНСА И ЛИМИТОВ) ---\n";
        auto userAccounts = accountManager.getUserAccounts(currentUser->getUserId());
        if (userAccounts.empty()) {
            std::cout << "[!] У Вас нет счетов для оплаты!\n";
            InputValidator::pauseConsole();
            return;
        }

        std::cout << "Доступные счета списания:\n";
        for (const auto& a : userAccounts) {
            std::cout << "  [" << a->getAccountId() << "] " << a->getAccountName()
                      << " (Остаток: " << std::fixed << std::setprecision(2) << a->getBalance()
                      << " " << a->getCurrency() << ")\n";
        }
        int accId = InputValidator::readInt("Выберите ID счета списания: ");
        auto targetAcc = accountManager.findById(accId);
        if (!targetAcc || targetAcc->getUserId() != currentUser->getUserId()) {
            std::cout << "[!] Некорректный ID счета!\n";
            InputValidator::pauseConsole();
            return;
        }

        std::cout << "\nКатегории расходов:\n";
        auto outCategories = categoryManager.getExpenseCategories();
        for (const auto& c : outCategories) {
            std::cout << "  [" << c->getCategoryId() << "] " << c->getIcon() << " " << c->getCategoryName() << "\n";
        }
        int catId = InputValidator::readInt("Выберите ID категории: ");
        auto cat = categoryManager.findById(catId);
        if (!cat || !cat->isExpense()) {
            std::cout << "[!] Некорректная категория расхода!\n";
            InputValidator::pauseConsole();
            return;
        }

        double amount = InputValidator::readDouble("Сумма расхода: ", 0.01);

        try {
            if (targetAcc->getBalance() < amount) {
                throw InsufficientFundsException(targetAcc->getBalance(), amount);
            }

            std::string date = InputValidator::readDate("Дата операции (ДД.ММ.ГГГГ)");
            std::string merchant = InputValidator::readString("Магазин / Поставщик услуг (напр., «Евроопт»): ");
            std::string payMethod = InputValidator::readString("Метод оплаты (Карта / Наличные / QR-код) [Карта]: ", true);
            if (payMethod.empty()) payMethod = "Карта";
            std::string desc = InputValidator::readString("Описание: ", true);

            // Проверка лимита категории в рамках активного бюджета (только для счетов BYN и дат внутри периода)
            auto activeBudget = budgetManager.getActiveBudget(currentUser->getUserId());
            if (activeBudget && targetAcc->getCurrency() == "BYN" &&
                InputValidator::isDateLessOrEqual(activeBudget->getStartDate(), date) &&
                InputValidator::isDateLessOrEqual(date, activeBudget->getEndDate())) {

                double currentSpent = transactionManager.getCategoryExpenseSum(
                    currentUser->getUserId(), catId,
                    activeBudget->getStartDate(), activeBudget->getEndDate(),
                    accountManager, "BYN"
                );
                std::string warning;
                bool limitOk = budgetManager.checkLimit(
                    currentUser->getUserId(), catId, amount, currentSpent, warning, cat->getCategoryName()
                );
                if (!limitOk) {
                    std::cout << "\n" << warning << "\n";
                    std::cout << "Желаете подтвердить операцию, несмотря на превышение лимита? (1 - Да, 0 - Отмена): ";
                    int confirm = InputValidator::readInt("", 0, 1);
                    if (confirm == 0) {
                        std::cout << "Операция отменена пользователем.\n";
                        InputValidator::pauseConsole();
                        return;
                    }
                }
            }

            auto expense = TransactionFactory::createExpense(
                currentUser->getUserId(), accId, catId, amount, date, merchant, payMethod, desc
            );

            transactionManager.addTransaction(expense, targetAcc);
            accountManager.save();

            std::cout << "\n[OK] Расход успешно списан! Новый остаток счета «"
                      << targetAcc->getAccountName() << "»: "
                      << std::fixed << std::setprecision(2) << targetAcc->getBalance() << " "
                      << targetAcc->getCurrency() << "\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    // --- Раздел бюджетов и лимитов ---

    void FinanceSystem::menuManageBudget() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- УПРАВЛЕНИЕ ЛИЧНЫМ БЮДЖЕТОМ И ЛИМИТАМИ ---\n";
            auto activeBudget = budgetManager.getActiveBudget(currentUser->getUserId());

            if (!activeBudget) {
                std::cout << "У Вас сейчас нет активного утвержденного бюджета!\n";
            } else {
                std::cout << "Активный бюджет (ID=" << activeBudget->getBudgetId() << "):\n";
                std::cout << "  Период: с " << activeBudget->getStartDate() << " по " << activeBudget->getEndDate() << "\n";
                std::cout << "  Планируемые доходы:  " << std::fixed << std::setprecision(2) << activeBudget->getTotalIncome() << " BYN\n";
                std::cout << "  Планируемые расходы: " << activeBudget->getTotalBudget() << " BYN\n";
                std::cout << "  Статус: " << activeBudget->getStatus() << "\n";

                // Отображение лимитов
                auto limits = budgetManager.getBudgetLimits(activeBudget->getBudgetId());
                if (!limits.empty()) {
                    std::cout << "\nУстановленные лимиты по категориям:\n";
                    ConsoleTable limTbl({ "ID", "Категория", "Лимит (BYN)", "Фактически потрачено (BYN)", "Остаток лимита", "Статус" });

                    for (const auto& l : limits) {
                        std::string catName = categoryManager.getCategoryName(l->getCategoryId());
                        double spent = transactionManager.getCategoryExpenseSum(
                            currentUser->getUserId(), l->getCategoryId(),
                            activeBudget->getStartDate(), activeBudget->getEndDate(),
                            accountManager, "BYN"
                        );
                        double remaining = l->getLimitAmount() - spent;
                        std::string st = (remaining >= 0) ? "В норме" : "ПРЕВЫШЕН (!)";

                        std::ostringstream sLim, sSp, sRem;
                        sLim << std::fixed << std::setprecision(2) << l->getLimitAmount();
                        sSp << std::fixed << std::setprecision(2) << spent;
                        sRem << std::fixed << std::setprecision(2) << remaining;

                        limTbl.addRow({
                            std::to_string(l->getLimitId()),
                            catName,
                            sLim.str(),
                            sSp.str(),
                            sRem.str(),
                            st
                        });
                    }
                    limTbl.print();
                } else {
                    std::cout << "Пока не задано ни одного лимита по категориям.\n";
                }
            }

            std::cout << "\nДействия: 1 - Создать новый бюджет | 2 - Задать/изменить лимит категории | 3 - Мониторинг бюджета | 4 - Удалить бюджет | 0 - Назад\n";
            int act = InputValidator::readInt("Ваш выбор: ", 0, 4);
            if (act == 1) {
                menuCreateBudget();
            } else if (act == 2) {
                menuSetLimits();
            } else if (act == 3) {
                menuMonitorBudget();
            } else if (act == 4) {
                auto budgets = budgetManager.getUserBudgets(currentUser->getUserId());
                if (budgets.empty()) {
                    std::cout << "[!] У Вас нет бюджетов для удаления.\n";
                } else {
                    std::cout << "Ваши бюджеты:\n";
                    for (const auto& b : budgets) {
                        std::cout << "  [" << b->getBudgetId() << "] Период: " << b->getStartDate()
                                  << " - " << b->getEndDate() << " (" << b->getStatus() << ")\n";
                    }
                    int bId = InputValidator::readInt("Введите ID удаляемого бюджета: ");
                    auto targetB = budgetManager.findBudgetById(bId);
                    if (targetB && targetB->getUserId() == currentUser->getUserId()) {
                        if (budgetManager.deleteBudget(bId)) {
                            std::cout << "[OK] Бюджет и связанные с ним лимиты удалены.\n";
                        }
                    } else {
                        std::cout << "[!] Бюджет с таким ID не найден.\n";
                    }
                }
                InputValidator::pauseConsole();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::menuMonitorBudget() {
        InputValidator::clearScreen();
        std::cout << "\n--- МОНИТОРИНГ ИСПОЛНЕНИЯ БЮДЖЕТА ---\n";
        auto activeBudget = budgetManager.getActiveBudget(currentUser->getUserId());
        if (!activeBudget) {
            std::cout << "[!] Активный бюджет не утвержден.\n";
            InputValidator::pauseConsole();
            return;
        }

        double factInc = transactionManager.getTotalIncome(
            currentUser->getUserId(), activeBudget->getStartDate(), activeBudget->getEndDate(),
            accountManager, "BYN"
        );
        double factExp = transactionManager.getTotalExpense(
            currentUser->getUserId(), activeBudget->getStartDate(), activeBudget->getEndDate(),
            accountManager, "BYN"
        );

        std::cout << "Период бюджета: " << activeBudget->getStartDate() << " - " << activeBudget->getEndDate() << "\n";
        std::cout << "Доходы (План / Факт):  " << std::fixed << std::setprecision(2)
                  << activeBudget->getTotalIncome() << " / " << factInc << " BYN\n";
        std::cout << "Расходы (Лимит / Факт): " << activeBudget->getTotalBudget() << " / " << factExp << " BYN\n";

        if (factExp > activeBudget->getTotalBudget()) {
            std::cout << "[!] ВНИМАНИЕ: Общий лимит бюджета превышен на "
                      << (factExp - activeBudget->getTotalBudget()) << " BYN!\n";
        } else {
            std::cout << "[OK] Остаток общего бюджетного лимита: "
                      << (activeBudget->getTotalBudget() - factExp) << " BYN\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuCreateBudget() {
        InputValidator::clearScreen();
        std::cout << "\n--- ФОРМИРОВАНИЕ И УТВЕРЖДЕНИЕ БЮДЖЕТНОГО ПЛАНА ---\n";
        std::string start = InputValidator::readDate("Дата начала бюджетного периода (ДД.ММ.ГГГГ)");
        std::string end = InputValidator::readDate("Дата окончания бюджетного периода (ДД.ММ.ГГГГ)");
        double plannedIncome = InputValidator::readDouble("Ожидаемый суммарный объем доходов (BYN): ", 0.0);
        double plannedBudget = InputValidator::readDouble("Предельный общий лимит трат (BYN): ", 0.0);
        std::string notes = InputValidator::readString("Примечание к плану бюджета: ", true);

        try {
            auto budget = budgetManager.createBudget(
                currentUser->getUserId(), start, end, plannedIncome, plannedBudget, "Активный", notes
            );
            std::cout << "\n[OK] Бюджет успешно утвержден с ID=" << budget->getBudgetId() << "!\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuSetLimits() {
        auto activeBudget = budgetManager.getActiveBudget(currentUser->getUserId());
        if (!activeBudget) {
            std::cout << "[!] Сначала создайте активный бюджет!\n";
            InputValidator::pauseConsole();
            return;
        }

        InputValidator::clearScreen();
        std::cout << "\n--- УСТАНОВКА ЛИМИТА ПО КАТЕГОРИИ РАСХОДОВ ---\n";
        auto expCats = categoryManager.getExpenseCategories();
        for (const auto& c : expCats) {
            std::cout << "  [" << c->getCategoryId() << "] " << c->getIcon() << " " << c->getCategoryName() << "\n";
        }
        int catId = InputValidator::readInt("Выберите ID категории: ");
        auto cat = categoryManager.findById(catId);
        if (!cat || !cat->isExpense()) {
            std::cout << "[!] Некорректная категория!\n";
            InputValidator::pauseConsole();
            return;
        }

        double limitAmt = InputValidator::readDouble("Предельная сумма лимита (BYN): ", 1.0);
        std::string note = InputValidator::readString("Заметка к лимиту: ", true);

        try {
            auto lim = budgetManager.setCategoryLimit(activeBudget->getBudgetId(), catId, limitAmt, note);
            std::cout << "\n[OK] Лимит по категории «" << cat->getCategoryName() << "» установлен в размере "
                      << std::fixed << std::setprecision(2) << lim->getLimitAmount() << " BYN!\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    // --- Раздел аналитических отчетов и экспорта ---

    void FinanceSystem::menuReports() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- АНАЛИТИЧЕСКИЕ ФИНАНСОВЫЕ ОТЧЕТЫ ---\n";
            std::cout << " 1. Сформировать сводный финансовый отчет (Баланс, Категории, Лимиты)\n";
            std::cout << " 2. Сформировать отчет по структуре расходов (% трат)\n";
            std::cout << " 3. Просмотреть историю сохраненных отчетов\n";
            std::cout << " 4. Экспортировать отчет в файл\n";
            std::cout << " 0. Назад\n";
            std::cout << "------------------------------------------------------\n";

            int act = InputValidator::readInt("Ваш выбор: ", 0, 4);
            InputValidator::clearScreen();
            if (act == 1) {
                menuGenerateSummaryReport();
            } else if (act == 2) {
                std::string start = InputValidator::readDate("Начало периода (ДД.ММ.ГГГГ)");
                std::string end = InputValidator::readDate("Конец периода (ДД.ММ.ГГГГ)");
                try {
                    auto rep = reportManager.generateExpenseStructureReport(
                        currentUser->getUserId(), start, end, transactionManager, categoryManager, &accountManager
                    );
                    std::cout << rep->getReportData();
                } catch (const FinanceException& ex) {
                    std::cout << "\n" << ex.what() << "\n";
                }
                InputValidator::pauseConsole();
            } else if (act == 3) {
                auto reports = reportManager.getUserReports(currentUser->getUserId());
                if (reports.empty()) {
                    std::cout << "Сохраненных отчетов пока нет.\n";
                } else {
                    ConsoleTable tbl({ "ID", "Тип отчета", "Дата генерации", "Период" });
                    for (const auto& r : reports) {
                        tbl.addRow({
                            std::to_string(r->getReportId()),
                            r->getReportType(),
                            r->getGeneratedDate(),
                            r->getPeriodAnalyzed()
                        });
                    }
                    tbl.print();

                    std::cout << "\nЖелаете просмотреть текст отчета? (1 - Да, 0 - Нет): ";
                    int v = InputValidator::readInt("", 0, 1);
                    if (v == 1) {
                        int rId = InputValidator::readInt("Введите ID отчета: ");
                        auto r = reportManager.findById(rId);
                        if (r && r->getUserId() == currentUser->getUserId()) {
                            std::cout << r->getReportData();
                        } else {
                            std::cout << "[!] Отчет не найден.\n";
                        }
                    }
                }
                InputValidator::pauseConsole();
            } else if (act == 4) {
                menuExportReport();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::menuGenerateSummaryReport() {
        std::string start = InputValidator::readDate("Начало периода (ДД.ММ.ГГГГ)");
        std::string end = InputValidator::readDate("Конец периода (ДД.ММ.ГГГГ)");

        auto activeBudget = budgetManager.getActiveBudget(currentUser->getUserId());
        int bId = activeBudget ? activeBudget->getBudgetId() : 0;

        std::shared_ptr<Report> rep;
        try {
            rep = reportManager.generateSummaryReport(
                currentUser->getUserId(), bId, start, end,
                transactionManager, categoryManager, budgetManager, &accountManager
            );
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
            InputValidator::pauseConsole();
            return;
        }

        std::cout << rep->getReportData();

        std::cout << "Сохранить отчет в отдельный текстовый файл? (1 - Да, 0 - Нет): ";
        int exp = InputValidator::readInt("", 0, 1);
        if (exp == 1) {
            std::string path = InputValidator::readString("Введите имя файла для сохранения (напр., financial_report.txt): ");
            try {
                reportManager.exportReportToFile(rep->getReportId(), path);
                std::cout << "[OK] Отчет успешно экспортирован в файл «" << path << "»!\n";
            } catch (const FinanceException& ex) {
                std::cout << "\n" << ex.what() << "\n";
            }
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuExportReport() {
        int rId = InputValidator::readInt("Введите ID отчета для экспорта: ");
        auto rep = reportManager.findById(rId);
        if (!rep || rep->getUserId() != currentUser->getUserId()) {
            std::cout << "[!] Отчет с таким ID не найден!\n";
            InputValidator::pauseConsole();
            return;
        }

        std::string path = InputValidator::readString("Введите путь к файлу: ");
        try {
            reportManager.exportReportToFile(rId, path);
            std::cout << "[OK] Отчет успешно экспортирован в «" << path << "»!\n";
        } catch (const FinanceException& ex) {
            std::cout << "\n" << ex.what() << "\n";
        }
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuViewCategories() {
        std::cout << "\n--- СПРАВОЧНИК КАТЕГОРИЙ ДОХОДОВ И РАСХОДОВ ---\n";
        ConsoleTable tbl({ "ID", "Тип", "Иконка", "Название категории", "Описание" });
        for (const auto& c : categoryManager.getAllCategories()) {
            std::string tRu = c->isIncome() ? "Доход (+)" : "Расход (-)";
            tbl.addRow({
                std::to_string(c->getCategoryId()),
                tRu,
                c->getIcon(),
                c->getCategoryName(),
                c->getDescription()
            });
        }
        tbl.print();
        InputValidator::pauseConsole();
    }

    void FinanceSystem::menuUserProfile() {
        std::cout << "\n======================================================\n";
        std::cout << "                  ПРОФИЛЬ ПОЛЬЗОВАТЕЛЯ\n";
        std::cout << "======================================================\n";
        std::cout << "  ID:            " << currentUser->getUserId() << "\n";
        std::cout << "  Логин:         " << currentUser->getLogin() << "\n";
        std::cout << "  ФИО:           " << currentUser->getFullName() << "\n";
        std::cout << "  Телефон:       " << currentUser->getPhone() << "\n";
        std::cout << "  Роль в системе: " << currentUser->getRoleDisplayName() << "\n";
        std::cout << "  Заметки:       " << currentUser->getNotes() << "\n";
        std::cout << "======================================================\n";
        InputValidator::pauseConsole();
    }

    // --- Панель администратора (пользователи, категории, все операции, статистика) ---

    void FinanceSystem::adminManageUsers() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- АДМИНИСТРИРОВАНИЕ ПОЛЬЗОВАТЕЛЕЙ ---\n";
            ConsoleTable tbl({ "ID", "Логин", "ФИО", "Телефон", "Роль", "Заметки" });
            for (const auto& u : userManager.getAllUsers()) {
                tbl.addRow({
                    std::to_string(u->getUserId()),
                    u->getLogin(),
                    u->getFullName(),
                    u->getPhone(),
                    u->getRoleDisplayName(),
                    u->getNotes()
                });
            }
            tbl.print();

            std::cout << "\nДействия: 1 - Сменить роль | 2 - Редактировать контактные данные | 3 - Удалить пользователя | 0 - Назад\n";
            int act = InputValidator::readInt("Ваш выбор: ", 0, 3);
            if (act == 1) {
                int uId = InputValidator::readInt("Введите ID пользователя: ");
                std::string newRole = InputValidator::readString("Новая роль (Администратор / Пользователь): ");
                try {
                    if (userManager.updateUserRole(uId, newRole)) {
                        std::cout << "[OK] Роль успешно обновлена.\n";
                    } else {
                        std::cout << "[!] Пользователь не найден.\n";
                    }
                } catch (const FinanceException& ex) {
                    std::cout << "\n" << ex.what() << "\n";
                }
                InputValidator::pauseConsole();
            } else if (act == 2) {
                int uId = InputValidator::readInt("Введите ID пользователя для редактирования: ");
                auto u = userManager.findById(uId);
                if (!u) {
                    std::cout << "[!] Пользователь не найден.\n";
                } else {
                    std::string newName = InputValidator::readString("Новое ФИО [" + u->getFullName() + "] (Enter - оставить): ", true);
                    std::string newPhone = InputValidator::readString("Новый телефон [" + u->getPhone() + "] (Enter - оставить): ", true);
                    std::string newNotes = InputValidator::readString("Новые заметки [" + u->getNotes() + "] (Enter - оставить): ", true);
                    if (userManager.updateUserContacts(uId, newName, newPhone, newNotes)) {
                        std::cout << "[OK] Контактные сведения пользователя обновлены.\n";
                    }
                }
                InputValidator::pauseConsole();
            } else if (act == 3) {
                int uId = InputValidator::readInt("Введите ID пользователя для удаления: ");
                if (uId == currentUser->getUserId()) {
                    std::cout << "[!] Нельзя удалить собственную активную учетную запись!\n";
                    InputValidator::pauseConsole();
                    continue;
                }
                try {
                    if (userManager.deleteUser(uId)) {
                        // Каскадное удаление всех связанных финансовых записей пользователя
                        transactionManager.deleteUserTransactions(uId);
                        accountManager.deleteUserAccounts(uId);
                        budgetManager.deleteUserBudgets(uId);
                        reportManager.deleteUserReports(uId);
                        std::cout << "[OK] Пользователь и все связанные с ним финансовые записи успешно удалены.\n";
                    } else {
                        std::cout << "[!] Пользователь не найден.\n";
                    }
                } catch (const FinanceException& ex) {
                    std::cout << "\n" << ex.what() << "\n";
                }
                InputValidator::pauseConsole();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::adminManageCategories() {
        while (true) {
            InputValidator::clearScreen();
            std::cout << "\n--- АДМИНИСТРИРОВАНИЕ КАТЕГОРИЙ ---\n";
            ConsoleTable tbl({ "ID", "Тип", "Иконка", "Название", "Описание" });
            for (const auto& c : categoryManager.getAllCategories()) {
                tbl.addRow({
                    std::to_string(c->getCategoryId()),
                    c->getTypeDisplayName(),
                    c->getIcon(),
                    c->getCategoryName(),
                    c->getDescription()
                });
            }
            tbl.print();

            std::cout << "\nДействия: 1 - Добавить категорию | 2 - Редактировать | 3 - Удалить | 0 - Назад\n";
            int act = InputValidator::readInt("Ваш выбор: ", 0, 3);
            if (act == 1) {
                InputValidator::clearScreen();
                std::cout << "\n--- ДОБАВЛЕНИЕ КАТЕГОРИИ ---\n";
                std::string name = InputValidator::readString("Название категории: ");
                std::string type = InputValidator::readString("Тип (Доход / Расход): ");
                std::string icon = InputValidator::readString("Иконка / символ: ");
                std::string desc = InputValidator::readString("Описание: ", true);

                try {
                    categoryManager.createCategory(name, type, icon, desc);
                    std::cout << "[OK] Категория добавлена.\n";
                } catch (const FinanceException& ex) {
                    std::cout << "\n" << ex.what() << "\n";
                }
                InputValidator::pauseConsole();
            } else if (act == 2) {
                int cId = InputValidator::readInt("Введите ID категории: ");
                auto cat = categoryManager.findById(cId);
                if (!cat) {
                    std::cout << "[!] Категория не найдена.\n";
                } else {
                    std::string name = InputValidator::readString("Новое название [" + cat->getCategoryName() + "] (Enter - оставить): ", true);
                    std::string icon = InputValidator::readString("Новая иконка [" + cat->getIcon() + "] (Enter - оставить): ", true);
                    std::string desc = InputValidator::readString("Новое описание [" + cat->getDescription() + "] (Enter - оставить): ", true);

                    if (categoryManager.updateCategory(cId, name, icon, desc)) {
                        std::cout << "[OK] Категория обновлена.\n";
                    } else {
                        std::cout << "[!] Не удалось обновить категорию.\n";
                    }
                }
                InputValidator::pauseConsole();
            } else if (act == 3) {
                int cId = InputValidator::readInt("Введите ID категории для удаления: ");
                try {
                    if (categoryManager.deleteCategory(cId)) {
                        std::cout << "[OK] Категория удалена.\n";
                    } else {
                        std::cout << "[!] Категория не найдена.\n";
                    }
                } catch (const FinanceException& ex) {
                    std::cout << "\n" << ex.what() << "\n";
                }
                InputValidator::pauseConsole();
            } else {
                break;
            }
        }
    }

    void FinanceSystem::adminViewAllTransactions() {
        std::cout << "\n--- ВСЕ ТРАНЗАКЦИИ СИСТЕМЫ ---\n";
        auto allTx = transactionManager.getAllTransactions();

        ConsoleTable tbl({ "ID", "Тип", "ID польз.", "ID счета", "ID катег.", "Сумма", "Дата", "Описание" });
        for (const auto& tx : allTx) {
            std::ostringstream sAmt;
            sAmt << std::fixed << std::setprecision(2) << tx->getAmount();
            tbl.addRow({
                std::to_string(tx->getId()),
                (tx->isIncome() ? "Доход" : "Расход"),
                std::to_string(tx->getUserId()),
                std::to_string(tx->getAccountId()),
                std::to_string(tx->getCategoryId()),
                sAmt.str(),
                tx->getDate(),
                tx->getDescription()
            });
        }
        tbl.print();
        std::cout << "Всего транзакций в базе: " << allTx.size() << "\n";
        InputValidator::pauseConsole();
    }

    void FinanceSystem::adminSystemStats() {
        std::cout << "\n======================================================\n";
        std::cout << "               СИСТЕМНАЯ СТАТИСТИКА\n";
        std::cout << "======================================================\n";
        std::cout << " Пользователей в системе:        " << userManager.getAllUsers().size() << "\n";
        std::cout << " Счетов пользователей:           " << accountManager.getAllAccounts().size() << "\n";
        std::cout << " Категорий в классификаторе:     " << categoryManager.getAllCategories().size() << "\n";
        std::cout << " Всего проведенных транзакций:   " << transactionManager.getAllTransactions().size() << "\n";
        std::cout << " Всего создано объектов Record:  " << Record::getTotalRecordsCreated() << "\n";
        std::cout << "======================================================\n";
        InputValidator::pauseConsole();
    }

}
