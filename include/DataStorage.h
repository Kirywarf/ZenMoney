#pragma once

#include "Common.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace ZenMoneyApp {

    template <typename T>
    class DataStorage {
    private:
        std::vector<std::shared_ptr<T>> items;
        std::unordered_map<int, std::shared_ptr<T>> lookup;
        std::string storageFilePath;

    public:
        DataStorage() = default;
        explicit DataStorage(const std::string& filePath) : storageFilePath(filePath) {}

        const std::string& getFilePath() const { return storageFilePath; }
        void setFilePath(const std::string& path) { storageFilePath = path; }

        void add(std::shared_ptr<T> item) {
            if (!item) return;
            items.push_back(item);
            lookup[item->getId()] = item;
        }

        std::shared_ptr<T> getById(int id) const {
            auto it = lookup.find(id);
            if (it != lookup.end()) {
                return it->second;
            }
            return nullptr;
        }

        const std::vector<std::shared_ptr<T>>& getAll() const {
            return items;
        }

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

        void clear() {
            items.clear();
            lookup.clear();
        }

        size_t size() const {
            return items.size();
        }

        bool empty() const {
            return items.empty();
        }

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

        template <typename Comparator>
        void sort(Comparator comp) {
            std::sort(items.begin(), items.end(), comp);
        }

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

        void loadFromFile() {
            if (storageFilePath.empty()) return;

            std::ifstream inFile(storageFilePath);
            if (!inFile.is_open()) {
                // При первом запуске файла может еще не быть
                return;
            }

            clear();
            while (inFile >> std::ws && inFile.peek() != EOF) {
                auto item = std::make_shared<T>();
                try {
                    inFile >> *item;
                } catch (const std::exception&) {
                    // Пропускаем поврежденную строку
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

}
