#include "Models.h"
#include "Common.h"
#include <cstring>
#include <iomanip>
#include <sstream>
#include <utility>

namespace ZenMoneyApp {

    // Внутренние хелперы только для этого файла (форматирование сумм и приведение ролей/типов к единому виду)
    static std::string formatAmount(double val) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << val;
        return oss.str();
    }

    static void trimTrailingCR(std::string& s) {
        if (!s.empty() && s.back() == '\r') {
            s.pop_back();
        }
    }

    static std::string normalizeUserRole(const std::string& r) {
        if (r == "Admin" || r == "Администратор") return "Администратор";
        if (r == "User" || r == "Пользователь") return "Пользователь";
        return r;
    }

    static std::string normalizeCategoryType(const std::string& t) {
        if (t == "Income" || t == "Доход") return "Доход";
        if (t == "Expense" || t == "Расход") return "Расход";
        return t;
    }

    // --- Базовый абстрактный класс Record ---

    int Record::nextId = 1;
    int Record::totalRecordsCreated = 0;

    Record::Record() : id(0) {
        totalRecordsCreated++;
    }

    Record::Record(int recordId) : id(recordId) {
        if (recordId >= nextId) {
            nextId = recordId + 1;
        }
        totalRecordsCreated++;
    }

    Record::~Record() = default;

    int Record::generateId() {
        return nextId++;
    }

    void Record::updateNextId(int loadedId) {
        if (loadedId >= nextId) {
            nextId = loadedId + 1;
        }
    }

    int Record::getTotalRecordsCreated() noexcept {
        return totalRecordsCreated;
    }

    bool Record::operator==(const Record& other) const noexcept {
        return this->id == other.id;
    }

    bool Record::operator<(const Record& other) const {
        return this->id < other.id;
    }

    // Дружественные операторы << и >> работают полиморфно: вызывают нужные serialize/deserialize
    std::ostream& operator<<(std::ostream& os, const Record& record) {
        record.serialize(os);
        return os;
    }

    std::istream& operator>>(std::istream& is, Record& record) {
        record.deserialize(is);
        return is;
    }

    // --- Класс User (с ручным выделением памяти для char* notes и правилом пяти) ---

    User::User()
        : Record(), login(""), passwordHash(""), fullName(""), phone(""), role("Пользователь"), notes(nullptr) {
        setNotes("");
    }

    User::User(int userId, const std::string& userLogin, const std::string& pwdHash,
               const std::string& name, const std::string& userPhone,
               const std::string& userRole, const std::string& userNotes)
        : Record(userId), login(userLogin), passwordHash(pwdHash), fullName(name),
          phone(userPhone), role(normalizeUserRole(userRole)), notes(nullptr) {
        setNotes(userNotes);
    }

    // При копировании выделяем отдельный буфер, чтобы два объекта не указывали на один кусок памяти
    User::User(const User& other)
        : Record(other.id), login(other.login), passwordHash(other.passwordHash),
          fullName(other.fullName), phone(other.phone), role(other.role), notes(nullptr) {
        setNotes(other.getNotes());
    }

    User& User::operator=(const User& other) {
        if (this != &other) {
            id = other.id;
            login = other.login;
            passwordHash = other.passwordHash;
            fullName = other.fullName;
            phone = other.phone;
            role = other.role;
            setNotes(other.getNotes());
        }
        return *this;
    }

    // При перемещении просто забираем указатель себе и зануляем его у временного объекта
    User::User(User&& other) noexcept
        : Record(other.id), login(std::move(other.login)), passwordHash(std::move(other.passwordHash)),
          fullName(std::move(other.fullName)), phone(std::move(other.phone)), role(std::move(other.role)),
          notes(other.notes) {
        other.notes = nullptr;
    }

    User& User::operator=(User&& other) noexcept {
        if (this != &other) {
            delete[] notes;
            id = other.id;
            login = std::move(other.login);
            passwordHash = std::move(other.passwordHash);
            fullName = std::move(other.fullName);
            phone = std::move(other.phone);
            role = std::move(other.role);
            notes = other.notes;
            other.notes = nullptr;
        }
        return *this;
    }

    User::~User() {
        delete[] notes;
        notes = nullptr;
    }

    void User::setRole(const std::string& newRole) {
        role = normalizeUserRole(newRole);
    }

    std::string User::getNotes() const {
        return notes ? std::string(notes) : std::string("");
    }

    // Выделяем новый буфер с запасом под '\0' до удаления старого (безопасно даже при передаче своих же данных)
    void User::setNotes(const std::string& newNotes) {
        size_t len = newNotes.length();
        char* newBuf = new char[len + 1];
        std::memcpy(newBuf, newNotes.c_str(), len + 1);
        delete[] notes;
        notes = newBuf;
    }

    void User::serialize(std::ostream& os) const {
        os << id << "|"
           << login << "|"
           << passwordHash << "|"
           << fullName << "|"
           << phone << "|"
           << role << "|"
           << getNotes() << "\n";
    }

    void User::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, userNotes;

        std::getline(ss, idStr, '|');
        std::getline(ss, login, '|');
        std::getline(ss, passwordHash, '|');
        std::getline(ss, fullName, '|');
        std::getline(ss, phone, '|');
        std::getline(ss, role, '|');
        std::getline(ss, userNotes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        role = normalizeUserRole(role);
        setNotes(userNotes);
    }

    // --- Класс Account (счета пользователя и перегрузка операторов баланса) ---

    Account::Account()
        : Record(), userId(0), accountName(""), accountType("Наличные"),
          balance(0.0), currency("BYN"), createdDate(""), notes("") {}

    Account::Account(int accId, int uId, const std::string& name, const std::string& type,
                     double initBalance, const std::string& curr, const std::string& date,
                     const std::string& accNotes)
        : Record(accId), userId(uId), accountName(name), accountType(type),
          balance(initBalance), currency(curr), createdDate(date), notes(accNotes) {}

    Account Account::operator+(double amount) const {
        if (!isNonNegative(amount)) {
            throw ValidationException("Сумма пополнения не может быть отрицательной!");
        }
        Account result = *this;
        result.balance += amount;
        return result;
    }

    Account Account::operator-(double amount) const {
        if (!isNonNegative(amount)) {
            throw ValidationException("Сумма списания не может быть отрицательной!");
        }
        if (amount > balance) {
            throw InsufficientFundsException(balance, amount);
        }
        Account result = *this;
        result.balance -= amount;
        return result;
    }

    Account& Account::operator+=(double amount) {
        if (!isNonNegative(amount)) {
            throw ValidationException("Сумма пополнения не может быть отрицательной!");
        }
        this->balance += amount;
        return *this;
    }

    Account& Account::operator-=(double amount) {
        if (!isNonNegative(amount)) {
            throw ValidationException("Сумма списания не может быть отрицательной!");
        }
        if (amount > this->balance) {
            throw InsufficientFundsException(this->balance, amount);
        }
        this->balance -= amount;
        return *this;
    }

    void Account::deposit(double amount) {
        *this += amount;
    }

    void Account::withdraw(double amount) {
        *this -= amount;
    }

    void Account::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << accountName << "|"
           << accountType << "|"
           << formatAmount(balance) << "|"
           << currency << "|"
           << createdDate << "|"
           << notes << "\n";
    }

    void Account::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, balStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, accountName, '|');
        std::getline(ss, accountType, '|');
        std::getline(ss, balStr, '|');
        std::getline(ss, currency, '|');
        std::getline(ss, createdDate, '|');
        std::getline(ss, notes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) {
            userId = std::stoi(uIdStr);
        }
        if (!balStr.empty()) {
            balance = std::stod(balStr);
        }
    }

    // --- Класс Category (справочник категорий доходов и расходов) ---

    Category::Category()
        : Record(), categoryName(""), type("Расход"), icon("[Кат]"), description("") {}

    Category::Category(int catId, const std::string& name, const std::string& catType,
                       const std::string& catIcon, const std::string& desc)
        : Record(catId), categoryName(name), type(normalizeCategoryType(catType)), icon(catIcon), description(desc) {}

    void Category::setType(const std::string& catType) {
        type = normalizeCategoryType(catType);
    }

    void Category::serialize(std::ostream& os) const {
        os << id << "|"
           << categoryName << "|"
           << type << "|"
           << icon << "|"
           << description << "\n";
    }

    void Category::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, categoryName, '|');
        std::getline(ss, type, '|');
        std::getline(ss, icon, '|');
        std::getline(ss, description);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        type = normalizeCategoryType(type);
    }

    // --- Класс Budget (план доходов и расходов на период) ---

    Budget::Budget()
        : Record(), userId(0), startDate(""), endDate(""),
          totalIncome(0.0), totalBudget(0.0), status("Активный"), notes("") {}

    Budget::Budget(int bId, int uId, const std::string& start, const std::string& end,
                   double incomePlan, double budgetPlan, const std::string& bStatus,
                   const std::string& bNotes)
        : Record(bId), userId(uId), startDate(start), endDate(end),
          totalIncome(incomePlan), totalBudget(budgetPlan), status(bStatus), notes(bNotes) {}

    void Budget::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << startDate << "|"
           << endDate << "|"
           << formatAmount(totalIncome) << "|"
           << formatAmount(totalBudget) << "|"
           << status << "|"
           << notes << "\n";
    }

    void Budget::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, incStr, budStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, startDate, '|');
        std::getline(ss, endDate, '|');
        std::getline(ss, incStr, '|');
        std::getline(ss, budStr, '|');
        std::getline(ss, status, '|');
        std::getline(ss, notes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) {
            userId = std::stoi(uIdStr);
        }
        if (!incStr.empty()) {
            totalIncome = std::stod(incStr);
        }
        if (!budStr.empty()) {
            totalBudget = std::stod(budStr);
        }
    }

    // --- Класс Limit (лимит трат на конкретную категорию в бюджете) ---

    Limit::Limit()
        : Record(), budgetId(0), categoryId(0), limitAmount(0.0), notes("") {}

    Limit::Limit(int lId, int bId, int catId, double amount, const std::string& lNotes)
        : Record(lId), budgetId(bId), categoryId(catId), limitAmount(amount), notes(lNotes) {}

    void Limit::serialize(std::ostream& os) const {
        os << id << "|"
           << budgetId << "|"
           << categoryId << "|"
           << formatAmount(limitAmount) << "|"
           << notes << "\n";
    }

    void Limit::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, bIdStr, catIdStr, amtStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, bIdStr, '|');
        std::getline(ss, catIdStr, '|');
        std::getline(ss, amtStr, '|');
        std::getline(ss, notes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!bIdStr.empty()) {
            budgetId = std::stoi(bIdStr);
        }
        if (!catIdStr.empty()) {
            categoryId = std::stoi(catIdStr);
        }
        if (!amtStr.empty()) {
            limitAmount = std::stod(amtStr);
        }
    }

    // --- Промежуточный абстрактный класс Transaction ---

    Transaction::Transaction()
        : Record(), userId(0), accountId(0), categoryId(0), amount(0.0),
          date(""), description("") {}

    Transaction::Transaction(int txId, int uId, int accId, int catId, double txAmount,
                             const std::string& txDate, const std::string& desc)
        : Record(txId), userId(uId), accountId(accId), categoryId(catId),
          amount(txAmount), date(txDate), description(desc) {}

    Transaction::~Transaction() {}

    bool Transaction::operator<(const Transaction& other) const {
        if (this->date != other.date) {
            return InputValidator::isDateLess(this->date, other.date);
        }
        return this->amount < other.amount;
    }

    // --- Класс Income (доход, 3-й уровень наследования) ---

    Income::Income()
        : Transaction(), source("") {}

    Income::Income(int incId, int uId, int accId, int catId, double incAmount,
                   const std::string& incDate, const std::string& incSource,
                   const std::string& desc)
        : Transaction(incId, uId, accId, catId, incAmount, incDate, desc), source(incSource) {}

    void Income::apply(std::shared_ptr<Account> account) {
        if (account) {
            *account += amount;
        }
    }

    void Income::rollback(std::shared_ptr<Account> account) {
        if (account) {
            *account -= amount;
        }
    }

    void Income::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << accountId << "|"
           << categoryId << "|"
           << formatAmount(amount) << "|"
           << date << "|"
           << source << "|"
           << description << "\n";
    }

    void Income::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, accIdStr, catIdStr, amtStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, accIdStr, '|');
        std::getline(ss, catIdStr, '|');
        std::getline(ss, amtStr, '|');
        std::getline(ss, date, '|');
        std::getline(ss, source, '|');
        std::getline(ss, description);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) userId = std::stoi(uIdStr);
        if (!accIdStr.empty()) accountId = std::stoi(accIdStr);
        if (!catIdStr.empty()) categoryId = std::stoi(catIdStr);
        if (!amtStr.empty()) amount = std::stod(amtStr);
    }

    // --- Класс Expense (расход, 3-й уровень наследования) ---

    Expense::Expense()
        : Transaction(), merchant(""), paymentMethod("Карта") {}

    Expense::Expense(int expId, int uId, int accId, int catId, double expAmount,
                     const std::string& expDate, const std::string& expMerchant,
                     const std::string& payMethod, const std::string& desc)
        : Transaction(expId, uId, accId, catId, expAmount, expDate, desc),
          merchant(expMerchant), paymentMethod(payMethod) {}

    void Expense::apply(std::shared_ptr<Account> account) {
        if (account) {
            *account -= amount;
        }
    }

    void Expense::rollback(std::shared_ptr<Account> account) {
        if (account) {
            *account += amount;
        }
    }

    void Expense::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << accountId << "|"
           << categoryId << "|"
           << formatAmount(amount) << "|"
           << date << "|"
           << merchant << "|"
           << paymentMethod << "|"
           << description << "\n";
    }

    void Expense::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, accIdStr, catIdStr, amtStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, accIdStr, '|');
        std::getline(ss, catIdStr, '|');
        std::getline(ss, amtStr, '|');
        std::getline(ss, date, '|');
        std::getline(ss, merchant, '|');
        std::getline(ss, paymentMethod, '|');
        std::getline(ss, description);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) userId = std::stoi(uIdStr);
        if (!accIdStr.empty()) accountId = std::stoi(accIdStr);
        if (!catIdStr.empty()) categoryId = std::stoi(catIdStr);
        if (!amtStr.empty()) amount = std::stod(amtStr);
    }

    // --- Класс Report (текстовые аналитические отчеты) ---

    Report::Report()
        : Record(), userId(0), budgetId(0), reportType("сводный баланс"),
          generatedDate(""), periodAnalyzed(""), reportData("") {}

    Report::Report(int rId, int uId, int bId, const std::string& type,
                   const std::string& genDate, const std::string& period,
                   const std::string& data)
        : Record(rId), userId(uId), budgetId(bId), reportType(type),
          generatedDate(genDate), periodAnalyzed(period), reportData(data) {}

    // Так как в файле reports.txt одна запись = одна строка, экранируем переносы строк внутри текста отчета
    static std::string escapeReportText(const std::string& raw) {
        std::string escaped;
        escaped.reserve(raw.size());
        for (char c : raw) {
            if (c == '\\') {
                escaped += "\\\\";
            } else if (c == '\n') {
                escaped += "\\n";
            } else if (c == '\r') {
                escaped += "\\r";
            } else {
                escaped += c;
            }
        }
        return escaped;
    }

    static std::string unescapeReportText(const std::string& escaped) {
        std::string raw;
        raw.reserve(escaped.size());
        for (size_t i = 0; i < escaped.size(); ++i) {
            if (escaped[i] == '\\' && i + 1 < escaped.size()) {
                char next = escaped[i + 1];
                if (next == 'n') {
                    raw += '\n';
                    ++i;
                } else if (next == 'r') {
                    raw += '\r';
                    ++i;
                } else if (next == '\\') {
                    raw += '\\';
                    ++i;
                } else {
                    raw += escaped[i];
                }
            } else {
                raw += escaped[i];
            }
        }
        return raw;
    }

    void Report::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << budgetId << "|"
           << reportType << "|"
           << generatedDate << "|"
           << periodAnalyzed << "|"
           << escapeReportText(reportData) << "\n";
    }

    void Report::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line)) return;
        trimTrailingCR(line);
        if (line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, bIdStr, escapedData;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, bIdStr, '|');
        std::getline(ss, reportType, '|');
        std::getline(ss, generatedDate, '|');
        std::getline(ss, periodAnalyzed, '|');
        std::getline(ss, escapedData);

        reportData = unescapeReportText(escapedData);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) userId = std::stoi(uIdStr);
        if (!bIdStr.empty()) budgetId = std::stoi(bIdStr);
    }

}
