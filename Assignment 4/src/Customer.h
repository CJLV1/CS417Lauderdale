// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
//
// ItemList (abstract) with ShoppingCart and WishList, and Customer, which is
// the concrete observer for department notifications.
#pragma once

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "Department.h"
#include "Product.h"

class ItemList {
public:
    virtual ~ItemList() = 0;
    void addItem(std::shared_ptr<Product> product) {
        if (!product) throw std::invalid_argument("Cannot add a null product");
        items_.push_back(std::move(product));
    }
    bool removeItem(int productId) {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [productId](const auto& p) { return p->id() == productId; });
        if (it == items_.end()) return false;
        items_.erase(it);
        return true;
    }
    const std::vector<std::shared_ptr<Product>>& items() const { return items_; }
    double total() const {
        double sum = 0;
        for (const auto& p : items_) sum += p->price();
        return sum;
    }
    void clear() { items_.clear(); }

private:
    std::vector<std::shared_ptr<Product>> items_;
};
inline ItemList::~ItemList() = default;

class ShoppingCart : public ItemList {};
class WishList : public ItemList {};

class Customer : public DepartmentObserver {
public:
    explicit Customer(std::string name) : name_(std::move(name)) {
        if (name_.empty()) throw std::invalid_argument("Customer name cannot be empty");
    }

    const std::string& name() const { return name_; }
    ShoppingCart& shoppingCart() { return cart_; }
    WishList& wishList() { return wishList_; }
    Department* department() const { return department_; }
    const std::vector<std::string>& notifications() const { return notifications_; }
    void clearNotifications() { notifications_.clear(); }

    void onNewItem(const Department& dept, const Item& item) override {
        notifications_.push_back("New in " + dept.name() + ": " + item.name() + " " + money(item.price()));
    }
    void onPriceDrop(const Department& dept, const Item& item, double oldPrice) override {
        notifications_.push_back("Price drop in " + dept.name() + ": " + item.name() + " " +
                                 money(oldPrice) + " -> " + money(item.price()));
    }

private:
    friend class Department;  // Department::enter/exit track where the customer is
    std::string name_;
    ShoppingCart cart_;
    WishList wishList_;
    Department* department_ = nullptr;  // non-owning; the Store owns departments
    std::vector<std::string> notifications_;
};
