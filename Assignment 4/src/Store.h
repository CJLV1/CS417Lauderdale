// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
//
// Singleton: exactly one Store, reached through Store::instance().
// The web server / UI passes every request through this object.
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Customer.h"
#include "Department.h"

struct Receipt {
    std::string customerName;
    std::vector<std::pair<std::string, double>> lines;  // description, price
    double total = 0;
};

class Store {
public:
    static Store& instance();
    Store(const Store&) = delete;
    Store& operator=(const Store&) = delete;

    const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    void enter(const std::shared_ptr<Customer>& customer);  // starts the transaction
    Receipt exit(Customer& customer);                       // checkout
    void enterDepartment(const std::shared_ptr<Customer>& customer, int departmentId);
    bool isInStore(const Customer& customer) const;

    ShoppingCart getShoppingCart() const { return ShoppingCart{}; }  // a new, empty cart
    WishList getWishList() const { return WishList{}; }              // a new, empty wish list

    const std::vector<std::shared_ptr<Customer>>& customers() const { return customers_; }
    std::vector<Department*> departments() const;
    Department* findDepartment(int departmentId) const;

    template <typename DepartmentType>
    DepartmentType& addDepartment(const std::string& name) {
        auto dept = std::make_unique<DepartmentType>(name, nextDepartmentId_++);
        DepartmentType& ref = *dept;
        departments_.push_back(std::move(dept));
        return ref;
    }

private:
    Store() = default;

    std::string name_ = "Online Store";
    int nextDepartmentId_ = 1;
    std::vector<std::unique_ptr<Department>> departments_;
    std::vector<std::shared_ptr<Customer>> customers_;  // declared last, destroyed first
};
