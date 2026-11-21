#pragma once

#include "Common.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace ZenMoneyApp {

    // [ТЗ 4.9]: Шаблонный класс-репозиторий DataStorage<T> для работы с коллекциями сущностей и файлами
    // [ТЗ 4.12]: Использование контейнеров STL (std::vector, std::unordered_map) и умных указателей (std::shared_ptr)
    // [ТЗ 4.13]: Файловые потоки std::ifstream / std::ofstream с проверкой состояния is_open() и fail()
    template <typename T>
    class DataStorage {
    private:
        std::vector<std::shared_ptr<T>> items;
        std::unordered_map<int, std::shared_ptr<T>> lookup; // O(1) доступ по ID
        std::string storageFilePath;

    public:
        DataStorage() = default;
        explicit DataStorage(const std::string& filePath) : storageFilePath(filePath) {}

        const std::string& getFilePath() const noexcept { return storageFilePath; }
        void setFilePath(const std::string& path) { storageFilePath = path; }

        // Добавление элемента в хранилище
        void add(std::shared_ptr<T> item) {
            if (!item) return;
            items.push_back(item);
            lookup[item->getId()] = item;
        }

        // Получение по ID
        std::shared_ptr<T> getById(int id) const {
            auto it = lookup.find(id);
            if (it != lookup.end()) {
                return it->second;
            }
            return nullptr;
        }

        // Получение всех элементов
        const std::vector<std::shared_ptr<T>>& getAll() const noexcept {
            return items;
        }

        // Удаление элемента по ID
        bool remove(int id) {
            auto it = lookup.find(id);
            if (it == lookup.end()) {
                return false;
            }
            lookup.erase(it);

            items.erase(
                std::remove_if(items.begin(), items.end(),
                    [id](const std::shared_ptr<T>& ptr) {
                        return ptr && ptr->getId() == id;
                    }),
                items.end()
            );
            return true;
        }

        // Очистка хранилища
        void clear() {
            items.clear();
            lookup.clear();
        }

        size_t size() const noexcept {
            return items.size();
        }

        bool empty() const noexcept {
            return items.empty();
        }

        // [ТЗ 4.9]: Шаблонный метод фильтрации с пользовательским предикатом
        template <typename Predicate>
        std::vector<std::shared_ptr<T>> filter(Predicate pred) const {
            std::vector<std::shared_ptr<T>> result;
            for (const auto& item : items) {
                if (pred(item)) {
                    result.push_back(item);
                }
            }
            return result;
        }

        // [ТЗ 4.9]: Шаблонный метод сортировки с пользовательским компаратором
        template <typename Comparator>
        void sort(Comparator comp) {
            std::sort(items.begin(), items.end(), comp);
        }

        // [ТЗ 4.13]: Сохранение в файл с контролем ошибок потока вывода
        void saveToFile() const {
            if (storageFilePath.empty()) return;

            std::filesystem::path p(storageFilePath);
            if (p.has_parent_path()) {
                std::filesystem::create_directories(p.parent_path());
            }

            std::ofstream outFile(storageFilePath);
            if (!outFile.is_open()) {
                throw FileException(storageFilePath, "Не удалось открыть файл для записи!");
            }

            for (const auto& item : items) {
                if (item) {
                    outFile << *item;
                }
            }
            outFile.flush();
            if (outFile.fail()) {
                throw FileException(storageFilePath, "Ошибка записи данных в файл!");
            }
            outFile.close();
        }

        // [ТЗ 4.13]: Загрузка из файла с контролем ошибок потока ввода
        void loadFromFile() {
            if (storageFilePath.empty()) return;

            std::ifstream inFile(storageFilePath);
            if (!inFile.is_open()) {
                // Если файла еще нет, это нормально при первом запуске
                return;
            }

            clear();
            while (inFile >> std::ws && inFile.peek() != EOF) {
                auto item = std::make_shared<T>();
                try {
                    inFile >> *item;
                } catch (const std::exception&) {
                    // Повреждённая строка файла пропускается
                    if (inFile.eof()) break;
                    continue;
                }
                if (!inFile.fail() && item->getId() > 0) {
                    add(item);
                } else if (inFile.fail()) {
                    inFile.clear();
                    std::string dummy;
                    std::getline(inFile, dummy);
                }
            }
            inFile.close();
        }
    };

} // namespace ZenMoneyApp
