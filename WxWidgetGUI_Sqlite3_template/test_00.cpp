#include <wx/wx.h>
#include <wx/listctrl.h>
#include "Database.h"

class MainFrame : public wxFrame {
public:
    MainFrame() : wxFrame(nullptr, wxID_ANY, "POS System", wxDefaultPosition, wxSize(600, 600)) {
        wxPanel* panel = new wxPanel(this, wxID_ANY);

        // Create Products List
        productList = new wxListCtrl(panel, wxID_ANY, wxDefaultPosition, wxSize(500, 200), wxLC_REPORT);
        productList->InsertColumn(0, "ID", wxLIST_FORMAT_LEFT, 50);
        productList->InsertColumn(1, "Name", wxLIST_FORMAT_LEFT, 150);
        productList->InsertColumn(2, "Price", wxLIST_FORMAT_LEFT, 80);
        productList->InsertColumn(3, "Stock", wxLIST_FORMAT_LEFT, 80);

        // Create Sales List
        salesList = new wxListCtrl(panel, wxID_ANY, wxDefaultPosition, wxSize(500, 200), wxLC_REPORT);
        salesList->InsertColumn(0, "Sale ID", wxLIST_FORMAT_LEFT, 60);
        salesList->InsertColumn(1, "Product", wxLIST_FORMAT_LEFT, 150);
        salesList->InsertColumn(2, "Qty", wxLIST_FORMAT_LEFT, 50);
        salesList->InsertColumn(3, "Total", wxLIST_FORMAT_LEFT, 80);
        salesList->InsertColumn(4, "Time", wxLIST_FORMAT_LEFT, 150);

        // Layout vertically
        wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
        sizer->Add(productList, 1, wxEXPAND | wxALL, 5);
        sizer->Add(salesList, 1, wxEXPAND | wxALL, 5);
        panel->SetSizer(sizer);

        // Initialize database
        try {
            db = new Database("pos.db");

            // Insert sample data
            db->insertProduct("Coca Cola", 15.0, 100);
            db->insertProduct("Pepsi", 14.0, 50);

            LoadProducts();
            LoadSales();
        }
        catch (const std::exception& e) {
            wxMessageBox(e.what(), "Database Error", wxICON_ERROR);
        }
    }

    ~MainFrame() { delete db; }

private:
    wxListCtrl* productList;
    wxListCtrl* salesList;
    Database* db;

    void LoadProducts() {
        productList->DeleteAllItems();
        auto products = db->getAllProducts();
        long index = 0;
        for (auto& p : products) {
            int id; std::string name; double price; int stock;
            std::tie(id, name, price, stock) = p;
            index = productList->InsertItem(index, std::to_string(id));
            productList->SetItem(index, 1, name);
            productList->SetItem(index, 2, wxString::Format("%.2f", price));
            productList->SetItem(index, 3, std::to_string(stock));
            index++;
        }
    }

    void LoadSales() {
        salesList->DeleteAllItems();
        auto sales = db->getSalesHistory();
        long index = 0;
        for (auto& s : sales) {
            int id, pid, qty; double total; std::string time;
            std::tie(id, pid, qty, total, time) = s;

            std::string productName = "Unknown";
            auto products = db->getAllProducts();
            for (auto& p : products) {
                int prodId; std::string name; double price; int stock;
                std::tie(prodId, name, price, stock) = p;
                if (prodId == pid) {
                    productName = name;
                    break;
                }
            }

            index = salesList->InsertItem(index, std::to_string(id));
            salesList->SetItem(index, 1, productName);
            salesList->SetItem(index, 2, std::to_string(qty));
            salesList->SetItem(index, 3, wxString::Format("%.2f", total));
            salesList->SetItem(index, 4, time);
            index++;
        }
    }
};


class MyApp : public wxApp {
public:
    virtual bool OnInit() {
        MainFrame* frame = new MainFrame();
        frame->Show(true);
        return true;
    }
};


wxIMPLEMENT_APP(MyApp);
