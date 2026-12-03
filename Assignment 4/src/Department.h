// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
//
// Observer:        Department is the subject. Two separate subscriptions:
//                    addObserver()  -> new items added to this department
//                    watchItem(id)  -> base-price drops on one item
//                  Promos do not notify; they are deals, not price changes.
// Factory Method:  applyPromos() - each department decides what deal a new
//                  combo gets. createCombo() validates and builds the bundle,
//                  then hands it to the department's factory method.
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Product.h"

class Customer;
class Department;

class DepartmentObserver {
public:
    virtual ~DepartmentObserver() = default;
    virtual void onNewItem(const Department& dept, const Item& item) = 0;
    virtual void onPriceDrop(const Department& dept, const Item& item, double oldPrice) = 0;
};

class Department {
public:
    Department(std::string name, int departmentId);
    virtual ~Department() = default;
    Department(const Department&) = delete;
    Department& operator=(const Department&) = delete;

    const std::string& name() const { return name_; }
    int departmentID() const { return departmentId_; }
    virtual std::string dealRule() const = 0;  // shown to shoppers

    // Customers
    void enter(const std::shared_ptr<Customer>& customer);  // leaves any previous department
    void exit(Customer& customer);
    std::vector<std::shared_ptr<Customer>> customers() const;

    // Catalog
    const std::vector<std::shared_ptr<Item>>& items() const { return items_; }
    const std::vector<std::shared_ptr<Product>>& combos() const { return combos_; }
    std::shared_ptr<Product> findProduct(int id) const;  // item or combo
    std::shared_ptr<Item> addItem(const std::string& name, double price);
    void reducePrice(int itemId, double newPrice);
    std::shared_ptr<Product> createCombo(const std::string& name, const std::vector<int>& productIds);

    // Observers
    void addObserver(const std::shared_ptr<DepartmentObserver>& observer);
    void watchItem(int itemId, const std::shared_ptr<DepartmentObserver>& observer);

protected:
    // Factory method: return the combo with this department's promo applied
    // (or unchanged if no deal applies).
    virtual std::shared_ptr<Product> applyPromos(std::shared_ptr<Bundle> combo) const = 0;
    static int countItems(const Bundle& combo);

private:
    using Observers = std::vector<std::weak_ptr<DepartmentObserver>>;
    static void addOnce(Observers& list, const std::shared_ptr<DepartmentObserver>& observer);
    static std::vector<std::shared_ptr<DepartmentObserver>> live(Observers& list);

    inline static int nextProductId_ = 100;  // shared so IDs are unique store-wide

    std::string name_;
    int departmentId_;
    std::vector<std::shared_ptr<Item>> items_;
    std::vector<std::shared_ptr<Product>> combos_;
    std::vector<std::weak_ptr<Customer>> customers_;
    Observers newItemObservers_;
    std::map<int, Observers> priceWatchers_;  // item id -> watchers
};

// ------------------------------------------------------ concrete departments

class Books : public Department {
public:
    using Department::Department;
    std::string dealRule() const override { return "Combos of 3+ books: 20% off"; }

protected:
    std::shared_ptr<Product> applyPromos(std::shared_ptr<Bundle> combo) const override {
        if (countItems(*combo) >= 3) return std::make_shared<PercentOff>(combo, 0.20);
        return combo;
    }
};

class Music : public Department {
public:
    using Department::Department;
    std::string dealRule() const override { return "Any combo: $5.00 off"; }

protected:
    std::shared_ptr<Product> applyPromos(std::shared_ptr<Bundle> combo) const override {
        return std::make_shared<FlatOff>(combo, 5.00);
    }
};

class Software : public Department {
public:
    using Department::Department;
    std::string dealRule() const override { return "Any combo: 15% off"; }

protected:
    std::shared_ptr<Product> applyPromos(std::shared_ptr<Bundle> combo) const override {
        return std::make_shared<PercentOff>(combo, 0.15);
    }
};

class Video : public Department {
public:
    using Department::Department;
    std::string dealRule() const override { return "Combos: 10% off; 4+ movies: extra $5.00 off"; }

protected:
    // Stacked promos: percentage first, then flat amount.
    std::shared_ptr<Product> applyPromos(std::shared_ptr<Bundle> combo) const override {
        const int count = countItems(*combo);
        std::shared_ptr<Product> result = std::make_shared<PercentOff>(combo, 0.10);
        if (count >= 4) result = std::make_shared<FlatOff>(result, 5.00);
        return result;
    }
};
