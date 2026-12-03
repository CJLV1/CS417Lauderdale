// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
#include "Department.h"

#include <algorithm>
#include <stdexcept>

#include "Customer.h"

Department::Department(std::string name, int departmentId)
    : name_(std::move(name)), departmentId_(departmentId) {
    if (name_.empty()) throw std::invalid_argument("Department name cannot be empty");
}

// ---------------------------------------------------------------- customers

void Department::enter(const std::shared_ptr<Customer>& customer) {
    if (!customer) throw std::invalid_argument("Null customer");
    if (customer->department_ == this) return;
    if (customer->department_) customer->department_->exit(*customer);
    customers_.push_back(customer);
    customer->department_ = this;
}

void Department::exit(Customer& customer) {
    customers_.erase(std::remove_if(customers_.begin(), customers_.end(),
                                    [&customer](const std::weak_ptr<Customer>& w) {
                                        auto c = w.lock();
                                        return !c || c.get() == &customer;
                                    }),
                     customers_.end());
    if (customer.department_ == this) customer.department_ = nullptr;
}

std::vector<std::shared_ptr<Customer>> Department::customers() const {
    std::vector<std::shared_ptr<Customer>> result;
    for (const auto& w : customers_)
        if (auto c = w.lock()) result.push_back(c);
    return result;
}

// ------------------------------------------------------------------ catalog

std::shared_ptr<Product> Department::findProduct(int id) const {
    for (const auto& item : items_)
        if (item->id() == id) return item;
    for (const auto& combo : combos_)
        if (combo->id() == id) return combo;
    return nullptr;
}

std::shared_ptr<Item> Department::addItem(const std::string& name, double price) {
    auto item = std::make_shared<Item>(name, nextProductId_++, departmentId_, price);
    items_.push_back(item);
    for (const auto& observer : live(newItemObservers_)) observer->onNewItem(*this, *item);
    return item;
}

void Department::reducePrice(int itemId, double newPrice) {
    auto found = std::find_if(items_.begin(), items_.end(),
                              [itemId](const auto& i) { return i->id() == itemId; });
    if (found == items_.end())
        throw std::invalid_argument("No item #" + std::to_string(itemId) + " in " + name_);
    Item& item = **found;
    const double oldPrice = item.price();
    if (newPrice < 0 || newPrice >= oldPrice)
        throw std::invalid_argument("New price must be lower than " + money(oldPrice) + " and not negative");

    item.setPrice(newPrice);
    auto watchers = priceWatchers_.find(itemId);
    if (watchers == priceWatchers_.end()) return;
    for (const auto& observer : live(watchers->second)) observer->onPriceDrop(*this, item, oldPrice);
}

std::shared_ptr<Product> Department::createCombo(const std::string& name, const std::vector<int>& productIds) {
    if (productIds.size() < 2) throw std::invalid_argument("A combo needs at least two products");
    auto combo = std::make_shared<Bundle>(name, nextProductId_++, departmentId_);
    for (int id : productIds) {
        auto product = findProduct(id);  // only finds this department's products
        if (!product) throw std::invalid_argument("No product #" + std::to_string(id) + " in " + name_);
        combo->add(product);
    }
    std::shared_ptr<Product> offered = applyPromos(combo);  // factory method
    combos_.push_back(offered);
    return offered;
}

int Department::countItems(const Bundle& combo) {
    int count = 0;
    for (auto it = combo.createIterator(); !it.isDone(); it.next()) ++count;
    return count;
}

// ---------------------------------------------------------------- observers

void Department::addOnce(Observers& list, const std::shared_ptr<DepartmentObserver>& observer) {
    if (!observer) throw std::invalid_argument("Null observer");
    for (const auto& w : list)
        if (w.lock() == observer) return;
    list.push_back(observer);
}

// Returns the observers still alive and drops any that have been destroyed.
std::vector<std::shared_ptr<DepartmentObserver>> Department::live(Observers& list) {
    std::vector<std::shared_ptr<DepartmentObserver>> alive;
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&alive](const std::weak_ptr<DepartmentObserver>& w) {
                                  auto o = w.lock();
                                  if (o) alive.push_back(o);
                                  return !o;
                              }),
               list.end());
    return alive;
}

void Department::addObserver(const std::shared_ptr<DepartmentObserver>& observer) {
    addOnce(newItemObservers_, observer);
}

void Department::watchItem(int itemId, const std::shared_ptr<DepartmentObserver>& observer) {
    auto product = findProduct(itemId);
    if (!product || product->asBundle())
        throw std::invalid_argument("No item #" + std::to_string(itemId) + " in " + name_);
    addOnce(priceWatchers_[itemId], observer);
}
