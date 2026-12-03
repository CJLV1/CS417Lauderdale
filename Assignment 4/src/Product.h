// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
//
// Composite:  Product (component), Item (leaf), Bundle (composite)
// Decorator:  Promo wraps any Product and changes its price
// Iterator:   Bundle::Iterator walks every Item in a bundle, through nested
//             bundles and promos
#pragma once

#include <algorithm>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

class Bundle;

inline std::string money(double amount) {
    std::ostringstream out;
    out << '$' << std::fixed << std::setprecision(2) << amount;
    return out.str();
}

class Product {
public:
    virtual ~Product() = default;
    virtual std::string name() const = 0;
    virtual double price() const = 0;
    virtual int id() const = 0;
    virtual int departmentId() const = 0;
    // Lets callers see through promos to the bundle inside (nullptr for items).
    virtual const Bundle* asBundle() const { return nullptr; }
};

// ------------------------------------------------------------------- Leaf
class Item : public Product {
public:
    Item(std::string name, int id, int departmentId, double price)
        : name_(std::move(name)), id_(id), departmentId_(departmentId), price_(price) {
        if (name_.empty()) throw std::invalid_argument("Item name cannot be empty");
        if (price < 0) throw std::invalid_argument("Item price cannot be negative");
    }

    std::string name() const override { return name_; }
    double price() const override { return price_; }
    int id() const override { return id_; }
    int departmentId() const override { return departmentId_; }

private:
    friend class Department;  // only Department::reducePrice changes a price, so watchers are always notified
    void setPrice(double price) { price_ = price; }

    std::string name_;
    int id_;
    int departmentId_;
    double price_;
};

// -------------------------------------------------------------- Composite
class Bundle : public Product {
public:
    Bundle(std::string name, int id, int departmentId)
        : name_(std::move(name)), id_(id), departmentId_(departmentId) {}

    void add(std::shared_ptr<Product> part) {
        if (!part) throw std::invalid_argument("Cannot add a null product to a bundle");
        if (part->departmentId() != departmentId_)
            throw std::invalid_argument("A bundle can only combine products from one department");
        parts_.push_back(std::move(part));
    }

    std::string name() const override { return name_; }
    int id() const override { return id_; }
    int departmentId() const override { return departmentId_; }
    const Bundle* asBundle() const override { return this; }
    const std::vector<std::shared_ptr<Product>>& parts() const { return parts_; }

    double price() const override {
        double total = 0;
        for (const auto& part : parts_) total += part->price();  // parts may be promos or bundles
        return total;
    }

    // Iterator: visits every Item inside the bundle, depth-first, looking
    // through nested bundles and promos. Callers never see the tree.
    class Iterator {
    public:
        explicit Iterator(const Bundle& root) { push(root); advance(); }
        bool isDone() const { return current_ == nullptr; }
        const Item& current() const {
            if (isDone()) throw std::out_of_range("Bundle::Iterator past the end");
            return *current_;
        }
        void next() { advance(); }

    private:
        struct Frame { const Bundle* bundle; std::size_t index; };

        void push(const Bundle& b) { stack_.push_back({&b, 0}); }

        void advance() {
            current_ = nullptr;
            while (!stack_.empty()) {
                Frame& top = stack_.back();
                if (top.index >= top.bundle->parts_.size()) { stack_.pop_back(); continue; }
                const Product& part = *top.bundle->parts_[top.index++];
                if (const Bundle* inner = part.asBundle()) { push(*inner); continue; }
                current_ = dynamic_cast<const Item*>(unwrap(part));  // see through promos
                if (current_) return;
            }
        }
        static const Product* unwrap(const Product& p);

        std::vector<Frame> stack_;
        const Item* current_ = nullptr;
    };

    Iterator createIterator() const { return Iterator(*this); }

private:
    std::string name_;
    int id_;
    int departmentId_;
    std::vector<std::shared_ptr<Product>> parts_;
};

// -------------------------------------------------------------- Decorator
class Promo : public Product {
public:
    explicit Promo(std::shared_ptr<Product> inner) : inner_(std::move(inner)) {
        if (!inner_) throw std::invalid_argument("A promo must wrap a product");
    }
    int id() const override { return inner_->id(); }
    int departmentId() const override { return inner_->departmentId(); }
    const Bundle* asBundle() const override { return inner_->asBundle(); }
    const Product& inner() const { return *inner_; }

protected:
    std::shared_ptr<Product> inner_;
};

class PercentOff : public Promo {
public:
    PercentOff(std::shared_ptr<Product> inner, double fraction) : Promo(std::move(inner)), fraction_(fraction) {
        if (fraction <= 0 || fraction >= 1) throw std::invalid_argument("Percent off must be between 0 and 1");
    }
    std::string name() const override {
        return inner_->name() + " [" + std::to_string(static_cast<int>(fraction_ * 100 + 0.5)) + "% off]";
    }
    double price() const override { return inner_->price() * (1 - fraction_); }

private:
    double fraction_;
};

class FlatOff : public Promo {
public:
    FlatOff(std::shared_ptr<Product> inner, double amount) : Promo(std::move(inner)), amount_(amount) {
        if (amount <= 0) throw std::invalid_argument("Flat discount must be positive");
    }
    std::string name() const override {
        return inner_->name() + " [" + money(amount_) + " off]";
    }
    double price() const override { return std::max(0.0, inner_->price() - amount_); }

private:
    double amount_;
};

inline const Product* Bundle::Iterator::unwrap(const Product& p) {
    const Product* cur = &p;
    while (const auto* promo = dynamic_cast<const Promo*>(cur)) cur = &promo->inner();
    return cur;
}
