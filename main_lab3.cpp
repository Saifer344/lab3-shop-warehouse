#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>

#include "Warehouse.h"
#include "OrderManager.h"
#include "ShopMediator.h"
#include "ShopFacade.h"
#include "InputHandlers.h"
#include "Commands.h"
#include "ProductFactory.h"
#include "Order.h"
#include "OrderItem.h"
#include "DeliveryProxy.h"
#include "CourierDelivery.h"
#include "PostDelivery.h"
#include "PickupDelivery.h"
#include "PercentageDiscount.h"
#include "CashbackDiscount.h"
#include "FreeDeliveryDiscount.h"
#include "GiftDiscount.h"
#include "OrderObserver.h"
#include "OrderStatus.h"

using namespace std;

class ConsoleOrderLogger : public OrderObserver {
public:
    void onStatusChanged(const Order& order,
                         OrderStatus oldStatus,
                         OrderStatus newStatus) override {
        cout << "[ConsoleLogger] Order #" << order.getId()
             << " (" << order.getClientName() << "): "
             << orderStatusToString(oldStatus) << " -> "
             << orderStatusToString(newStatus) << endl;
    }
};

void runInteractive(ShopFacade& facade, InputHandler& chain) {
    cout << endl << "=== Interactive mode (type 'help' or 'exit') ===" << endl;
    string line;
    while (true) {
        cout << "> ";
        if (!getline(cin, line)) {
            break;
        }
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == string::npos) continue;
        size_t end = line.find_last_not_of(" \t\r\n");
        line = line.substr(start, end - start + 1);

        if (line.empty()) continue;
        string lower = line;
        for (auto& c : lower) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        if (lower == "exit" || lower == "quit") {
            cout << "Bye." << endl;
            break;
        }

        try {
            auto tokens = tokenize(line);
            auto cmd = chain.handle(tokens, facade);
            if (!cmd) {
                cout << "Unknown command. Type 'help' for list." << endl;
                continue;
            }
            facade.execute(move(cmd));
        } catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }
}

void demoLab1AndLab2Preserved() {
    cout << "=== DEMO: preserved Lab1/Lab2 behaviour ===" << endl;

    SmartphoneFactory smartphoneFactory;
    LaptopFactory laptopFactory;
    TShirtFactory tshirtFactory;
    MilkFactory milkFactory;
    BreadFactory breadFactory;

    Warehouse warehouse(20);
    warehouse.addProduct(smartphoneFactory.createProduct(
        1, "Samsung", Price(50000), Quantity(10), Weight(0.2)));
    warehouse.addProduct(laptopFactory.createProduct(
        2, "Lenovo", Price(80000), Quantity(5), Weight(2.5)));
    warehouse.addProduct(tshirtFactory.createProduct(
        3, "Nike T-shirt", Price(3000), Quantity(20), Weight(0.3)));
    warehouse.addProduct(milkFactory.createProduct(
        5, "Milk", Price(100), Quantity(50), Weight(1.0)));
    warehouse.addProduct(breadFactory.createProduct(
        6, "Bread", Price(80), Quantity(30), Weight(0.5)));

    cout << "Warehouse content via iterator:" << endl;
    for (auto it = warehouse.begin(); it != warehouse.end(); ++it) {
        it->show();
    }
    cout << endl;

    OrderManager tmpManager(5);
    Order& o = tmpManager.createOrder("Demo");
    Product* phone = warehouse.findById(1);
    o.addItem(OrderItem(phone->getId(), phone->getName(),
                        phone->getPrice(), phone->getWeight(), Quantity(1)));

    auto courier = make_unique<CourierDelivery>();
    DeliveryProxy proxy(move(courier));
    try {
        Price c1 = proxy.getCost(o);
        cout << "Proxy first cost: " << c1.getValue() << endl;
        Price c2 = proxy.getCost(o);
        cout << "Proxy second cost (cache): " << c2.getValue() << endl;
    } catch (const exception& e) {
        cout << "Proxy error: " << e.what() << endl;
    }
    cout << "Lab1/Lab2 demo finished." << endl << endl;
}

void runAcceptanceScenarios(ShopFacade& facade, ShopMediator& mediator) {
    cout << "=== ACCEPTANCE SCENARIOS (Lab3) ===" << endl << endl;

    cout << "--- Scenario A: stock limit ---" << endl;
    try {
        vector<pair<int, int>> itemsA = {{1, 2}};
        mediator.createOrder("ClientA", itemsA, "courier", 0, 0, false);
        cout << "Order A created, stock of #1 should be 8 now" << endl;
        mediator.showProducts();

        try {
            vector<pair<int, int>> itemsFail = {{1, 9}};
            mediator.createOrder("ClientFail", itemsFail, "pickup");
            cout << "ERROR: should have failed" << endl;
        } catch (const exception& e) {
            cout << "Expected reject: " << e.what() << endl;
        }
        cout << "Stock after failed attempt (must stay 8):" << endl;
        mediator.showProducts();
    } catch (const exception& e) {
        cout << "Scenario A error: " << e.what() << endl;
    }
    cout << endl;

    cout << "--- Scenario B: price snapshot + pay ---" << endl;
    try {
        vector<pair<int, int>> itemsB = {{1, 1}};
        Order& ordB = mediator.createOrder("ClientB", itemsB, "courier", 10, 0, false);
        int totalBefore = ordB.getTotal().getValue();
        cout << "Order B total before pay: " << totalBefore << endl;
        mediator.payOrder(ordB.getId());
        cout << "Paid. Now change catalog price of product 1 to 1 kopeck" << endl;
        mediator.changePrice(1, Price(1));
        cout << "Order B total after catalog change: " << ordB.getTotal().getValue()
             << " (must remain " << totalBefore << ")" << endl;

        try {
            mediator.payOrder(ordB.getId());
        } catch (const exception& e) {
            cout << "Second pay blocked: " << e.what() << endl;
        }
    } catch (const exception& e) {
        cout << "Scenario B error: " << e.what() << endl;
    }
    cout << endl;

    cout << "--- Scenario C: cancel restores stock ---" << endl;
    try {
        Product* p = mediator.getMainWarehouse().findById(2);
        int before = p ? p->getQuantity().getValue() : -1;
        cout << "Laptop stock before: " << before << endl;

        vector<pair<int, int>> itemsC = {{2, 1}};
        Order& ordC = mediator.createOrder("ClientC", itemsC, "pickup");
        int afterCreate = mediator.getMainWarehouse().findById(2)->getQuantity().getValue();
        cout << "After create: " << afterCreate << endl;

        mediator.cancelOrder(ordC.getId());
        int afterCancel = mediator.getMainWarehouse().findById(2)->getQuantity().getValue();
        cout << "After cancel: " << afterCancel << " (must equal before=" << before << ")" << endl;

        try {
            mediator.cancelOrder(ordC.getId());
        } catch (const exception& e) {
            cout << "Second cancel blocked: " << e.what() << endl;
        }
    } catch (const exception& e) {
        cout << "Scenario C error: " << e.what() << endl;
    }
    cout << endl;

    cout << "--- Scenario D: heavy order + delivery check ---" << endl;
    try {
        vector<pair<int, int>> heavy = {{5, 25}};
        Order& heavyOrd = mediator.createOrder("HeavyClient", heavy, "courier");
        cout << "Heavy order created (weight=" << heavyOrd.getTotalWeight().getValue() << ")" << endl;
        try {
            mediator.payOrder(heavyOrd.getId());
            mediator.shipOrder(heavyOrd.getId());
            cout << "ERROR: ship should have failed" << endl;
        } catch (const exception& e) {
            cout << "Ship correctly rejected: " << e.what() << endl;
        }
        mediator.cancelOrder(heavyOrd.getId());
    } catch (const exception& e) {
        cout << "Scenario D error: " << e.what() << endl;
    }
    cout << endl;

    cout << "--- Scenario E: multi-item atomicity ---" << endl;
    try {
        int stock3 = mediator.getMainWarehouse().findById(3)->getQuantity().getValue();
        int stock6 = mediator.getMainWarehouse().findById(6)->getQuantity().getValue();
        cout << "Before: TShirt=" << stock3 << " Bread=" << stock6 << endl;
        try {
            vector<pair<int, int>> multi = {{3, 15}, {6, 40}};
            mediator.createOrder("MultiFail", multi, "pickup");
            cout << "ERROR: should fail" << endl;
        } catch (const exception& e) {
            cout << "Expected: " << e.what() << endl;
        }
        int after3 = mediator.getMainWarehouse().findById(3)->getQuantity().getValue();
        int after6 = mediator.getMainWarehouse().findById(6)->getQuantity().getValue();
        cout << "After failed multi: TShirt=" << after3 << " Bread=" << after6
             << " (unchanged)" << endl;
    } catch (const exception& e) {
        cout << "Scenario E error: " << e.what() << endl;
    }
    cout << endl;

    cout << "--- Scenario F: ship before pay ---" << endl;
    try {
        vector<pair<int, int>> itemsF = {{3, 1}};
        Order& ordF = mediator.createOrder("ShipEarly", itemsF, "pickup");
        try {
            mediator.shipOrder(ordF.getId());
            cout << "ERROR: ship before pay should fail" << endl;
        } catch (const exception& e) {
            cout << "Ship before pay blocked: " << e.what() << endl;
        }
        mediator.cancelOrder(ordF.getId());
    } catch (const exception& e) {
        cout << "Scenario F error: " << e.what() << endl;
    }
    cout << endl;

    mediator.showStatistics();
    cout << "=== Acceptance scenarios finished ===" << endl << endl;
}

int main() {
    try {
        Warehouse mainWarehouse(50);
        Warehouse secondWarehouse(10);
        OrderManager orderManager(5);

        SmartphoneFactory smartphoneFactory;
        LaptopFactory laptopFactory;
        TShirtFactory tshirtFactory;
        MilkFactory milkFactory;
        BreadFactory breadFactory;

        mainWarehouse.addProduct(smartphoneFactory.createProduct(
            1, "Samsung", Price(50000), Quantity(10), Weight(0.2)));
        mainWarehouse.addProduct(laptopFactory.createProduct(
            2, "Lenovo", Price(80000), Quantity(5), Weight(2.5)));
        mainWarehouse.addProduct(tshirtFactory.createProduct(
            3, "Nike T-shirt", Price(3000), Quantity(20), Weight(0.3)));
        mainWarehouse.addProduct(milkFactory.createProduct(
            5, "Milk", Price(100), Quantity(50), Weight(1.0)));
        mainWarehouse.addProduct(breadFactory.createProduct(
            6, "Bread", Price(80), Quantity(30), Weight(0.5)));

        ShopMediator mediator(mainWarehouse, orderManager, &secondWarehouse);
        ShopFacade facade(mediator);

        cout << "=== Lab 3: Facade + Mediator + Command + Chain of Responsibility ===" << endl;
        cout << "Price unit: kopecks (input in rubles, e.g. 500.00 -> 50000)" << endl;
        cout << "Weight unit: kilograms" << endl;
        cout << "Errors are reported via exceptions." << endl << endl;

        demoLab1AndLab2Preserved();
        runAcceptanceScenarios(facade, mediator);

        auto chain = buildHandlerChain();
        runInteractive(facade, *chain);

    } catch (const exception& e) {
        cout << "Fatal error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
