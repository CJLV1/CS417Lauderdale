// CS417 Assignment 4 - Shopping Site Back-End
// Author: Carl Lauderdale V
//
// Simple text UI (requirement 5). Uses only the back end's public API.
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Store.h"

namespace {

std::string ask(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) throw std::runtime_error("input closed");
    return line;
}

int askInt(const std::string& prompt) {
    try { return std::stoi(ask(prompt)); }
    catch (const std::logic_error&) { throw std::invalid_argument("Please enter a whole number."); }
}

double askPrice(const std::string& prompt) {
    std::string s = ask(prompt);
    if (!s.empty() && s[0] == '$') s.erase(0, 1);
    try { return std::stod(s); }
    catch (const std::logic_error&) { throw std::invalid_argument("Please enter a price like 9.99."); }
}

void seed(Store& store) {
    store.setName("Lauderdale Media Mart");
    auto& books = store.addDepartment<Books>("Books");
    auto dune = books.addItem("Dune", 18.99);
    auto messiah = books.addItem("Dune Messiah", 16.99);
    auto children = books.addItem("Children of Dune", 17.99);
    books.createCombo("Dune Trilogy", {dune->id(), messiah->id(), children->id()});

    auto& music = store.addDepartment<Music>("Music");
    auto blue = music.addItem("Kind of Blue", 14.99);
    auto rumours = music.addItem("Rumours", 12.99);
    music.createCombo("Classics Pair", {blue->id(), rumours->id()});

    auto& software = store.addDepartment<Software>("Software");
    software.addItem("CodeForge IDE", 79.00);
    software.addItem("LintMaster", 29.00);

    auto& video = store.addDepartment<Video>("Video");
    video.addItem("Alien", 9.99);
    video.addItem("Arrival", 14.99);
}

void showProduct(const Product& p) {
    std::cout << "  #" << p.id() << "  " << p.name() << "  " << money(p.price()) << "\n";
    if (const Bundle* b = p.asBundle())
        for (auto it = b->createIterator(); !it.isDone(); it.next())
            std::cout << "        - " << it.current().name() << "  " << money(it.current().price()) << "\n";
}

void browse(const Department& d) {
    std::cout << d.name() << "  (deal: " << d.dealRule() << ")\n";
    for (const auto& item : d.items()) showProduct(*item);
    for (const auto& combo : d.combos()) showProduct(*combo);
}

void showList(const std::string& title, const ItemList& list) {
    std::cout << title << ":\n";
    if (list.items().empty()) std::cout << "  (empty)\n";
    for (const auto& p : list.items()) std::cout << "  #" << p->id() << "  " << p->name() << "  " << money(p->price()) << "\n";
}

}  // namespace

int main() {
    Store& store = Store::instance();
    seed(store);

    std::cout << "=== " << store.name() << " ===\n";
    std::string name = ask("Your name: ");
    auto me = std::make_shared<Customer>(name.empty() ? "Guest" : name);
    store.enter(me);

    const char* menu =
        "\n 1) Departments    2) Enter department   3) Browse\n"
        " 4) Add to cart    5) Add to wish list   6) Remove from cart   7) View cart/wish list\n"
        " 8) Notify me of new items here          9) Watch an item's price\n"
        "10) Notifications\n"
        " -- staff --  11) Add item   12) Reduce price   13) Create combo\n"
        " 0) Check out and leave\n";

    try {
        for (;;) {
            Department* here = me->department();
            std::cout << "\n[" << (here ? here->name() : std::string("Lobby")) << " | cart "
                      << money(me->shoppingCart().total()) << " | " << me->notifications().size()
                      << " notification(s)]" << menu;
            int choice = -1;
            try {
                choice = askInt("> ");
                if (choice == 0) break;
                if (choice >= 3 && choice != 7 && choice != 10 && !here)
                    throw std::logic_error("Enter a department first (option 2).");

                switch (choice) {
                    case 1:
                        for (Department* d : store.departments())
                            std::cout << "  [" << d->departmentID() << "] " << d->name() << "\n";
                        break;
                    case 2:
                        store.enterDepartment(me, askInt("Department #: "));
                        browse(*me->department());
                        break;
                    case 3: browse(*here); break;
                    case 4:
                    case 5: {
                        auto p = here->findProduct(askInt("Item or combo #: "));
                        if (!p) throw std::invalid_argument("Not in this department.");
                        if (choice == 4) me->shoppingCart().addItem(p); else me->wishList().addItem(p);
                        std::cout << "  Added " << p->name() << ".\n";
                        break;
                    }
                    case 6:
                        showList("Cart", me->shoppingCart());
                        std::cout << (me->shoppingCart().removeItem(askInt("Remove #: ")) ? "  Removed.\n" : "  Not in cart.\n");
                        break;
                    case 7:
                        showList("Cart", me->shoppingCart());
                        std::cout << "  Total: " << money(me->shoppingCart().total()) << "\n";
                        showList("Wish list", me->wishList());
                        break;
                    case 8:
                        here->addObserver(me);
                        std::cout << "  You'll hear about new items in " << here->name() << ".\n";
                        break;
                    case 9:
                        here->watchItem(askInt("Item #: "), me);
                        std::cout << "  Watching for price drops.\n";
                        break;
                    case 10:
                        if (me->notifications().empty()) std::cout << "  None.\n";
                        for (const auto& n : me->notifications()) std::cout << "  * " << n << "\n";
                        me->clearNotifications();
                        break;
                    case 11: {
                        std::string itemName = ask("Name: ");
                        auto item = here->addItem(itemName, askPrice("Price: "));
                        std::cout << "  Added #" << item->id() << ".\n";
                        break;
                    }
                    case 12: {
                        int id = askInt("Item #: ");
                        here->reducePrice(id, askPrice("New lower price: "));
                        std::cout << "  Price reduced.\n";
                        break;
                    }
                    case 13: {
                        std::string comboName = ask("Combo name: ");
                        std::istringstream ids(ask("Item/combo #s (space separated): "));
                        std::vector<int> list;
                        for (int id; ids >> id;) list.push_back(id);
                        showProduct(*here->createCombo(comboName, list));
                        break;
                    }
                    default: std::cout << "  Unknown option.\n";
                }
            } catch (const std::runtime_error&) {
                throw;  // input closed
            } catch (const std::exception& e) {
                std::cout << "  ! " << e.what() << "\n";
            }
        }
    } catch (const std::runtime_error&) {
        // stdin closed: fall through to checkout
    }

    Receipt r = store.exit(*me);
    std::cout << "\nReceipt for " << r.customerName << "\n";
    for (const auto& [desc, price] : r.lines) std::cout << "  " << desc << "  " << money(price) << "\n";
    std::cout << "  Total: " << money(r.total) << "\nThanks for shopping!\n";
}
