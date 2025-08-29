#pragma once
#include <string>
#include <vector>
#include <tuple>
#include "sqlite3.h"

class Database {
private:
    sqlite3* db = nullptr;

public:
    Database(const std::string& filename);
    ~Database();

    bool execute(const std::string& sql);

    // POS-specific functions
    bool insertProduct(const std::string& name, double price, int stock);
    std::vector<std::tuple<int, std::string, double, int>> getAllProducts();

    bool recordSale(int productId, int qty);
    std::vector<std::tuple<int, int, int, double, std::string>> getSalesHistory();
};
