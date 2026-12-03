// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
//
// Back-end tests (requirement 6). Links only the back-end sources, never the UI.
// Store is a true singleton with no reset(), so tests that touch it only check
// changes they made themselves; most tests use stand-alone departments.
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "Store.h"

// ------------------------------------------------------- tiny test framework
static std::vector<std::pair<std::string, std::function<void()>>>& tests() {
    static std::vector<std::pair<std::string, std::function<void()>>> all;
    return all;
}
struct Register {
    Register(const char* name, std::function<void()> fn) { tests().emplace_back(name, std::move(fn)); }
};
struct Fail {
    std::string message;
};
#define TEST(name) static void name(); static Register reg_##name(#name, name); static void name()
#define CHECK(cond) do { if (!(cond)) throw Fail{std::string("line ") + std::to_string(__LINE__) + ": " #cond}; } while (0)
#define CHECK_PRICE(actual, expected) CHECK(std::fabs((actual) - (expected)) < 1e-9)
#define CHECK_THROWS(expr) do { bool threw = false; try { (void)(expr); } catch (const std::exception&) { threw = true; } CHECK(threw && #expr); } while (0)

// --------------------------------------------------------------- Singleton
TEST(store_is_one_instance) {
    CHECK(&Store::instance() == &Store::instance());
}

TEST(enter_and_exit_store_checks_out) {
    Store& store = Store::instance();
    auto& books = store.addDepartment<Books>("Books (enter/exit test)");
    auto dune = books.addItem("Dune", 10.00);
    auto jay = std::make_shared<Customer>("Jay");
    const auto before = store.customers().size();

    CHECK_THROWS(store.enterDepartment(jay, books.departmentID()));  // not in store yet
    store.enter(jay);
    CHECK(store.customers().size() == before + 1);
    CHECK_THROWS(store.enter(jay));

    store.enterDepartment(jay, books.departmentID());
    jay->shoppingCart().addItem(dune);
    jay->wishList().addItem(dune);
    Receipt r = store.exit(*jay);

    CHECK(r.lines.size() == 1);
    CHECK_PRICE(r.total, 10.00);
    CHECK(jay->shoppingCart().items().empty());
    CHECK(jay->wishList().items().size() == 1);  // wish list survives checkout
    CHECK(jay->department() == nullptr);
    CHECK(books.customers().empty());
    CHECK(store.customers().size() == before);
    CHECK_THROWS(store.exit(*jay));
}

TEST(get_lists_are_empty) {
    CHECK(Store::instance().getShoppingCart().items().empty());
    CHECK(Store::instance().getWishList().items().empty());
}

// ---------------------------------------------------------------- Observer
TEST(new_item_observers_notified) {
    Books books("Books", 1);
    Music music("Music", 2);
    auto watcher = std::make_shared<Customer>("Watcher");
    auto bystander = std::make_shared<Customer>("Bystander");
    books.addObserver(watcher);
    books.addObserver(watcher);  // duplicate ignored

    books.addItem("Dune", 10.00);
    music.addItem("Rumours", 12.00);

    CHECK(watcher->notifications().size() == 1);
    CHECK(watcher->notifications()[0].find("Dune") != std::string::npos);
    CHECK(bystander->notifications().empty());
}

TEST(price_watchers_only_hear_their_item) {
    Books books("Books", 1);
    auto dune = books.addItem("Dune", 20.00);
    auto emma = books.addItem("Emma", 10.00);
    auto jay = std::make_shared<Customer>("Jay");
    books.watchItem(dune->id(), jay);

    books.reducePrice(emma->id(), 8.00);
    CHECK(jay->notifications().empty());
    books.reducePrice(dune->id(), 15.00);
    CHECK(jay->notifications().size() == 1);
    CHECK(jay->notifications()[0].find("$20.00 -> $15.00") != std::string::npos);
}

TEST(subscriptions_are_separate) {
    Books books("Books", 1);
    auto dune = books.addItem("Dune", 20.00);
    auto newItemsOnly = std::make_shared<Customer>("A");
    books.addObserver(newItemsOnly);
    books.reducePrice(dune->id(), 15.00);
    CHECK(newItemsOnly->notifications().empty());  // not watching Dune's price
}

TEST(reduce_price_rules) {
    Books books("Books", 1);
    auto dune = books.addItem("Dune", 20.00);
    CHECK_THROWS(books.reducePrice(dune->id(), 20.00));
    CHECK_THROWS(books.reducePrice(dune->id(), 25.00));
    CHECK_THROWS(books.reducePrice(dune->id(), -1.00));
    CHECK_THROWS(books.reducePrice(99999, 1.00));
    CHECK_PRICE(dune->price(), 20.00);
}

TEST(promos_do_not_notify_price_watchers) {
    Software software("Software", 1);
    auto a = software.addItem("IDE", 80.00);
    auto b = software.addItem("Linter", 20.00);
    auto jay = std::make_shared<Customer>("Jay");
    software.watchItem(a->id(), jay);
    software.createCombo("Dev Kit", {a->id(), b->id()});  // 15% off promo
    CHECK(jay->notifications().empty());
}

TEST(destroyed_observer_is_skipped) {
    Books books("Books", 1);
    {
        auto temp = std::make_shared<Customer>("Temp");
        books.addObserver(temp);
    }
    books.addItem("Dune", 10.00);  // must not crash
}

// ------------------------------------------- Composite + Decorator + Factory Method
TEST(books_promo_needs_three_items) {
    Books books("Books", 1);
    auto a = books.addItem("A", 10.00);
    auto b = books.addItem("B", 10.00);
    auto c = books.addItem("C", 20.00);
    auto pair = books.createCombo("Pair", {a->id(), b->id()});
    auto trio = books.createCombo("Trio", {a->id(), b->id(), c->id()});
    CHECK_PRICE(pair->price(), 20.00);  // no deal
    CHECK_PRICE(trio->price(), 32.00);  // 40 * 0.8
}

TEST(music_flat_off_and_floor) {
    Music music("Music", 1);
    auto a = music.addItem("A", 10.00);
    auto b = music.addItem("B", 10.00);
    auto cheap1 = music.addItem("C", 1.00);
    auto cheap2 = music.addItem("D", 1.00);
    CHECK_PRICE(music.createCombo("AB", {a->id(), b->id()})->price(), 15.00);
    CHECK_PRICE(music.createCombo("CD", {cheap1->id(), cheap2->id()})->price(), 0.00);  // never negative
}

TEST(video_stacks_percent_then_flat) {
    Video video("Video", 1);
    std::vector<int> ids;
    for (int i = 0; i < 4; ++i) ids.push_back(video.addItem("Movie " + std::to_string(i), 10.00)->id());
    CHECK_PRICE(video.createCombo("Four", ids)->price(), 31.00);                   // 40 * 0.9 - 5
    CHECK_PRICE(video.createCombo("Two", {ids[0], ids[1]})->price(), 18.00);       // 20 * 0.9
}

TEST(combo_reflects_base_price_drop) {
    Software software("Software", 1);
    auto a = software.addItem("IDE", 80.00);
    auto b = software.addItem("Linter", 20.00);
    auto kit = software.createCombo("Dev Kit", {a->id(), b->id()});
    CHECK_PRICE(kit->price(), 85.00);
    software.reducePrice(a->id(), 60.00);
    CHECK_PRICE(kit->price(), 68.00);  // 80 * 0.85
}

TEST(combos_stay_in_one_department) {
    Books books("Books", 1);
    Music music("Music", 2);
    auto dune = books.addItem("Dune", 10.00);
    auto emma = books.addItem("Emma", 10.00);
    auto album = music.addItem("Rumours", 10.00);
    CHECK_THROWS(books.createCombo("Mixed", {dune->id(), album->id()}));
    CHECK_THROWS(books.createCombo("Solo", {dune->id()}));
    Bundle bundle("Pair", 1, books.departmentID());
    bundle.add(dune);
    bundle.add(emma);
    CHECK_THROWS(bundle.add(album));
}

TEST(nested_combo_prices) {
    Software software("Software", 1);
    auto a = software.addItem("A", 40.00);
    auto b = software.addItem("B", 60.00);
    auto c = software.addItem("C", 100.00);
    auto inner = software.createCombo("AB", {a->id(), b->id()});        // 85
    auto outer = software.createCombo("ABC", {inner->id(), c->id()});   // (85 + 100) * 0.85
    CHECK_PRICE(outer->price(), 157.25);
}

// ---------------------------------------------------------------- Iterator
TEST(iterator_walks_nested_items_through_promos) {
    Video video("Video", 1);
    auto a = video.addItem("A", 10.00);
    auto b = video.addItem("B", 10.00);
    auto c = video.addItem("C", 10.00);
    auto inner = video.createCombo("AB", {a->id(), b->id()});           // PercentOff(Bundle)
    auto outer = video.createCombo("ABC", {inner->id(), c->id()});

    std::string seen;
    for (auto it = outer->asBundle()->createIterator(); !it.isDone(); it.next()) seen += it.current().name();
    CHECK(seen == "ABC");
}

TEST(iterator_past_end_throws) {
    Books books("Books", 1);
    auto a = books.addItem("A", 1.00);
    auto b = books.addItem("B", 1.00);
    auto it = books.createCombo("AB", {a->id(), b->id()})->asBundle()->createIterator();
    it.next();
    it.next();
    CHECK(it.isDone());
    CHECK_THROWS(it.current());
}

// --------------------------------------------------------------- ItemLists
TEST(item_list_add_remove_total) {
    Books books("Books", 1);
    auto a = books.addItem("A", 5.00);
    ShoppingCart cart;
    cart.addItem(a);
    cart.addItem(a);
    CHECK_PRICE(cart.total(), 10.00);
    CHECK(cart.removeItem(a->id()));
    CHECK(cart.items().size() == 1);
    CHECK(!cart.removeItem(12345));
    CHECK_THROWS(cart.addItem(nullptr));
}

TEST(department_tracks_customers) {
    Books books("Books", 1);
    Music music("Music", 2);
    auto jay = std::make_shared<Customer>("Jay");
    books.enter(jay);
    CHECK(books.customers().size() == 1);
    music.enter(jay);  // moving departments leaves the old one
    CHECK(books.customers().empty());
    CHECK(jay->department() == &music);
}

int main() {
    int failed = 0;
    for (const auto& [name, fn] : tests()) {
        try {
            fn();
            std::cout << "[PASS] " << name << "\n";
        } catch (const Fail& f) {
            ++failed;
            std::cout << "[FAIL] " << name << "  " << f.message << "\n";
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "[FAIL] " << name << "  unexpected exception: " << e.what() << "\n";
        }
    }
    std::cout << "\n" << tests().size() - failed << "/" << tests().size() << " passed\n";
    return failed;
}
