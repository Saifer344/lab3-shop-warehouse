#pragma once
#include <memory>
#include <string>
#include <vector>
#include <iostream>
#include "Command.h"
#include "ShopMediator.h"
#include "ProductFactory.h"

using namespace std;

class ShopFacade {
private:
    ShopMediator& mediator_;
    SmartphoneFactory smartphoneFactory_;
    LaptopFactory laptopFactory_;
    TShirtFactory tshirtFactory_;
    JacketFactory jacketFactory_;
    MilkFactory milkFactory_;
    BreadFactory breadFactory_;

public:
    explicit ShopFacade(ShopMediator& mediator)
        : mediator_(mediator) {}

    ShopMediator& getMediator() { return mediator_; }

    void execute(unique_ptr<Command> cmd) {
        if (!cmd) {
            throw invalid_argument("Command cannot be null");
        }
        cout << "[Facade] Executing: " << cmd->getDescription() << endl;
        cmd->execute();
    }

    unique_ptr<Product> createProductByType(
        const string& type,
        int id,
        const string& name,
        const Price& price,
        const Quantity& qty,
        const Weight& weight) {
        if (type == "Smartphone" || type == "smartphone") {
            return smartphoneFactory_.createProduct(id, name, price, qty, weight);
        }
        if (type == "Laptop" || type == "laptop") {
            return laptopFactory_.createProduct(id, name, price, qty, weight);
        }
        if (type == "TShirt" || type == "tshirt" || type == "T-shirt") {
            return tshirtFactory_.createProduct(id, name, price, qty, weight);
        }
        if (type == "Jacket" || type == "jacket") {
            return jacketFactory_.createProduct(id, name, price, qty, weight);
        }
        if (type == "Milk" || type == "milk") {
            return milkFactory_.createProduct(id, name, price, qty, weight);
        }
        if (type == "Bread" || type == "bread") {
            return breadFactory_.createProduct(id, name, price, qty, weight);
        }
        throw invalid_argument("Unknown product type: " + type +
            " (Smartphone/Laptop/TShirt/Jacket/Milk/Bread)");
    }
};
