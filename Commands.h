#pragma once
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>
#include <iostream>
#include "Command.h"
#include "ShopFacade.h"
#include "ShopMediator.h"
#include "Price.h"
#include "Quantity.h"
#include "Weight.h"

using namespace std;

class AddProductCommand : public Command {
private:
    ShopFacade& facade_;
    string type_;
    int id_;
    string name_;
    Price price_;
    Quantity qty_;
    Weight weight_;

public:
    AddProductCommand(ShopFacade& facade,
                      const string& type,
                      int id,
                      const string& name,
                      const Price& price,
                      const Quantity& qty,
                      const Weight& weight)
        : facade_(facade), type_(type), id_(id), name_(name),
          price_(price), qty_(qty), weight_(weight) {}

    void execute() override {
        auto product = facade_.createProductByType(type_, id_, name_, price_, qty_, weight_);
        facade_.getMediator().addProduct(move(product));
        cout << "Product added: " << type_ << " \"" << name_ << "\" id=" << id_ << endl;
    }

    string getDescription() const override {
        return "AddProduct " + type_ + " id=" + to_string(id_);
    }
};

class ChangePriceCommand : public Command {
private:
    ShopMediator& mediator_;
    int productId_;
    Price newPrice_;

public:
    ChangePriceCommand(ShopMediator& mediator, int productId, const Price& newPrice)
        : mediator_(mediator), productId_(productId), newPrice_(newPrice) {}

    void execute() override {
        mediator_.changePrice(productId_, newPrice_);
        cout << "Price of product " << productId_ << " changed to "
             << newPrice_.getValue() << " kopecks" << endl;
    }

    string getDescription() const override {
        return "ChangePrice id=" + to_string(productId_);
    }
};

class ChangeQuantityCommand : public Command {
private:
    ShopMediator& mediator_;
    int productId_;
    int delta_;

public:
    ChangeQuantityCommand(ShopMediator& mediator, int productId, int delta)
        : mediator_(mediator), productId_(productId), delta_(delta) {}

    void execute() override {
        mediator_.changeQuantity(productId_, delta_);
        cout << "Quantity of product " << productId_ << " changed by " << delta_ << endl;
    }

    string getDescription() const override {
        return "ChangeQuantity id=" + to_string(productId_) + " delta=" + to_string(delta_);
    }
};

class TransferProductCommand : public Command {
private:
    ShopMediator& mediator_;
    int productId_;
    bool toSecond_;

public:
    TransferProductCommand(ShopMediator& mediator, int productId, bool toSecond)
        : mediator_(mediator), productId_(productId), toSecond_(toSecond) {}

    void execute() override {
        mediator_.transferProduct(productId_, toSecond_);
        cout << "Product " << productId_ << " transferred "
             << (toSecond_ ? "to second warehouse" : "to main warehouse") << endl;
    }

    string getDescription() const override {
        return "TransferProduct id=" + to_string(productId_);
    }
};

class RemoveProductCommand : public Command {
private:
    ShopMediator& mediator_;
    int productId_;

public:
    RemoveProductCommand(ShopMediator& mediator, int productId)
        : mediator_(mediator), productId_(productId) {}

    void execute() override {
        mediator_.removeProduct(productId_);
        cout << "Product " << productId_ << " removed from warehouse" << endl;
    }

    string getDescription() const override {
        return "RemoveProduct id=" + to_string(productId_);
    }
};

class CreateOrderCommand : public Command {
private:
    ShopMediator& mediator_;
    string clientName_;
    vector<pair<int, int>> items_;
    string deliveryType_;
    int percentDiscount_;
    int cashbackPercent_;
    bool freeDelivery_;

public:
    CreateOrderCommand(ShopMediator& mediator,
                       const string& clientName,
                       const vector<pair<int, int>>& items,
                       const string& deliveryType,
                       int percentDiscount = 0,
                       int cashbackPercent = 0,
                       bool freeDelivery = false)
        : mediator_(mediator),
          clientName_(clientName),
          items_(items),
          deliveryType_(deliveryType),
          percentDiscount_(percentDiscount),
          cashbackPercent_(cashbackPercent),
          freeDelivery_(freeDelivery) {}

    void execute() override {
        Order& order = mediator_.createOrder(
            clientName_, items_, deliveryType_,
            percentDiscount_, cashbackPercent_, freeDelivery_);
        cout << "Order #" << order.getId() << " created for " << clientName_ << endl;
        order.recalculateDiscounts();
        order.show();
    }

    string getDescription() const override {
        return "CreateOrder client=" + clientName_;
    }
};

class PayOrderCommand : public Command {
private:
    ShopMediator& mediator_;
    int orderId_;

public:
    PayOrderCommand(ShopMediator& mediator, int orderId)
        : mediator_(mediator), orderId_(orderId) {}

    void execute() override {
        mediator_.payOrder(orderId_);
        cout << "Order #" << orderId_ << " paid successfully" << endl;
    }

    string getDescription() const override {
        return "PayOrder id=" + to_string(orderId_);
    }
};

class ShipOrderCommand : public Command {
private:
    ShopMediator& mediator_;
    int orderId_;

public:
    ShipOrderCommand(ShopMediator& mediator, int orderId)
        : mediator_(mediator), orderId_(orderId) {}

    void execute() override {
        mediator_.shipOrder(orderId_);
        cout << "Order #" << orderId_ << " shipped" << endl;
    }

    string getDescription() const override {
        return "ShipOrder id=" + to_string(orderId_);
    }
};

class CancelOrderCommand : public Command {
private:
    ShopMediator& mediator_;
    int orderId_;

public:
    CancelOrderCommand(ShopMediator& mediator, int orderId)
        : mediator_(mediator), orderId_(orderId) {}

    void execute() override {
        mediator_.cancelOrder(orderId_);
        cout << "Order #" << orderId_ << " cancelled, stock restored if needed" << endl;
    }

    string getDescription() const override {
        return "CancelOrder id=" + to_string(orderId_);
    }
};

class ShowProductsCommand : public Command {
private:
    ShopMediator& mediator_;

public:
    explicit ShowProductsCommand(ShopMediator& mediator) : mediator_(mediator) {}

    void execute() override {
        mediator_.showProducts();
    }

    string getDescription() const override {
        return "ShowProducts";
    }
};

class ShowOrdersCommand : public Command {
private:
    ShopMediator& mediator_;

public:
    explicit ShowOrdersCommand(ShopMediator& mediator) : mediator_(mediator) {}

    void execute() override {
        mediator_.showOrders();
    }

    string getDescription() const override {
        return "ShowOrders";
    }
};

class ShowStatisticsCommand : public Command {
private:
    ShopMediator& mediator_;

public:
    explicit ShowStatisticsCommand(ShopMediator& mediator) : mediator_(mediator) {}

    void execute() override {
        mediator_.showStatistics();
    }

    string getDescription() const override {
        return "ShowStatistics";
    }
};

class HelpCommand : public Command {
public:
    void execute() override {
        cout << "=== Available commands ===" << endl;
        cout << "help" << endl;
        cout << "show products" << endl;
        cout << "show orders" << endl;
        cout << "show statistics" << endl;
        cout << "add product <Type> <name> <price_rub> <qty> <weight_kg>" << endl;
        cout << "  Types: Smartphone Laptop TShirt Jacket Milk Bread" << endl;
        cout << "  Example: add product Smartphone Samsung 500.00 10 0.2" << endl;
        cout << "  Price is in rubles (converted to kopecks *100)" << endl;
        cout << "change price <productId> <price_rub>" << endl;
        cout << "change qty <productId> <delta>" << endl;
        cout << "transfer <productId> <to_second|to_main>" << endl;
        cout << "remove product <productId>" << endl;
        cout << "create order <client> <id1>:<qty1> [id2:qty2 ...] <delivery> [percent=N] [cashback=N] [free]" << endl;
        cout << "  delivery: courier | post | pickup" << endl;
        cout << "  Example: create order Ivan 1:1 2:1 courier percent=10" << endl;
        cout << "pay <orderId>" << endl;
        cout << "ship <orderId>" << endl;
        cout << "cancel <orderId>" << endl;
        cout << "exit / quit" << endl;
        cout << "==========================" << endl;
    }

    string getDescription() const override {
        return "Help";
    }
};
