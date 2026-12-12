#pragma once
#include <memory>
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>
#include <cctype>
#include <algorithm>
#include "Command.h"
#include "Commands.h"
#include "ShopFacade.h"
#include "ShopMediator.h"
#include "Price.h"
#include "Quantity.h"
#include "Weight.h"

using namespace std;

inline vector<string> tokenize(const string& line) {
    vector<string> tokens;
    string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            inQuotes = !inQuotes;
            continue;
        }
        if (!inQuotes && isspace(static_cast<unsigned char>(c))) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
            continue;
        }
        current += c;
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

inline string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return s;
}

inline Price parsePriceRubles(const string& s) {
    size_t pos = s.find('.');
    int rubles = 0;
    int kopecks = 0;
    if (pos == string::npos) {
        rubles = stoi(s);
    } else {
        rubles = stoi(s.substr(0, pos));
        string frac = s.substr(pos + 1);
        if (frac.size() == 1) frac += "0";
        if (frac.size() > 2) frac = frac.substr(0, 2);
        kopecks = stoi(frac);
    }
    if (rubles < 0 || kopecks < 0) {
        throw invalid_argument("Price cannot be negative");
    }
    return Price(rubles * 100 + kopecks);
}

class InputHandler {
protected:
    unique_ptr<InputHandler> next_;

public:
    virtual ~InputHandler() = default;

    void setNext(unique_ptr<InputHandler> next) {
        next_ = move(next);
    }

    virtual unique_ptr<Command> handle(const vector<string>& tokens,
                                       ShopFacade& facade) {
        if (next_) {
            return next_->handle(tokens, facade);
        }
        return nullptr;
    }
};

class InfoHandler : public InputHandler {
public:
    unique_ptr<Command> handle(const vector<string>& tokens,
                               ShopFacade& facade) override {
        if (tokens.empty()) {
            return InputHandler::handle(tokens, facade);
        }

        string cmd = toLower(tokens[0]);

        if (cmd == "help") {
            return make_unique<HelpCommand>();
        }

        if (cmd == "show") {
            if (tokens.size() < 2) {
                throw invalid_argument("Invalid arguments for command 'show': expected products|orders|statistics");
            }
            string what = toLower(tokens[1]);
            if (what == "products" || what == "product") {
                return make_unique<ShowProductsCommand>(facade.getMediator());
            }
            if (what == "orders" || what == "order") {
                return make_unique<ShowOrdersCommand>(facade.getMediator());
            }
            if (what == "statistics" || what == "stats") {
                return make_unique<ShowStatisticsCommand>(facade.getMediator());
            }
            throw invalid_argument("Invalid arguments for command 'show': unknown target '" + tokens[1] + "'");
        }

        return InputHandler::handle(tokens, facade);
    }
};

class ProductHandler : public InputHandler {
public:
    unique_ptr<Command> handle(const vector<string>& tokens,
                               ShopFacade& facade) override {
        if (tokens.empty()) {
            return InputHandler::handle(tokens, facade);
        }

        string cmd = toLower(tokens[0]);

        if (cmd == "add") {
            if (tokens.size() < 2 || toLower(tokens[1]) != "product") {
                return InputHandler::handle(tokens, facade);
            }
            try {
                if (tokens.size() < 7) {
                    throw invalid_argument("expected: add product <Type> <name> <price_rub> <qty> <weight_kg>");
                }
                string type = tokens[2];
                string name = tokens[3];
                Price price = parsePriceRubles(tokens[4]);
                int qty = stoi(tokens[5]);
                double weight = stod(tokens[6]);
                if (qty < 0) throw invalid_argument("quantity cannot be negative");
                if (weight < 0) throw invalid_argument("weight cannot be negative");
                static int nextDemoId = 100;
                int id = nextDemoId++;
                return make_unique<AddProductCommand>(
                    facade, type, id, name, price, Quantity(qty), Weight(weight));
            } catch (const invalid_argument& e) {
                throw invalid_argument(string("Invalid arguments for command 'add product': ") + e.what());
            } catch (const exception&) {
                throw invalid_argument("Invalid arguments for command 'add product': bad number format");
            }
        }

        if (cmd == "change") {
            if (tokens.size() < 2) {
                return InputHandler::handle(tokens, facade);
            }
            string sub = toLower(tokens[1]);
            if (sub == "price") {
                try {
                    if (tokens.size() < 4) {
                        throw invalid_argument("expected: change price <productId> <price_rub>");
                    }
                    int id = stoi(tokens[2]);
                    Price price = parsePriceRubles(tokens[3]);
                    return make_unique<ChangePriceCommand>(facade.getMediator(), id, price);
                } catch (const exception& e) {
                    throw invalid_argument(string("Invalid arguments for command 'change price': ") + e.what());
                }
            }
            if (sub == "qty" || sub == "quantity") {
                try {
                    if (tokens.size() < 4) {
                        throw invalid_argument("expected: change qty <productId> <delta>");
                    }
                    int id = stoi(tokens[2]);
                    int delta = stoi(tokens[3]);
                    return make_unique<ChangeQuantityCommand>(facade.getMediator(), id, delta);
                } catch (const exception& e) {
                    throw invalid_argument(string("Invalid arguments for command 'change qty': ") + e.what());
                }
            }
            return InputHandler::handle(tokens, facade);
        }

        if (cmd == "transfer") {
            try {
                if (tokens.size() < 3) {
                    throw invalid_argument("expected: transfer <productId> to_second|to_main");
                }
                int id = stoi(tokens[1]);
                string dir = toLower(tokens[2]);
                bool toSecond = (dir == "to_second" || dir == "second");
                if (!toSecond && dir != "to_main" && dir != "main") {
                    throw invalid_argument("direction must be to_second or to_main");
                }
                return make_unique<TransferProductCommand>(facade.getMediator(), id, toSecond);
            } catch (const exception& e) {
                throw invalid_argument(string("Invalid arguments for command 'transfer': ") + e.what());
            }
        }

        if (cmd == "remove") {
            if (tokens.size() < 2 || toLower(tokens[1]) != "product") {
                return InputHandler::handle(tokens, facade);
            }
            try {
                if (tokens.size() < 3) {
                    throw invalid_argument("expected: remove product <productId>");
                }
                int id = stoi(tokens[2]);
                return make_unique<RemoveProductCommand>(facade.getMediator(), id);
            } catch (const exception& e) {
                throw invalid_argument(string("Invalid arguments for command 'remove product': ") + e.what());
            }
        }

        return InputHandler::handle(tokens, facade);
    }
};

class OrderHandler : public InputHandler {
public:
    unique_ptr<Command> handle(const vector<string>& tokens,
                               ShopFacade& facade) override {
        if (tokens.empty()) {
            return InputHandler::handle(tokens, facade);
        }

        string cmd = toLower(tokens[0]);

        if (cmd == "create") {
            if (tokens.size() < 2 || toLower(tokens[1]) != "order") {
                return InputHandler::handle(tokens, facade);
            }
            try {
                if (tokens.size() < 5) {
                    throw invalid_argument(
                        "expected: create order <client> <id:qty> [id:qty ...] <delivery> [percent=N] [cashback=N] [free]");
                }

                string client = tokens[2];
                vector<pair<int, int>> items;
                string delivery;
                int percent = 0;
                int cashback = 0;
                bool freeDel = false;

                size_t i = 3;
                for (; i < tokens.size(); ++i) {
                    const string& t = tokens[i];
                    size_t colon = t.find(':');
                    if (colon == string::npos) {
                        break;
                    }
                    int pid = stoi(t.substr(0, colon));
                    int qty = stoi(t.substr(colon + 1));
                    items.emplace_back(pid, qty);
                }

                if (items.empty()) {
                    throw invalid_argument("at least one productId:qty required");
                }
                if (i >= tokens.size()) {
                    throw invalid_argument("delivery type required (courier/post/pickup)");
                }

                delivery = toLower(tokens[i++]);
                if (delivery != "courier" && delivery != "post" && delivery != "pickup") {
                    throw invalid_argument("unknown delivery: " + delivery);
                }

                for (; i < tokens.size(); ++i) {
                    string opt = tokens[i];
                    string lower = toLower(opt);
                    if (lower == "free") {
                        freeDel = true;
                    } else if (lower.find("percent=") == 0) {
                        percent = stoi(opt.substr(8));
                    } else if (lower.find("cashback=") == 0) {
                        cashback = stoi(opt.substr(9));
                    } else {
                        throw invalid_argument("unknown option: " + opt);
                    }
                }

                return make_unique<CreateOrderCommand>(
                    facade.getMediator(), client, items, delivery,
                    percent, cashback, freeDel);
            } catch (const exception& e) {
                throw invalid_argument(string("Invalid arguments for command 'create order': ") + e.what());
            }
        }

        if (cmd == "pay") {
            try {
                if (tokens.size() < 2) {
                    throw invalid_argument("expected: pay <orderId>");
                }
                int id = stoi(tokens[1]);
                return make_unique<PayOrderCommand>(facade.getMediator(), id);
            } catch (const invalid_argument& e) {
                throw invalid_argument(string("Invalid arguments for command 'pay': ") + e.what());
            } catch (const exception&) {
                throw invalid_argument("Invalid arguments for command 'pay': bad order id");
            }
        }

        if (cmd == "ship") {
            try {
                if (tokens.size() < 2) {
                    throw invalid_argument("expected: ship <orderId>");
                }
                int id = stoi(tokens[1]);
                return make_unique<ShipOrderCommand>(facade.getMediator(), id);
            } catch (const invalid_argument& e) {
                throw invalid_argument(string("Invalid arguments for command 'ship': ") + e.what());
            } catch (const exception&) {
                throw invalid_argument("Invalid arguments for command 'ship': bad order id");
            }
        }

        if (cmd == "cancel") {
            try {
                if (tokens.size() < 2) {
                    throw invalid_argument("expected: cancel <orderId>");
                }
                int id = stoi(tokens[1]);
                return make_unique<CancelOrderCommand>(facade.getMediator(), id);
            } catch (const invalid_argument& e) {
                throw invalid_argument(string("Invalid arguments for command 'cancel': ") + e.what());
            } catch (const exception&) {
                throw invalid_argument("Invalid arguments for command 'cancel': bad order id");
            }
        }

        return InputHandler::handle(tokens, facade);
    }
};

inline unique_ptr<InputHandler> buildHandlerChain() {
    auto info = make_unique<InfoHandler>();
    auto product = make_unique<ProductHandler>();
    auto order = make_unique<OrderHandler>();

    product->setNext(move(order));
    info->setNext(move(product));
    return info;
}
