#include "Database.h"
#include <wx/log.h>
#include <stdexcept>

Database::Database(const std::string& filename) {
    if (sqlite3_open(filename.c_str(), &db) != SQLITE_OK) {
        throw std::runtime_error("Failed to open database");
    }

    // Create schema if not exists
    execute("CREATE TABLE IF NOT EXISTS products ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "name TEXT NOT NULL, "
        "price REAL NOT NULL, "
        "stock INTEGER DEFAULT 0);");

    execute("CREATE TABLE IF NOT EXISTS sales ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "product_id INTEGER, "
        "quantity INTEGER, "
        "total REAL, "
        "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP, "
        "FOREIGN KEY(product_id) REFERENCES products(id));");
}

Database::~Database() {
    if (db) sqlite3_close(db);
}

bool Database::execute(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        wxLogError("SQL error: %s", errMsg);
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

// ------------------- POS Functions -------------------

bool Database::insertProduct(const std::string& name, double price, int stock) {
    const char* sql = "INSERT INTO products (name, price, stock) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, price);
    sqlite3_bind_int(stmt, 3, stock);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return success;
}

std::vector<std::tuple<int, std::string, double, int>> Database::getAllProducts() {
    std::vector<std::tuple<int, std::string, double, int>> products;
    const char* sql = "SELECT id, name, price, stock FROM products;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int id = sqlite3_column_int(stmt, 0);
            std::string name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            double price = sqlite3_column_double(stmt, 2);
            int stock = sqlite3_column_int(stmt, 3);
            products.emplace_back(id, name, price, stock);
        }
    }
    sqlite3_finalize(stmt);
    return products;
}

bool Database::recordSale(int productId, int qty) {
    // 1. Get product price + stock
    double price = 0;
    int stock = 0;
    {
        const char* sql = "SELECT price, stock FROM products WHERE id = ?;";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, productId);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                price = sqlite3_column_double(stmt, 0);
                stock = sqlite3_column_int(stmt, 1);
            }
        }
        sqlite3_finalize(stmt);
    }

    if (stock < qty) {
        wxLogError("Not enough stock for product ID %d", productId);
        return false;
    }

    double total = price * qty;

    // 2. Insert sale
    {
        const char* sql = "INSERT INTO sales (product_id, quantity, total) VALUES (?, ?, ?);";
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, productId);
        sqlite3_bind_int(stmt, 2, qty);
        sqlite3_bind_double(stmt, 3, total);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    // 3. Update stock
    {
        const char* sql = "UPDATE products SET stock = stock - ? WHERE id = ?;";
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, qty);
        sqlite3_bind_int(stmt, 2, productId);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    return true;
}

std::vector<std::tuple<int, int, int, double, std::string>> Database::getSalesHistory() {
    std::vector<std::tuple<int, int, int, double, std::string>> sales;
    const char* sql = "SELECT id, product_id, quantity, total, timestamp FROM sales ORDER BY timestamp DESC;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int id = sqlite3_column_int(stmt, 0);
            int productId = sqlite3_column_int(stmt, 1);
            int qty = sqlite3_column_int(stmt, 2);
            double total = sqlite3_column_double(stmt, 3);
            std::string timestamp = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            sales.emplace_back(id, productId, qty, total, timestamp);
        }
    }
    sqlite3_finalize(stmt);
    return sales;
}
