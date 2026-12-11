#include "Services.h"
#include "Common.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace ZenMoneyApp {

    // --- UserManager: пользователи, авторизация, регистрация и роли ---

    UserManager::UserManager(const std::string& storagePath)
        : userStorage(storagePath) {
        load();
        initializeDefaultAdmin();
    }

    void UserManager::load() {
        userStorage.loadFromFile();
    }

    void UserManager::save() {
        userStorage.saveToFile();
    }

    // Если база пользователей пустая (первый запуск), автоматически создаем дефолтного админа
    void UserManager::initializeDefaultAdmin() {
        if (userStorage.empty()) {
            std::string adminHash = InputValidator::encryptPassword("admin123");
            auto admin = std::make_shared<User>(
                1, "admin", adminHash, "Главный Администратор", "+375291234567", "Администратор", "Системная учетная запись"
            );
            userStorage.add(admin);
            save();
        }
    }

    std::shared_ptr<User> UserManager::authenticate(const std::string& login, const std::string& rawPassword) {
        auto user = findByLogin(login);
        if (!user) {
            throw ValidationException("Пользователь с логином \"" + login + "\" не найден!");
        }

        std::string expectedHash = InputValidator::encryptPassword(rawPassword);
        if (user->getPasswordHash() != expectedHash) {
            throw ValidationException("Неверный пароль! Доступ запрещен.");
        }

        return user;
    }

    std::shared_ptr<User> UserManager::registerUser(
        const std::string& login, const std::string& rawPassword,
        const std::string& fullName, const std::string& phone,
        const std::string& role, const std::string& notes) {

        if (login.empty() || rawPassword.empty()) {
            throw ValidationException("Логин и пароль не могут быть пустыми!");
        }

        if (findByLogin(login) != nullptr) {
            throw ValidationException("Такой логин уже занят!");
        }

        std::string normalizedRole;
        if (role == "Администратор" || role == "Admin") {
            normalizedRole = "Администратор";
        } else if (role == "Пользователь" || role == "User") {
            normalizedRole = "Пользователь";
        } else {
            throw ValidationException("Недопустимая роль. Допустимые значения: Администратор или Пользователь.");
        }

        std::string encPassword = InputValidator::encryptPassword(rawPassword);
        int newId = Record::generateId();

        auto newUser = std::make_shared<User>(newId, login, encPassword, fullName, phone, normalizedRole, notes);
        userStorage.add(newUser);
        save();
        return newUser;
    }

    std::shared_ptr<User> UserManager::findById(int userId) const {
        return userStorage.getById(userId);
    }

    std::shared_ptr<User> UserManager::findByLogin(const std::string& login) const {
        auto matches = userStorage.filter([&login](const std::shared_ptr<User>& u) {
            return u && u->getLogin() == login;
        });
        if (!matches.empty()) {
            return matches.front();
        }
        return nullptr;
    }

    const std::vector<std::shared_ptr<User>>& UserManager::getAllUsers() const {
        return userStorage.getAll();
    }

    bool UserManager::deleteUser(int userId) {
        auto user = findById(userId);
        if (!user) return false;
        if (user->getLogin() == "admin") {
            throw ValidationException("Нельзя удалить главного администратора системы!");
        }
        bool removed = userStorage.remove(userId);
        if (removed) {
            save();
        }
        return removed;
    }

    bool UserManager::updateUserRole(int userId, const std::string& newRole) {
        std::string normalizedRole;
        if (newRole == "Администратор" || newRole == "Admin") {
            normalizedRole = "Администратор";
        } else if (newRole == "Пользователь" || newRole == "User") {
            normalizedRole = "Пользователь";
        } else {
            throw ValidationException("Недопустимая роль. Допустимые значения: Администратор или Пользователь.");
        }
        auto user = findById(userId);
        if (!user) return false;
        if (user->getLogin() == "admin" && normalizedRole != "Администратор") {
            throw ValidationException("Нельзя понизить роль встроенного главного администратора 'admin'.");
        }
        user->setRole(normalizedRole);
        save();
        return true;
    }

    bool UserManager::updateUserContacts(int userId, const std::string& newFullName,
                                         const std::string& newPhone, const std::string& newNotes) {
        auto user = findById(userId);
        if (!user) return false;
        if (!newFullName.empty()) user->setFullName(newFullName);
        if (!newPhone.empty()) user->setPhone(newPhone);
        if (!newNotes.empty()) user->setNotes(newNotes);
        save();
        return true;
    }

    // --- AccountManager: счета и переводы между ними ---

    AccountManager::AccountManager(const std::string& storagePath)
        : accountStorage(storagePath) {
        load();
    }

    void AccountManager::load() {
        accountStorage.loadFromFile();
    }

    void AccountManager::save() {
        accountStorage.saveToFile();
    }

    std::shared_ptr<Account> AccountManager::createAccount(
        int userId, const std::string& accountName, const std::string& accountType,
        double initBalance, const std::string& currency, const std::string& notes) {

        if (accountName.empty()) {
            throw ValidationException("Название счета не может быть пустым!");
        }
        if (!isNonNegative(initBalance)) {
            throw ValidationException("Начальный баланс счета не может быть отрицательным!");
        }

        int newId = Record::generateId();
        std::string date = InputValidator::getCurrentDate();

        auto acc = std::make_shared<Account>(
            newId, userId, accountName, accountType, initBalance, currency, date, notes
        );

        accountStorage.add(acc);
        save();
        return acc;
    }

    std::shared_ptr<Account> AccountManager::findById(int accountId) const {
        return accountStorage.getById(accountId);
    }

    std::vector<std::shared_ptr<Account>> AccountManager::getUserAccounts(int userId) const {
        return accountStorage.filter([userId](const std::shared_ptr<Account>& a) {
            return a && a->getUserId() == userId;
        });
    }

    const std::vector<std::shared_ptr<Account>>& AccountManager::getAllAccounts() const {
        return accountStorage.getAll();
    }

    bool AccountManager::deleteAccount(int accountId) {
        bool res = accountStorage.remove(accountId);
        if (res) {
            save();
        }
        return res;
    }

    void AccountManager::deleteUserAccounts(int userId) {
        auto userAccs = getUserAccounts(userId);
        bool changed = false;
        for (const auto& acc : userAccs) {
            if (acc && accountStorage.remove(acc->getAccountId())) {
                changed = true;
            }
        }
        if (changed) {
            save();
        }
    }

    bool AccountManager::updateAccount(int accountId, const std::string& newName,
                                       const std::string& newType, const std::string& newNotes) {
        auto acc = findById(accountId);
        if (!acc) return false;

        if (!newName.empty()) acc->setAccountName(newName);
        if (!newType.empty()) acc->setAccountType(newType);
        if (!newNotes.empty()) acc->setNotes(newNotes);

        save();
        return true;
    }

    bool AccountManager::transfer(int fromAccountId, int toAccountId, double amount, const std::string& note) {
        if (fromAccountId == toAccountId) {
            throw ValidationException("Нельзя перевести средства на тот же самый счет!");
        }
        if (!isPositiveAmount(amount)) {
            throw ValidationException("Сумма перевода должна быть строго положительной!");
        }

        auto fromAcc = findById(fromAccountId);
        auto toAcc = findById(toAccountId);

        if (!fromAcc) {
            throw NotFoundException("Счет списания", fromAccountId);
        }
        if (!toAcc) {
            throw NotFoundException("Счет зачисления", toAccountId);
        }
        if (fromAcc->getCurrency() != toAcc->getCurrency()) {
            throw ValidationException("Межсчетный перевод возможен только между счетами в одной валюте (" +
                                      fromAcc->getCurrency() + " != " + toAcc->getCurrency() + ")!");
        }

        if (fromAcc->getBalance() < amount) {
            throw InsufficientFundsException(fromAcc->getBalance(), amount);
        }

        *fromAcc -= amount;
        *toAcc += amount;

        save();

        // Если к переводу оставили примечание — дописываем его в отдельный журнал transfers.txt
        if (!note.empty() && !accountStorage.getFilePath().empty()) {
            std::filesystem::path accPath(accountStorage.getFilePath());
            std::filesystem::path logPath = accPath.has_parent_path()
                ? (accPath.parent_path() / "transfers.txt")
                : std::filesystem::path("transfers.txt");
            if (logPath.has_parent_path()) {
                std::filesystem::create_directories(logPath.parent_path());
            }
            std::ofstream logFile(logPath, std::ios::app);
            if (!logFile.is_open()) {
                throw FileException(logPath.string(), "Не удалось открыть журнал переводов для записи!");
            }
            logFile << InputValidator::getCurrentDate() << "|"
                    << fromAccountId << "|"
                    << toAccountId << "|"
                    << std::fixed << std::setprecision(2) << amount << "|"
                    << fromAcc->getCurrency() << "|"
                    << note << "\n";
            logFile.flush();
            if (logFile.fail()) {
                throw FileException(logPath.string(), "Ошибка записи примечания перевода!");
            }
        }
        return true;
    }

    double AccountManager::getTotalBalanceByCurrency(int userId, const std::string& currency) const {
        double total = 0.0;
        auto accounts = getUserAccounts(userId);
        for (const auto& acc : accounts) {
            if (acc && acc->getCurrency() == currency) {
                total += acc->getBalance();
            }
        }
        return total;
    }

    // --- CategoryManager: категории операций ---

    CategoryManager::CategoryManager(const std::string& storagePath)
        : categoryStorage(storagePath) {
        load();
        initializeDefaultCategories();
    }

    void CategoryManager::load() {
        categoryStorage.loadFromFile();
    }

    void CategoryManager::save() {
        categoryStorage.saveToFile();
    }

    void CategoryManager::initializeDefaultCategories() {
        if (categoryStorage.empty()) {
            // Базовые категории расходов (ID 1..8)
            categoryStorage.add(std::make_shared<Category>(1, "Жилище и коммунальные услуги", "Расход", "[ЖКХ]", "Аренда, коммуналка, связь и интернет"));
            categoryStorage.add(std::make_shared<Category>(2, "Продукты питания", "Расход", "[Еда]", "Супермаркеты, бакалея, продукты домой"));
            categoryStorage.add(std::make_shared<Category>(3, "Транспорт и авто", "Расход", "[Авт]", "Общественный транспорт, такси, бензин"));
            categoryStorage.add(std::make_shared<Category>(4, "Здоровье и медицина", "Расход", "[Мед]", "Аптеки, врачи, анализы, фитнес"));
            categoryStorage.add(std::make_shared<Category>(5, "Одежда и обувь", "Расход", "[Од]", "Покупка одежды, обуви и аксессуаров"));
            categoryStorage.add(std::make_shared<Category>(6, "Образование и развитие", "Расход", "[Уч]", "Курсы, книги, учебные материалы"));
            categoryStorage.add(std::make_shared<Category>(7, "Развлечения и досуг", "Расход", "[Дос]", "Кино, рестораны, путешествия, хобби"));
            categoryStorage.add(std::make_shared<Category>(8, "Прочие расходы", "Расход", "[Пр-]", "Бытовые мелочи, подарки и прочие траты"));

            // Базовые категории доходов (ID 9..12)
            categoryStorage.add(std::make_shared<Category>(9, "Заработная плата", "Доход", "[ЗП]", "Основная ежемесячная зарплата"));
            categoryStorage.add(std::make_shared<Category>(10, "Премия и бонусы", "Доход", "[Прем]", "Квартальные и годовые премии"));
            categoryStorage.add(std::make_shared<Category>(11, "Инвестиционный доход", "Доход", "[Инв]", "Дивиденды, проценты по вкладам"));
            categoryStorage.add(std::make_shared<Category>(12, "Прочие доходы", "Доход", "[Пр+]", "Подработка, подарки, продажа вещей"));

            Record::updateNextId(12);
            save();
        }
    }

    std::shared_ptr<Category> CategoryManager::createCategory(
        const std::string& name, const std::string& type,
        const std::string& icon, const std::string& description) {

        if (name.empty()) {
            throw ValidationException("Название категории не может быть пустым!");
        }

        std::string normalizedType;
        if (type == "Income" || type == "Доход") {
            normalizedType = "Доход";
        } else if (type == "Expense" || type == "Расход") {
            normalizedType = "Расход";
        } else {
            throw ValidationException("Некорректный тип категории! Допустимые значения: Доход или Расход.");
        }

        if (findByName(name) != nullptr) {
            throw ValidationException("Категория с названием \"" + name + "\" уже существует!");
        }

        int newId = Record::generateId();
        auto cat = std::make_shared<Category>(newId, name, normalizedType, icon, description);
        categoryStorage.add(cat);
        save();
        return cat;
    }

    std::shared_ptr<Category> CategoryManager::findById(int categoryId) const {
        return categoryStorage.getById(categoryId);
    }

    std::shared_ptr<Category> CategoryManager::findByName(const std::string& name) const {
        auto matches = categoryStorage.filter([&name](const std::shared_ptr<Category>& c) {
            return c && c->getCategoryName() == name;
        });
        if (!matches.empty()) {
            return matches.front();
        }
        return nullptr;
    }

    const std::vector<std::shared_ptr<Category>>& CategoryManager::getAllCategories() const {
        return categoryStorage.getAll();
    }

    std::vector<std::shared_ptr<Category>> CategoryManager::getExpenseCategories() const {
        return categoryStorage.filter([](const std::shared_ptr<Category>& c) {
            return c && c->isExpense();
        });
    }

    std::vector<std::shared_ptr<Category>> CategoryManager::getIncomeCategories() const {
        return categoryStorage.filter([](const std::shared_ptr<Category>& c) {
            return c && c->isIncome();
        });
    }

    bool CategoryManager::isSystemCategory(int categoryId) const {
        return categoryId >= 1 && categoryId <= 12;
    }

    bool CategoryManager::deleteCategory(int categoryId) {
        if (isSystemCategory(categoryId)) {
            throw ValidationException("Нельзя удалить системную категорию!");
        }
        bool res = categoryStorage.remove(categoryId);
        if (res) {
            save();
        }
        return res;
    }

    bool CategoryManager::updateCategory(int categoryId, const std::string& newName,
                                         const std::string& newIcon, const std::string& newDesc) {
        auto cat = findById(categoryId);
        if (!cat) return false;

        if (!newName.empty()) cat->setCategoryName(newName);
        if (!newIcon.empty()) cat->setIcon(newIcon);
        if (!newDesc.empty()) cat->setDescription(newDesc);

        save();
        return true;
    }

    std::string CategoryManager::getCategoryName(int categoryId) const {
        auto cat = findById(categoryId);
        return cat ? cat->getCategoryName() : "Неизвестная категория";
    }

    // --- TransactionFactory: фабрика создания доходов и расходов ---

    std::shared_ptr<Income> TransactionFactory::createIncome(
        int userId, int accountId, int categoryId, double amount,
        const std::string& date, const std::string& source,
        const std::string& description) {
        return std::make_shared<Income>(
            Record::generateId(), userId, accountId, categoryId, amount, date, source, description
        );
    }

    std::shared_ptr<Expense> TransactionFactory::createExpense(
        int userId, int accountId, int categoryId, double amount,
        const std::string& date, const std::string& merchant,
        const std::string& paymentMethod, const std::string& description) {
        return std::make_shared<Expense>(
            Record::generateId(), userId, accountId, categoryId, amount, date, merchant, paymentMethod, description
        );
    }

    std::shared_ptr<Transaction> TransactionFactory::createFromType(
        const std::string& type, const std::string& serializedData) {
        std::stringstream ss(serializedData);
        try {
            if (type == "Доход" || type == "Income") {
                auto inc = std::make_shared<Income>();
                inc->deserialize(ss);
                return inc;
            } else if (type == "Расход" || type == "Expense") {
                auto exp = std::make_shared<Expense>();
                exp->deserialize(ss);
                return exp;
            }
        } catch (const std::exception&) {
            // Пропускаем поврежденную строку
        }
        return nullptr;
    }

    // --- TransactionManager: учет транзакций, балансы, фильтры и статистика ---

    TransactionManager::TransactionManager(const std::string& storagePath)
        : transactionStorage(storagePath) {
        load();
    }

    // Загружаем вручную (а не через DataStorage::loadFromFile), так как в одном файле лежат и Income, и Expense:
    // по первому полю до '|' определяем тип и создаем нужный класс через TransactionFactory.
    void TransactionManager::load() {
        std::string path = transactionStorage.getFilePath();
        if (path.empty()) return;

        std::ifstream inFile(path);
        if (!inFile.is_open()) return;

        transactionStorage.clear();
        std::string line;
        while (std::getline(inFile, line)) {
            if (line.empty()) continue;
            size_t delim = line.find('|');
            if (delim == std::string::npos) continue;

            std::string type = line.substr(0, delim);
            std::string data = line.substr(delim + 1);

            auto tx = TransactionFactory::createFromType(type, data);
            if (tx && tx->getId() > 0) {
                transactionStorage.add(tx);
            }
        }
        inFile.close();
    }

    void TransactionManager::save() {
        std::string path = transactionStorage.getFilePath();
        if (path.empty()) return;

        std::filesystem::path p(path);
        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path());
        }

        std::ofstream outFile(path);
        if (!outFile.is_open()) {
            throw FileException(path, "Не удалось открыть файл транзакций для записи!");
        }

        for (const auto& tx : transactionStorage.getAll()) {
            if (tx) {
                outFile << tx->getType() << "|";
                tx->serialize(outFile);
            }
        }
        outFile.flush();
        if (outFile.fail()) {
            throw FileException(path, "Ошибка записи транзакций в файл!");
        }
        outFile.close();
    }

    void TransactionManager::addTransaction(std::shared_ptr<Income> income, std::shared_ptr<Account> account) {
        if (!income) throw ValidationException("Не задан доход!");
        if (!account) throw ValidationException("Целевой счет для начисления дохода не найден!");
        if (!isPositiveAmount(income->getAmount())) {
            throw ValidationException("Сумма дохода должна быть строго положительной!");
        }
        if (!InputValidator::isValidDate(income->getDate())) {
            throw ValidationException("Некорректная дата дохода! Формат: ДД.ММ.ГГГГ");
        }

        income->apply(account);

        transactionStorage.add(income);
        save();
    }

    void TransactionManager::addTransaction(std::shared_ptr<Expense> expense, std::shared_ptr<Account> account) {
        if (!expense) throw ValidationException("Не задан расход!");
        if (!account) throw ValidationException("Счет для списания расхода не найден!");
        if (!isPositiveAmount(expense->getAmount())) {
            throw ValidationException("Сумма расхода должна быть строго положительной!");
        }
        if (!InputValidator::isValidDate(expense->getDate())) {
            throw ValidationException("Некорректная дата расхода! Формат: ДД.ММ.ГГГГ");
        }

        if (account->getBalance() < expense->getAmount()) {
            throw InsufficientFundsException(account->getBalance(), expense->getAmount());
        }

        expense->apply(account);

        transactionStorage.add(expense);
        save();
    }

    void TransactionManager::addTransaction(std::shared_ptr<Transaction> tx, std::shared_ptr<Account> account) {
        if (!tx) throw ValidationException("Транзакция не инициализирована!");
        if (!account) throw ValidationException("Целевой счет для проведения транзакции не найден!");
        if (!isPositiveAmount(tx->getAmount())) {
            throw ValidationException("Сумма транзакции должна быть строго положительной!");
        }
        if (!InputValidator::isValidDate(tx->getDate())) {
            throw ValidationException("Некорректная дата операции! Формат: ДД.ММ.ГГГГ");
        }

        // Полиморфный вызов виртуального метода apply():
        // Для Income баланс счета будет увеличен (*account += amount),
        // Для Expense баланс счета будет уменьшен (*account -= amount)
        tx->apply(account);

        transactionStorage.add(tx);
        save();
    }

    std::shared_ptr<Transaction> TransactionManager::find(int transactionId) const {
        return transactionStorage.getById(transactionId);
    }

    std::vector<std::shared_ptr<Transaction>> TransactionManager::find(const std::string& description) const {
        return transactionStorage.filter([&description](const std::shared_ptr<Transaction>& tx) {
            return tx && tx->getDescription().find(description) != std::string::npos;
        });
    }

    bool TransactionManager::removeTransaction(int transactionId, std::shared_ptr<Account> account) {
        auto tx = find(transactionId);
        if (!tx) return false;

        if (account) {
            tx->rollback(account);
        }

        bool res = transactionStorage.remove(transactionId);
        if (res) {
            save();
        }
        return res;
    }

    bool TransactionManager::hasAccountTransactions(int accountId) const {
        for (const auto& tx : transactionStorage.getAll()) {
            if (tx && tx->getAccountId() == accountId) {
                return true;
            }
        }
        return false;
    }

    void TransactionManager::deleteAccountTransactions(int accountId) {
        std::vector<int> idsToDelete;
        for (const auto& tx : transactionStorage.getAll()) {
            if (tx && tx->getAccountId() == accountId) {
                idsToDelete.push_back(tx->getId());
            }
        }
        bool changed = false;
        for (int txId : idsToDelete) {
            if (transactionStorage.remove(txId)) {
                changed = true;
            }
        }
        if (changed) {
            save();
        }
    }

    void TransactionManager::deleteUserTransactions(int userId) {
        auto userTxs = getUserTransactions(userId);
        bool changed = false;
        for (const auto& tx : userTxs) {
            if (tx && transactionStorage.remove(tx->getId())) {
                changed = true;
            }
        }
        if (changed) {
            save();
        }
    }

    bool TransactionManager::updateIncome(
        int transactionId, double newAmount, const std::string& newDate,
        int newCatId, const std::string& newSource, const std::string& newDesc,
        std::shared_ptr<Account> account) {

        auto tx = find(transactionId);
        auto inc = std::dynamic_pointer_cast<Income>(tx);
        if (!inc) return false;

        if (!isPositiveAmount(newAmount)) {
            throw ValidationException("Сумма дохода должна быть строго положительной!");
        }
        if (!InputValidator::isValidDate(newDate)) {
            throw ValidationException("Некорректная дата дохода! Формат: ДД.ММ.ГГГГ");
        }

        // Считаем разницу (дельту) между новой и старой суммой и аккуратно корректируем баланс счета
        if (account) {
            double delta = newAmount - inc->getAmount();
            if (delta > 0.0) {
                *account += delta;
            } else if (delta < 0.0) {
                double needDeduct = -delta;
                if (account->getBalance() < needDeduct) {
                    throw InsufficientFundsException(account->getBalance(), needDeduct);
                }
                *account -= needDeduct;
            }
        }
        inc->setAmount(newAmount);

        inc->setDate(newDate);
        inc->setCategoryId(newCatId);
        if (!newSource.empty()) inc->setSource(newSource);
        if (!newDesc.empty()) inc->setDescription(newDesc);

        save();
        return true;
    }

    bool TransactionManager::updateExpense(
        int transactionId, double newAmount, const std::string& newDate,
        int newCatId, const std::string& newMerchant, const std::string& newPayMethod,
        const std::string& newDesc, std::shared_ptr<Account> account) {

        auto tx = find(transactionId);
        auto exp = std::dynamic_pointer_cast<Expense>(tx);
        if (!exp) return false;

        if (!isPositiveAmount(newAmount)) {
            throw ValidationException("Сумма расхода должна быть строго положительной!");
        }
        if (!InputValidator::isValidDate(newDate)) {
            throw ValidationException("Некорректная дата расхода! Формат: ДД.ММ.ГГГГ");
        }

        // При изменении расхода откатываем старую сумму на счет, а потом заново списываем новую
        if (account) {
            double restoredBalance = account->getBalance() + exp->getAmount();
            if (restoredBalance < newAmount) {
                throw InsufficientFundsException(restoredBalance, newAmount);
            }
            exp->rollback(account);
            exp->setAmount(newAmount);
            exp->apply(account);
        } else {
            exp->setAmount(newAmount);
        }

        exp->setDate(newDate);
        exp->setCategoryId(newCatId);
        if (!newMerchant.empty()) exp->setMerchant(newMerchant);
        if (!newPayMethod.empty()) exp->setPaymentMethod(newPayMethod);
        if (!newDesc.empty()) exp->setDescription(newDesc);

        save();
        return true;
    }

    const std::vector<std::shared_ptr<Transaction>>& TransactionManager::getAllTransactions() const {
        return transactionStorage.getAll();
    }

    std::vector<std::shared_ptr<Transaction>> TransactionManager::getUserTransactions(int userId) const {
        return transactionStorage.filter([userId](const std::shared_ptr<Transaction>& tx) {
            return tx && tx->getUserId() == userId;
        });
    }

    std::vector<std::shared_ptr<Transaction>> TransactionManager::filterByDateRange(
        int userId, const std::string& startDate, const std::string& endDate) const {
        return transactionStorage.filter([userId, &startDate, &endDate](const std::shared_ptr<Transaction>& tx) {
            if (!tx || tx->getUserId() != userId) return false;
            return InputValidator::isDateLessOrEqual(startDate, tx->getDate()) &&
                   InputValidator::isDateLessOrEqual(tx->getDate(), endDate);
        });
    }

    std::vector<std::shared_ptr<Transaction>> TransactionManager::filterByCategory(
        int userId, int categoryId) const {
        return transactionStorage.filter([userId, categoryId](const std::shared_ptr<Transaction>& tx) {
            return tx && tx->getUserId() == userId && tx->getCategoryId() == categoryId;
        });
    }

    std::vector<std::shared_ptr<Transaction>> TransactionManager::filterByAmountRange(
        int userId, double minAmount, double maxAmount) const {
        return transactionStorage.filter([userId, minAmount, maxAmount](const std::shared_ptr<Transaction>& tx) {
            return tx && tx->getUserId() == userId &&
                   tx->getAmount() >= minAmount && tx->getAmount() <= maxAmount;
        });
    }

    void TransactionManager::sortByDate(bool ascending) {
        transactionStorage.sort([ascending](const std::shared_ptr<Transaction>& a, const std::shared_ptr<Transaction>& b) {
            return ascending ? InputValidator::isDateLess(a->getDate(), b->getDate())
                             : InputValidator::isDateLess(b->getDate(), a->getDate());
        });
    }

    void TransactionManager::sortByAmount(bool ascending) {
        transactionStorage.sort([ascending](const std::shared_ptr<Transaction>& a, const std::shared_ptr<Transaction>& b) {
            return ascending ? (a->getAmount() < b->getAmount()) : (a->getAmount() > b->getAmount());
        });
    }

    // Общий фильтр для всех подсчетов сумм (по пользователю, категории, типу, периоду и валюте счета)
    static bool matchesTransactionQuery(
        const std::shared_ptr<Transaction>& tx, int userId, int categoryId,
        bool wantIncome, const std::string& startDate, const std::string& endDate,
        const AccountManager* accMgr, const std::string& currencyFilter) {

        if (!tx || tx->getUserId() != userId) return false;
        if (wantIncome ? !tx->isIncome() : !tx->isExpense()) return false;
        if (categoryId > 0 && tx->getCategoryId() != categoryId) return false;
        if (!startDate.empty() && !InputValidator::isDateLessOrEqual(startDate, tx->getDate())) return false;
        if (!endDate.empty() && !InputValidator::isDateLessOrEqual(tx->getDate(), endDate)) return false;

        if (accMgr != nullptr && !currencyFilter.empty()) {
            auto acc = accMgr->findById(tx->getAccountId());
            std::string txCurr = acc ? acc->getCurrency() : "BYN";
            if (txCurr != currencyFilter) return false;
        }
        return true;
    }

    double TransactionManager::getCategoryExpenseSum(
        int userId, int categoryId, const std::string& startDate, const std::string& endDate) const {
        double sum = 0.0;
        for (const auto& tx : transactionStorage.getAll()) {
            if (matchesTransactionQuery(tx, userId, categoryId, false, startDate, endDate, nullptr, "")) {
                sum += tx->getAmount();
            }
        }
        return sum;
    }

    double TransactionManager::getCategoryExpenseSum(
        int userId, int categoryId, const std::string& startDate, const std::string& endDate,
        const AccountManager& accMgr, const std::string& currency) const {
        double sum = 0.0;
        for (const auto& tx : transactionStorage.getAll()) {
            if (matchesTransactionQuery(tx, userId, categoryId, false, startDate, endDate, &accMgr, currency)) {
                sum += tx->getAmount();
            }
        }
        return sum;
    }

    double TransactionManager::getTotalIncome(int userId, const std::string& startDate, const std::string& endDate) const {
        double sum = 0.0;
        for (const auto& tx : transactionStorage.getAll()) {
            if (matchesTransactionQuery(tx, userId, 0, true, startDate, endDate, nullptr, "")) {
                sum += tx->getAmount();
            }
        }
        return sum;
    }

    double TransactionManager::getTotalIncome(
        int userId, const std::string& startDate, const std::string& endDate,
        const AccountManager& accMgr, const std::string& currency) const {
        double sum = 0.0;
        for (const auto& tx : transactionStorage.getAll()) {
            if (matchesTransactionQuery(tx, userId, 0, true, startDate, endDate, &accMgr, currency)) {
                sum += tx->getAmount();
            }
        }
        return sum;
    }

    double TransactionManager::getTotalExpense(int userId, const std::string& startDate, const std::string& endDate) const {
        double sum = 0.0;
        for (const auto& tx : transactionStorage.getAll()) {
            if (matchesTransactionQuery(tx, userId, 0, false, startDate, endDate, nullptr, "")) {
                sum += tx->getAmount();
            }
        }
        return sum;
    }

    double TransactionManager::getTotalExpense(
        int userId, const std::string& startDate, const std::string& endDate,
        const AccountManager& accMgr, const std::string& currency) const {
        double sum = 0.0;
        for (const auto& tx : transactionStorage.getAll()) {
            if (matchesTransactionQuery(tx, userId, 0, false, startDate, endDate, &accMgr, currency)) {
                sum += tx->getAmount();
            }
        }
        return sum;
    }

    std::vector<std::string> TransactionManager::getUsedCurrencies(
        int userId, const std::string& startDate, const std::string& endDate,
        const AccountManager& accMgr) const {
        std::vector<std::string> currencies;
        for (const auto& tx : transactionStorage.getAll()) {
            if (!tx || tx->getUserId() != userId) continue;
            if (!startDate.empty() && !InputValidator::isDateLessOrEqual(startDate, tx->getDate())) continue;
            if (!endDate.empty() && !InputValidator::isDateLessOrEqual(tx->getDate(), endDate)) continue;
            auto acc = accMgr.findById(tx->getAccountId());
            std::string curr = acc ? acc->getCurrency() : "BYN";
            if (std::find(currencies.begin(), currencies.end(), curr) == currencies.end()) {
                currencies.push_back(curr);
            }
        }
        return currencies;
    }

    // --- BudgetManager: бюджеты и лимиты по категориям ---

    BudgetManager::BudgetManager(const std::string& budgetPath, const std::string& limitPath)
        : budgetStorage(budgetPath), limitStorage(limitPath) {
        load();
    }

    void BudgetManager::load() {
        budgetStorage.loadFromFile();
        limitStorage.loadFromFile();
    }

    void BudgetManager::save() {
        budgetStorage.saveToFile();
        limitStorage.saveToFile();
    }

    std::shared_ptr<Budget> BudgetManager::createBudget(
        int userId, const std::string& startDate, const std::string& endDate,
        double plannedIncome, double plannedBudget,
        const std::string& status, const std::string& notes) {

        if (!InputValidator::isValidDate(startDate) || !InputValidator::isValidDate(endDate)) {
            throw ValidationException("Некорректный формат дат бюджета! Требуется ДД.ММ.ГГГГ");
        }
        if (!InputValidator::isDateLessOrEqual(startDate, endDate)) {
            throw ValidationException("Дата начала бюджета не может быть позже даты окончания!");
        }
        if (!isNonNegative(plannedIncome) || !isNonNegative(plannedBudget)) {
            throw ValidationException("Плановые суммы бюджета не могут быть отрицательными!");
        }

        // Если новый бюджет активный, переводим остальные бюджеты пользователя в статус Завершенный
        if (status == "Активный") {
            auto userBudgets = getUserBudgets(userId);
            for (auto& b : userBudgets) {
                if (b->isActive()) {
                    b->setStatus("Завершенный");
                }
            }
        }

        int newId = Record::generateId();
        auto budget = std::make_shared<Budget>(
            newId, userId, startDate, endDate, plannedIncome, plannedBudget, status, notes
        );

        budgetStorage.add(budget);
        save();
        return budget;
    }

    std::shared_ptr<Budget> BudgetManager::findBudgetById(int budgetId) const {
        return budgetStorage.getById(budgetId);
    }

    std::shared_ptr<Budget> BudgetManager::getActiveBudget(int userId) const {
        auto list = budgetStorage.filter([userId](const std::shared_ptr<Budget>& b) {
            return b && b->getUserId() == userId && b->isActive();
        });
        if (!list.empty()) {
            return list.front();
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Budget>> BudgetManager::getUserBudgets(int userId) const {
        return budgetStorage.filter([userId](const std::shared_ptr<Budget>& b) {
            return b && b->getUserId() == userId;
        });
    }

    std::shared_ptr<Limit> BudgetManager::setCategoryLimit(
        int budgetId, int categoryId, double limitAmount, const std::string& notes) {

        if (!isPositiveAmount(limitAmount)) {
            throw ValidationException("Лимит расходов по категории должен быть положительным числом!");
        }

        auto budget = findBudgetById(budgetId);
        if (!budget) {
            throw NotFoundException("Бюджет", budgetId);
        }

        // Проверяем, существует ли уже лимит для этой пары
        auto existing = findLimit(budgetId, categoryId);
        if (existing) {
            existing->setLimitAmount(limitAmount);
            existing->setNotes(notes);
            save();
            return existing;
        }

        int newId = Record::generateId();
        auto lim = std::make_shared<Limit>(newId, budgetId, categoryId, limitAmount, notes);
        limitStorage.add(lim);
        save();
        return lim;
    }

    std::shared_ptr<Limit> BudgetManager::findLimit(int budgetId, int categoryId) const {
        auto list = limitStorage.filter([budgetId, categoryId](const std::shared_ptr<Limit>& l) {
            return l && l->getBudgetId() == budgetId && l->getCategoryId() == categoryId;
        });
        if (!list.empty()) {
            return list.front();
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Limit>> BudgetManager::getBudgetLimits(int budgetId) const {
        return limitStorage.filter([budgetId](const std::shared_ptr<Limit>& l) {
            return l && l->getBudgetId() == budgetId;
        });
    }

    // Проверка лимита: если сумма переваливает за порог, формируем LimitExceededException и вытаскиваем из него текст предупреждения
    bool BudgetManager::checkLimit(int userId, int categoryId, double expenseAmount,
                                  double currentCategorySpent, std::string& outWarning,
                                  const std::string& categoryName) const {
        outWarning = "";
        auto activeBudget = getActiveBudget(userId);
        if (!activeBudget) {
            return true;
        }

        auto lim = findLimit(activeBudget->getBudgetId(), categoryId);
        if (!lim) {
            return true;
        }

        double totalProjected = currentCategorySpent + expenseAmount;
        if (totalProjected > lim->getLimitAmount()) {
            try {
                std::string catLabel = categoryName.empty() ? ("ID=" + std::to_string(categoryId)) : categoryName;
                throw LimitExceededException(catLabel, currentCategorySpent, lim->getLimitAmount(), expenseAmount);
            } catch (const LimitExceededException& limEx) {
                outWarning = limEx.what();
            }
            return false;
        }

        return true;
    }

    bool BudgetManager::deleteBudget(int budgetId) {
        // Удаляем связанные лимиты
        auto limits = getBudgetLimits(budgetId);
        for (const auto& l : limits) {
            limitStorage.remove(l->getLimitId());
        }
        bool res = budgetStorage.remove(budgetId);
        if (res) {
            save();
        }
        return res;
    }

    void BudgetManager::deleteUserBudgets(int userId) {
        auto budgets = getUserBudgets(userId);
        bool changed = false;
        for (const auto& b : budgets) {
            if (b) {
                auto limits = getBudgetLimits(b->getBudgetId());
                for (const auto& l : limits) {
                    limitStorage.remove(l->getLimitId());
                }
                if (budgetStorage.remove(b->getBudgetId())) {
                    changed = true;
                }
            }
        }
        if (changed) {
            save();
        }
    }

    // --- ReportManager: формирование и экспорт отчетов ---

    ReportManager::ReportManager(const std::string& storagePath)
        : reportStorage(storagePath) {
        load();
    }

    void ReportManager::load() {
        reportStorage.loadFromFile();
    }

    void ReportManager::save() {
        reportStorage.saveToFile();
    }

    // Формирует секцию сводного отчета для одной валюты (сравнение с лимитами работает только для BYN)
    static void appendSummaryCurrencyBlock(
        std::ostringstream& oss, int userId, int budgetId,
        const std::string& startDate, const std::string& endDate,
        const std::string& currency,
        const TransactionManager& txMgr, const CategoryManager& catMgr,
        const BudgetManager& budgetMgr, const AccountManager* accMgr) {

        double totalInc = accMgr
            ? txMgr.getTotalIncome(userId, startDate, endDate, *accMgr, currency)
            : txMgr.getTotalIncome(userId, startDate, endDate);
        double totalExp = accMgr
            ? txMgr.getTotalExpense(userId, startDate, endDate, *accMgr, currency)
            : txMgr.getTotalExpense(userId, startDate, endDate);
        double netFlow = totalInc - totalExp;

        oss << "  Валюта контура:           " << currency << "\n"
            << "  Общие доходы:             " << std::fixed << std::setprecision(2) << totalInc << " " << currency << "\n"
            << "  Общие расходы:            " << totalExp << " " << currency << "\n"
            << "  Чистый денежный поток:    " << (netFlow >= 0 ? "+" : "") << netFlow << " " << currency << "\n"
            << "  Финансовое сальдо:        " << (netFlow >= 0 ? "ПРОФИЦИТ" : "ДЕФИЦИТ") << "\n"
            << "----------------------------------------------------------------------\n"
            << "                      СТРУКТУРА РАСХОДОВ ПО КАТЕГОРИЯМ (" << currency << ")\n";

        ConsoleTable expTable({ "Категория", "Сумма (" + currency + ")", "Доля (%)", "Лимит (" + currency + ")", "Исполнение (%)" });

        int effectiveBudgetId = (currency == "BYN") ? budgetId : 0;
        auto expCategories = catMgr.getExpenseCategories();
        for (const auto& cat : expCategories) {
            double catSpent = accMgr
                ? txMgr.getCategoryExpenseSum(userId, cat->getCategoryId(), startDate, endDate, *accMgr, currency)
                : txMgr.getCategoryExpenseSum(userId, cat->getCategoryId(), startDate, endDate);
            if (catSpent > 0.0 || effectiveBudgetId > 0) {
                double pct = (totalExp > 0.0) ? (catSpent / totalExp * 100.0) : 0.0;
                std::string limitStr = "-";
                std::string execStr = "-";

                if (effectiveBudgetId > 0) {
                    auto lim = budgetMgr.findLimit(effectiveBudgetId, cat->getCategoryId());
                    if (lim) {
                        std::ostringstream lss, ess;
                        lss << std::fixed << std::setprecision(2) << lim->getLimitAmount();
                        limitStr = lss.str();

                        double execPct = (catSpent / lim->getLimitAmount()) * 100.0;
                        ess << std::fixed << std::setprecision(1) << execPct << "%";
                        if (execPct > 100.0) {
                            ess << " (!)";
                        }
                        execStr = ess.str();
                    }
                }

                std::ostringstream sAmt, sPct;
                sAmt << std::fixed << std::setprecision(2) << catSpent;
                sPct << std::fixed << std::setprecision(1) << pct << "%";

                expTable.addRow({ cat->getCategoryName(), sAmt.str(), sPct.str(), limitStr, execStr });
            }
        }

        std::ostringstream tblStream;
        expTable.print(tblStream);
        oss << tblStream.str();
        oss << "======================================================================\n";
    }

    static void appendStructureCurrencyBlock(
        std::ostringstream& oss, int userId,
        const std::string& startDate, const std::string& endDate,
        const std::string& currency,
        const TransactionManager& txMgr, const CategoryManager& catMgr,
        const AccountManager* accMgr) {

        double totalExp = accMgr
            ? txMgr.getTotalExpense(userId, startDate, endDate, *accMgr, currency)
            : txMgr.getTotalExpense(userId, startDate, endDate);

        oss << " Валюта: " << currency << "\n"
            << " Общая сумма расходов: " << std::fixed << std::setprecision(2) << totalExp << " " << currency << "\n"
            << "----------------------------------------------------------------------\n";

        ConsoleTable tbl({ "Иконка", "Категория", "Сумма трат (" + currency + ")", "Удельный вес (%)" });

        for (const auto& cat : catMgr.getExpenseCategories()) {
            double catSpent = accMgr
                ? txMgr.getCategoryExpenseSum(userId, cat->getCategoryId(), startDate, endDate, *accMgr, currency)
                : txMgr.getCategoryExpenseSum(userId, cat->getCategoryId(), startDate, endDate);
            if (catSpent > 0.0) {
                double pct = (totalExp > 0.0) ? (catSpent / totalExp * 100.0) : 0.0;
                std::ostringstream sAmt, sPct;
                sAmt << std::fixed << std::setprecision(2) << catSpent;
                sPct << std::fixed << std::setprecision(1) << pct << "%";

                tbl.addRow({ cat->getIcon(), cat->getCategoryName(), sAmt.str(), sPct.str() });
            }
        }

        std::ostringstream tblOss;
        tbl.print(tblOss);
        oss << tblOss.str();
        oss << "======================================================================\n";
    }

    std::shared_ptr<Report> ReportManager::generateSummaryReport(
        int userId, int budgetId,
        const std::string& startDate, const std::string& endDate,
        const TransactionManager& txMgr,
        const CategoryManager& catMgr,
        const BudgetManager& budgetMgr,
        const AccountManager* accMgr) {

        if (!startDate.empty() && !endDate.empty() && !InputValidator::isDateLessOrEqual(startDate, endDate)) {
            throw ValidationException("Дата начала периода не может быть позже даты окончания.");
        }

        std::vector<std::string> currencies = accMgr
            ? txMgr.getUsedCurrencies(userId, startDate, endDate, *accMgr)
            : std::vector<std::string>{ "BYN" };
        if (currencies.empty()) {
            currencies.push_back("BYN");
        }

        std::ostringstream oss;
        oss << "\n======================================================================\n"
            << "                СВОДНЫЙ ФИНАНСОВЫЙ АНАЛИТИЧЕСКИЙ ОТЧЕТ\n"
            << "======================================================================\n"
            << " Период анализа: " << startDate << " - " << endDate << "\n"
            << " Дата формирования: " << InputValidator::getCurrentDate() << "\n"
            << "----------------------------------------------------------------------\n";

        for (const auto& curr : currencies) {
            appendSummaryCurrencyBlock(oss, userId, budgetId, startDate, endDate, curr, txMgr, catMgr, budgetMgr, accMgr);
        }

        int newId = Record::generateId();
        std::string genDate = InputValidator::getCurrentDate();
        std::string period = startDate + " - " + endDate;

        auto rep = std::make_shared<Report>(
            newId, userId, budgetId, "сводный баланс", genDate, period, oss.str()
        );

        reportStorage.add(rep);
        save();
        return rep;
    }

    std::shared_ptr<Report> ReportManager::generateExpenseStructureReport(
        int userId, const std::string& startDate, const std::string& endDate,
        const TransactionManager& txMgr, const CategoryManager& catMgr,
        const AccountManager* accMgr) {

        if (!startDate.empty() && !endDate.empty() && !InputValidator::isDateLessOrEqual(startDate, endDate)) {
            throw ValidationException("Дата начала периода не может быть позже даты окончания.");
        }

        std::vector<std::string> currencies = accMgr
            ? txMgr.getUsedCurrencies(userId, startDate, endDate, *accMgr)
            : std::vector<std::string>{ "BYN" };
        if (currencies.empty()) {
            currencies.push_back("BYN");
        }

        std::ostringstream oss;
        oss << "\n======================================================================\n"
            << "                   ОТЧЕТ ПО СТРУКТУРЕ РАСХОДОВ\n"
            << "======================================================================\n"
            << " Анализируемый период: " << startDate << " - " << endDate << "\n"
            << "----------------------------------------------------------------------\n";

        for (const auto& curr : currencies) {
            appendStructureCurrencyBlock(oss, userId, startDate, endDate, curr, txMgr, catMgr, accMgr);
        }

        int newId = Record::generateId();
        std::string genDate = InputValidator::getCurrentDate();
        std::string period = startDate + " - " + endDate;

        auto rep = std::make_shared<Report>(
            newId, userId, 0, "структура расходов", genDate, period, oss.str()
        );

        reportStorage.add(rep);
        save();
        return rep;
    }

    std::vector<std::shared_ptr<Report>> ReportManager::getUserReports(int userId) const {
        return reportStorage.filter([userId](const std::shared_ptr<Report>& r) {
            return r && r->getUserId() == userId;
        });
    }

    std::shared_ptr<Report> ReportManager::findById(int reportId) const {
        return reportStorage.getById(reportId);
    }

    bool ReportManager::exportReportToFile(int reportId, const std::string& exportPath) const {
        auto rep = findById(reportId);
        if (!rep) {
            throw NotFoundException("Отчет", reportId);
        }

        std::ofstream out(exportPath);
        if (!out.is_open()) {
            throw FileException(exportPath, "Не удалось сохранить файл отчета!");
        }

        out << rep->getReportData();
        out.flush();
        if (out.fail()) {
            throw FileException(exportPath, "Ошибка при записи файла отчета!");
        }
        out.close();
        return true;
    }

    void ReportManager::deleteUserReports(int userId) {
        auto reps = getUserReports(userId);
        bool changed = false;
        for (const auto& r : reps) {
            if (r && reportStorage.remove(r->getReportId())) {
                changed = true;
            }
        }
        if (changed) {
            save();
        }
    }

}
