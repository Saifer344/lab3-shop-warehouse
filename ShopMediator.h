#pragma once
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>
#include <iostream>
#include "Warehouse.h"
#include "OrderManager.h"
#include "Order.h"
#include "OrderItem.h"
#include "Delivery.h"
#include "DeliveryProxy.h"
#include "CourierDelivery.h"
#include "PostDelivery.h"
#include "PickupDelivery.h"
#include "Discount.h"
#include "PercentageDiscount.h"
#include "CashbackDiscount.h"
#include "FreeDeliveryDiscount.h"
#include "GiftDiscount.h"
#include "ProductFactory.h"
#include "Price.h"
#include "Quantity.h"
#include "Weight.h"

using namespace std;

class ShopMediator {
private:
    Warehouse& mainWarehouse_;
    Warehouse* secondWarehouse_;
    OrderManager& orderManager_;

    unique_ptr<Delivery> createDelivery(const string& type) {
        if (type == "courier") {
            return make_unique<DeliveryProxy>(make_unique<CourierDelivery>());
        }
        if (type == "post") {
            return make_unique<DeliveryProxy>(make_unique<PostDelivery>());
        }
        if (type == "pickup") {
            return make_unique<DeliveryProxy>(make_unique<PickupDelivery>());
        }
        throw invalid_argument("Unknown delivery type: " + type + " (use courier/post/pickup)");
    }

public:
    ShopMediator(Warehouse& mainWh, OrderManager& om, Warehouse* secondWh = nullptr)
        : mainWarehouse_(mainWh),
          secondWarehouse_(secondWh),
          orderManager_(om) {}

    Warehouse& getMainWarehouse() { return mainWarehouse_; }
    Warehouse* getSecondWarehouse() { return secondWarehouse_; }
    OrderManager& getOrderManager() { return orderManager_; }

    void addProduct(unique_ptr<Product> product) {
        mainWarehouse_.addProduct(move(product));
    }

    void changePrice(int productId, const Price& newPrice) {
        Product* p = mainWarehouse_.findById(productId);
        if (!p) {
            throw runtime_error("Product not found: id=" + to_string(productId));
        }
        p->setPrice(newPrice);
    }

    void changeQuantity(int productId, int delta) {
        Product* p = mainWarehouse_.findById(productId);
        if (!p) {
            throw runtime_error("Product not found: id=" + to_string(productId));
        }
        p->changeQuantity(delta);
    }

    void transferProduct(int productId, bool toSecond) {
        if (!secondWarehouse_) {
            throw runtime_error("Second warehouse is not configured");
        }
        if (toSecond) {
            mainWarehouse_.transferById(productId, *secondWarehouse_);
        } else {
            secondWarehouse_->transferById(productId, mainWarehouse_);
        }
    }

    void removeProduct(int productId) {
        if (!mainWarehouse_.removeById(productId)) {
            throw runtime_error("Product not found or cannot remove: id=" + to_string(productId));
        }
    }

    Order& createOrder(const string& clientName,
                       const vector<pair<int, int>>& items,
                       const string& deliveryType,
                       int percentDiscount = 0,
                       int cashbackPercent = 0,
                       bool freeDelivery = false) {
        if (items.empty()) {
            throw invalid_argument("Order must contain at least one item");
        }

        vector<Product*> products;
        vector<int> qtys;
        for (const auto& pr : items) {
            int id = pr.first;
            int qty = pr.second;
            if (qty <= 0) {
                throw invalid_argument("Quantity must be positive for product " + to_string(id));
            }
            Product* p = mainWarehouse_.findById(id);
            if (!p) {
                throw runtime_error("Product not found: id=" + to_string(id));
            }
            if (p->getQuantity().getValue() < qty) {
                throw runtime_error(
                    "Not enough stock for product id=" + to_string(id) +
                    " (need " + to_string(qty) + ", available " +
                    to_string(p->getQuantity().getValue()) + ")");
            }
            products.push_back(p);
            qtys.push_back(qty);
        }

        Order& order = orderManager_.createOrder(clientName);

        for (size_t i = 0; i < products.size(); ++i) {
            Product* p = products[i];
            int qty = qtys[i];
            order.addItem(OrderItem(
                p->getId(),
                p->getName(),
                p->getPrice(),
                p->getWeight(),
                Quantity(qty)));
            p->changeQuantity(-qty);
        }

        order.setDelivery(createDelivery(deliveryType));

        if (percentDiscount > 0) {
            order.applyDiscount(make_unique<PercentageDiscount>(percentDiscount));
        }
        if (cashbackPercent > 0) {
            order.applyDiscount(make_unique<CashbackDiscount>(cashbackPercent));
        }
        if (freeDelivery) {
            order.applyDiscount(make_unique<FreeDeliveryDiscount>());
        }

        order.recalculateDiscounts();
        return order;
    }

    void payOrder(int orderId) {
        Order* order = orderManager_.findById(orderId);
        if (!order) {
            throw runtime_error("Order not found: id=" + to_string(orderId));
        }
        order->pay();
    }

    void shipOrder(int orderId) {
        Order* order = orderManager_.findById(orderId);
        if (!order) {
            throw runtime_error("Order not found: id=" + to_string(orderId));
        }
        if (order->getStatus() != OrderStatus::Paid) {
            throw logic_error("Only Paid order can be shipped");
        }
        if (order->getDelivery()) {
            try {
                order->getDelivery()->getCost(*order);
            } catch (const exception& e) {
                throw runtime_error(string("Cannot ship: delivery unavailable - ") + e.what());
            }
        }
        order->ship();
    }

    void cancelOrder(int orderId) {
        Order* order = orderManager_.findById(orderId);
        if (!order) {
            throw runtime_error("Order not found: id=" + to_string(orderId));
        }
        OrderStatus st = order->getStatus();
        if (st == OrderStatus::Shipped || st == OrderStatus::Delivered) {
            throw logic_error("Cannot cancel after shipping");
        }
        if (st == OrderStatus::Cancelled) {
            throw logic_error("Order already cancelled");
        }

        if (st == OrderStatus::Pending || st == OrderStatus::Paid) {
            for (const auto& item : order->getItems()) {
                Product* p = mainWarehouse_.findById(item.getProductId());
                if (p) {
                    p->changeQuantity(item.getQuantity().getValue());
                }
            }
        }

        order->cancel();
    }

    void showProducts() const {
        cout << "===== Main Warehouse =====" << endl;
        for (auto it = mainWarehouse_.begin(); it != mainWarehouse_.end(); ++it) {
            it->show();
        }
        cout << "Size: " << mainWarehouse_.getSize()
             << " / " << mainWarehouse_.getMaxSize() << endl;
        if (secondWarehouse_) {
            cout << "===== Second Warehouse =====" << endl;
            for (auto it = secondWarehouse_->begin(); it != secondWarehouse_->end(); ++it) {
                it->show();
            }
            cout << "Size: " << secondWarehouse_->getSize()
                 << " / " << secondWarehouse_->getMaxSize() << endl;
        }
    }

    void showOrders() const {
        orderManager_.showAllOrders();
    }

    void showStatistics() const {
        orderManager_.showStatistics();
    }
};
