// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
#include "Store.h"

#include <algorithm>
#include <stdexcept>

Store& Store::instance() {
    static Store store;  // created on first use; thread-safe since C++11
    return store;
}

bool Store::isInStore(const Customer& customer) const {
    return std::any_of(customers_.begin(), customers_.end(),
                       [&customer](const auto& c) { return c.get() == &customer; });
}

void Store::enter(const std::shared_ptr<Customer>& customer) {
    if (!customer) throw std::invalid_argument("Null customer");
    if (isInStore(*customer)) throw std::logic_error(customer->name() + " is already in the store");
    customer->shoppingCart() = getShoppingCart();  // every visit starts with an empty cart
    customers_.push_back(customer);
}

Receipt Store::exit(Customer& customer) {
    if (!isInStore(customer)) throw std::logic_error(customer.name() + " is not in the store");

    Receipt receipt;
    receipt.customerName = customer.name();
    for (const auto& product : customer.shoppingCart().items())
        receipt.lines.emplace_back(product->name(), product->price());
    receipt.total = customer.shoppingCart().total();

    customer.shoppingCart().clear();
    if (Department* dept = customer.department()) dept->exit(customer);
    customers_.erase(std::remove_if(customers_.begin(), customers_.end(),
                                    [&customer](const auto& c) { return c.get() == &customer; }),
                     customers_.end());
    return receipt;
}

void Store::enterDepartment(const std::shared_ptr<Customer>& customer, int departmentId) {
    if (!customer || !isInStore(*customer))
        throw std::logic_error("Enter the store before visiting a department");
    Department* dept = findDepartment(departmentId);
    if (!dept) throw std::invalid_argument("No department #" + std::to_string(departmentId));
    dept->enter(customer);
}

std::vector<Department*> Store::departments() const {
    std::vector<Department*> result;
    for (const auto& d : departments_) result.push_back(d.get());
    return result;
}

Department* Store::findDepartment(int departmentId) const {
    for (const auto& d : departments_)
        if (d->departmentID() == departmentId) return d.get();
    return nullptr;
}
