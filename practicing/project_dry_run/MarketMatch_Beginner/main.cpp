#include <iostream>
#include <vector>
#include <string>
#include <limits>

using namespace std;

/*
    MarketMatch - Beginner Edition
    --------------------------------
    Educational buyer/seller order matching simulation.

    Core rules:
    1. Better price gets priority.
    2. At the same price, the earlier order gets priority (FIFO).
    3. A trade executes at the resting order's price.
*/

// One active buy or sell order. Orders at a price level are linked together.
struct Order {
    int id;
    string traderName;
    long long price;
    long long quantity;          // Quantity that has not been executed yet.
    long long originalQuantity;  // Used to check whether an order can be undone.
    bool isBuy;
    Order* prev;
    Order* next;

    Order(int orderId, const string& name, long long orderPrice,
          long long orderQuantity, bool buySide) {
        id = orderId;
        traderName = name;
        price = orderPrice;
        quantity = orderQuantity;
        originalQuantity = orderQuantity;
        isBuy = buySide;
        prev = nullptr;
        next = nullptr;
    }
};

// A price level contains a FIFO queue of orders at exactly the same price.
// The doubly linked list lets us remove a known order efficiently.
struct PriceLevel {
    long long price;
    Order* head;
    Order* tail;

    PriceLevel() {
        price = 0;
        head = nullptr;
        tail = nullptr;
    }

    explicit PriceLevel(long long levelPrice) {
        price = levelPrice;
        head = nullptr;
        tail = nullptr;
    }
};

// Completed trades are stored in a singly linked list.
struct Trade {
    int tradeId;
    int buyOrderId;
    int sellOrderId;
    string buyerName;
    string sellerName;
    long long executionPrice;
    long long executedQuantity;
    Trade* next;

    Trade(int id, int buyId, int sellId, const string& buyer,
          const string& seller, long long price, long long quantity) {
        tradeId = id;
        buyOrderId = buyId;
        sellOrderId = sellId;
        buyerName = buyer;
        sellerName = seller;
        executionPrice = price;
        executedQuantity = quantity;
        next = nullptr;
    }
};

// A simple stack node. It stores the ID of the most recently submitted order.
struct UndoNode {
    int orderId;
    UndoNode* next;

    explicit UndoNode(int id) {
        orderId = id;
        next = nullptr;
    }
};

// A simple record used only when making sorted copies of the trade history.
struct TradeRecord {
    int tradeId;
    string buyerName;
    string sellerName;
    long long price;
    long long quantity;
};

class MatchingEngine {
private:
    // Bids are kept from highest price to lowest price.
    // Asks are kept from lowest price to highest price.
    vector<PriceLevel> buyLevels;
    vector<PriceLevel> sellLevels;

    // Order ID 1 is at index 0, ID 2 at index 1, and so on.
    // A null pointer means the order is no longer active in the book.
    vector<Order*> orderRegistry;
    int nextOrderId;

    Trade* tradeHead;
    Trade* tradeTail;
    int nextTradeId;
    int totalTradeCount;
    long long totalTradedQuantity;
    long long totalTradedValue;

    UndoNode* undoTop;

    // Find an existing price level using binary search.
    int findPriceLevel(const vector<PriceLevel>& levels,
                       long long price, bool isBuy) const {
        int low = 0;
        int high = static_cast<int>(levels.size()) - 1;

        while (low <= high) {
            int mid = low + (high - low) / 2;

            if (levels[mid].price == price) {
                return mid;
            }

            if (isBuy) {
                // Buy levels are sorted in descending order.
                if (levels[mid].price < price) {
                    high = mid - 1;
                } else {
                    low = mid + 1;
                }
            } else {
                // Sell levels are sorted in ascending order.
                if (levels[mid].price < price) {
                    low = mid + 1;
                } else {
                    high = mid - 1;
                }
            }
        }

        return -1;
    }

    // Find where a new price level should be inserted to keep the vector sorted.
    int findInsertPosition(const vector<PriceLevel>& levels,
                           long long price, bool isBuy) const {
        int low = 0;
        int high = static_cast<int>(levels.size());

        while (low < high) {
            int mid = low + (high - low) / 2;

            if (isBuy) {
                // Descending: larger prices must appear earlier.
                if (levels[mid].price > price) {
                    low = mid + 1;
                } else {
                    high = mid;
                }
            } else {
                // Ascending: smaller prices must appear earlier.
                if (levels[mid].price < price) {
                    low = mid + 1;
                } else {
                    high = mid;
                }
            }
        }

        return low;
    }

    // Add an order to the tail of a price level (FIFO insertion).
    void enqueueOrder(PriceLevel& level, Order* order) {
        order->prev = level.tail;
        order->next = nullptr;

        if (level.tail == nullptr) {
            level.head = order;
            level.tail = order;
        } else {
            level.tail->next = order;
            level.tail = order;
        }
    }

    // Remove a known order from a price level. This works for head, middle or tail.
    void unlinkOrder(PriceLevel& level, Order* order) {
        if (order->prev != nullptr) {
            order->prev->next = order->next;
        } else {
            level.head = order->next;
        }

        if (order->next != nullptr) {
            order->next->prev = order->prev;
        } else {
            level.tail = order->prev;
        }

        order->prev = nullptr;
        order->next = nullptr;
    }

    // Put a remaining order into the correct side of the book.
    void addRestingOrder(Order* order) {
        vector<PriceLevel>& levels = order->isBuy ? buyLevels : sellLevels;
        int index = findPriceLevel(levels, order->price, order->isBuy);

        if (index != -1) {
            enqueueOrder(levels[index], order);
        } else {
            int insertAt = findInsertPosition(levels, order->price, order->isBuy);
            PriceLevel newLevel(order->price);
            enqueueOrder(newLevel, order);
            levels.insert(levels.begin() + insertAt, newLevel);
        }

        orderRegistry[order->id - 1] = order;
    }

    // Record one execution in the trade-history linked list.
    void recordTrade(Order* incoming, Order* resting, long long quantity) {
        int buyId;
        int sellId;
        string buyer;
        string seller;

        if (incoming->isBuy) {
            buyId = incoming->id;
            sellId = resting->id;
            buyer = incoming->traderName;
            seller = resting->traderName;
        } else {
            buyId = resting->id;
            sellId = incoming->id;
            buyer = resting->traderName;
            seller = incoming->traderName;
        }

        Trade* newTrade = new Trade(nextTradeId, buyId, sellId,
                                    buyer, seller, resting->price, quantity);

        if (tradeTail == nullptr) {
            tradeHead = newTrade;
            tradeTail = newTrade;
        } else {
            tradeTail->next = newTrade;
            tradeTail = newTrade;
        }

        cout << "  Trade #" << nextTradeId
             << ": " << quantity << " unit(s) at Tk " << resting->price << "\n";
        cout << "    Buyer: " << buyer << " | Seller: " << seller << "\n";
        cout << "    Resting order #" << resting->id
             << " had priority (best available price; FIFO at this price).\n";
        cout << "    Execution price is the resting order's price.\n";

        ++nextTradeId;
        ++totalTradeCount;
        totalTradedQuantity += quantity;
        totalTradedValue += resting->price * quantity;
    }

    // Execute against the current best asks while the incoming buy can afford them.
    void matchBuyOrder(Order* incoming) {
        while (incoming->quantity > 0 && !sellLevels.empty()) {
            PriceLevel& bestAskLevel = sellLevels[0];

            if (bestAskLevel.price > incoming->price) {
                break;
            }

            Order* resting = bestAskLevel.head;
            long long executed = incoming->quantity;
            if (resting->quantity < executed) {
                executed = resting->quantity;
            }

            recordTrade(incoming, resting, executed);
            incoming->quantity -= executed;
            resting->quantity -= executed;

            if (resting->quantity == 0) {
                unlinkOrder(bestAskLevel, resting);
                orderRegistry[resting->id - 1] = nullptr;
                delete resting;

                if (bestAskLevel.head == nullptr) {
                    sellLevels.erase(sellLevels.begin());
                }
            }
        }
    }

    // Execute against the current best bids while they are willing to pay the sell price.
    void matchSellOrder(Order* incoming) {
        while (incoming->quantity > 0 && !buyLevels.empty()) {
            PriceLevel& bestBidLevel = buyLevels[0];

            if (bestBidLevel.price < incoming->price) {
                break;
            }

            Order* resting = bestBidLevel.head;
            long long executed = incoming->quantity;
            if (resting->quantity < executed) {
                executed = resting->quantity;
            }

            recordTrade(incoming, resting, executed);
            incoming->quantity -= executed;
            resting->quantity -= executed;

            if (resting->quantity == 0) {
                unlinkOrder(bestBidLevel, resting);
                orderRegistry[resting->id - 1] = nullptr;
                delete resting;

                if (bestBidLevel.head == nullptr) {
                    buyLevels.erase(buyLevels.begin());
                }
            }
        }
    }

    // Stack operation: remember every submitted order ID.
    void pushUndoOrder(int orderId) {
        UndoNode* newNode = new UndoNode(orderId);
        newNode->next = undoTop;
        undoTop = newNode;
    }

    // Free all remaining active order nodes.
    void clearOrderLevels(vector<PriceLevel>& levels) {
        for (size_t i = 0; i < levels.size(); ++i) {
            Order* current = levels[i].head;
            while (current != nullptr) {
                Order* next = current->next;
                delete current;
                current = next;
            }
        }
        levels.clear();
    }

    // Copy trade history into an array/vector so sorting never changes the real history.
    vector<TradeRecord> makeTradeCopy() const {
        vector<TradeRecord> records;
        Trade* current = tradeHead;

        while (current != nullptr) {
            TradeRecord record;
            record.tradeId = current->tradeId;
            record.buyerName = current->buyerName;
            record.sellerName = current->sellerName;
            record.price = current->executionPrice;
            record.quantity = current->executedQuantity;
            records.push_back(record);
            current = current->next;
        }

        return records;
    }

    // Quick Sort helpers: sort trade records by execution price (high to low).
    int partitionByPrice(vector<TradeRecord>& records, int low, int high) {
        long long pivot = records[high].price;
        int i = low - 1;

        for (int j = low; j < high; ++j) {
            if (records[j].price >= pivot) {
                ++i;
                TradeRecord temp = records[i];
                records[i] = records[j];
                records[j] = temp;
            }
        }

        TradeRecord temp = records[i + 1];
        records[i + 1] = records[high];
        records[high] = temp;
        return i + 1;
    }

    void quickSortByPrice(vector<TradeRecord>& records, int low, int high) {
        if (low < high) {
            int pivotIndex = partitionByPrice(records, low, high);
            quickSortByPrice(records, low, pivotIndex - 1);
            quickSortByPrice(records, pivotIndex + 1, high);
        }
    }

    // Bubble Sort: sort trade records by executed quantity (high to low).
    void bubbleSortByQuantity(vector<TradeRecord>& records) {
        for (size_t i = 0; i < records.size(); ++i) {
            bool swapped = false;

            for (size_t j = 0; j + 1 < records.size() - i; ++j) {
                if (records[j].quantity < records[j + 1].quantity) {
                    TradeRecord temp = records[j];
                    records[j] = records[j + 1];
                    records[j + 1] = temp;
                    swapped = true;
                }
            }

            if (!swapped) {
                break;
            }
        }
    }

    void displayTradeRecords(const vector<TradeRecord>& records) const {
        if (records.empty()) {
            cout << "No trades are available yet.\n";
            return;
        }

        cout << "\nTrade ID | Buyer | Seller | Price | Quantity\n";
        cout << "---------------------------------------------------------------\n";
        for (size_t i = 0; i < records.size(); ++i) {
            cout << records[i].tradeId << " | "
                 << records[i].buyerName << " | "
                 << records[i].sellerName << " | Tk "
                 << records[i].price << " | "
                 << records[i].quantity << "\n";
        }
    }

public:
    MatchingEngine() {
        nextOrderId = 1;
        tradeHead = nullptr;
        tradeTail = nullptr;
        nextTradeId = 1;
        totalTradeCount = 0;
        totalTradedQuantity = 0;
        totalTradedValue = 0;
        undoTop = nullptr;
    }

    // Release all dynamically allocated nodes when the engine is destroyed.
    ~MatchingEngine() {
        clearOrderLevels(buyLevels);
        clearOrderLevels(sellLevels);

        Trade* currentTrade = tradeHead;
        while (currentTrade != nullptr) {
            Trade* next = currentTrade->next;
            delete currentTrade;
            currentTrade = next;
        }

        while (undoTop != nullptr) {
            UndoNode* next = undoTop->next;
            delete undoTop;
            undoTop = next;
        }
    }

    // Submit a new limit order. Returns its ID, or -1 if the input is invalid.
    int submitOrder(const string& traderName, bool isBuy,
                    long long price, long long quantity) {
        if (traderName.empty()) {
            cout << "Trader name cannot be empty.\n";
            return -1;
        }
        if (price <= 0 || quantity <= 0) {
            cout << "Price and quantity must both be positive.\n";
            return -1;
        }
        if (price > 1000000000LL || quantity > 1000000000LL) {
            cout << "For this educational project, price and quantity must not exceed 1,000,000,000.\n";
            return -1;
        }

        int orderId = nextOrderId;
        ++nextOrderId;
        orderRegistry.push_back(nullptr);

        Order* incoming = new Order(orderId, traderName, price, quantity, isBuy);
        pushUndoOrder(orderId);

        cout << "\n========== ORDER #" << orderId << " ==========\n";
        cout << "Trader: " << traderName << "\n";
        cout << "Side: " << (isBuy ? "BUY" : "SELL") << "\n";
        cout << "Limit price: Tk " << price << " | Quantity: " << quantity << "\n";
        cout << "Matching explanation:\n";

        if (isBuy) {
            matchBuyOrder(incoming);
        } else {
            matchSellOrder(incoming);
        }

        if (incoming->quantity > 0) {
            long long remaining = incoming->quantity;
            addRestingOrder(incoming);
            cout << "Remaining quantity: " << remaining
                 << " unit(s). The order has been added to its price level.\n";
            cout << "It will wait behind earlier orders at the same price.\n";
        } else {
            delete incoming;
            cout << "Incoming order fully executed. Nothing remains in the book.\n";
        }

        cout << "=================================\n";
        return orderId;
    }

    // Cancel an active order by ID.
    bool cancelOrder(int orderId) {
        if (orderId <= 0 || orderId > static_cast<int>(orderRegistry.size())) {
            cout << "Invalid order ID.\n";
            return false;
        }

        Order* order = orderRegistry[orderId - 1];
        if (order == nullptr) {
            cout << "Order #" << orderId << " is not active. It may be filled or already cancelled.\n";
            return false;
        }

        vector<PriceLevel>& levels = order->isBuy ? buyLevels : sellLevels;
        int index = findPriceLevel(levels, order->price, order->isBuy);

        if (index == -1) {
            cout << "Internal error: the order's price level could not be found.\n";
            return false;
        }

        string trader = order->traderName;
        long long remaining = order->quantity;
        unlinkOrder(levels[index], order);
        orderRegistry[orderId - 1] = nullptr;
        delete order;

        if (levels[index].head == nullptr) {
            levels.erase(levels.begin() + index);
        }

        cout << "Cancelled order #" << orderId << " belonging to " << trader
             << ". Remaining quantity removed: " << remaining << ".\n";
        return true;
    }

    // Undo only works if the latest submitted order is still active and untouched.
    void undoLastPlacement() {
        if (undoTop == nullptr) {
            cout << "There is no order placement to undo.\n";
            return;
        }

        UndoNode* top = undoTop;
        int orderId = top->orderId;
        undoTop = undoTop->next;
        delete top;

        if (orderId <= 0 || orderId > static_cast<int>(orderRegistry.size()) ||
            orderRegistry[orderId - 1] == nullptr) {
            cout << "The latest submitted order is no longer active, so it cannot be undone.\n";
            return;
        }

        Order* order = orderRegistry[orderId - 1];
        if (order->quantity != order->originalQuantity) {
            cout << "Order #" << orderId
                 << " has already been partially executed. It cannot be undone safely.\n";
            return;
        }

        cout << "Undoing the latest untouched order placement...\n";
        cancelOrder(orderId);
    }

    // Display asks from least competitive to most competitive, then bids best-first.
    void displayOrderBook() const {
        cout << "\n================ MARKET ORDER BOOK ================\n";
        cout << "SELL ORDERS (ASKS) - best ask is the lowest price\n";
        cout << "Price\tTotal Qty\tOrder IDs (FIFO)\n";
        cout << "---------------------------------------------------\n";

        if (sellLevels.empty()) {
            cout << "(no sell orders)\n";
        } else {
            for (int i = static_cast<int>(sellLevels.size()) - 1; i >= 0; --i) {
                const PriceLevel& level = sellLevels[i];
                long long total = 0;
                Order* current = level.head;
                cout << "Tk " << level.price << "\t";
                while (current != nullptr) {
                    total += current->quantity;
                    current = current->next;
                }
                cout << total << "\t\t";
                current = level.head;
                while (current != nullptr) {
                    cout << "#" << current->id << "(" << current->quantity << ") ";
                    current = current->next;
                }
                cout << "\n";
            }
        }

        cout << "------------------- SPREAD ------------------------\n";
        cout << "BUY ORDERS (BIDS) - best bid is the highest price\n";
        cout << "Price\tTotal Qty\tOrder IDs (FIFO)\n";
        cout << "---------------------------------------------------\n";

        if (buyLevels.empty()) {
            cout << "(no buy orders)\n";
        } else {
            for (size_t i = 0; i < buyLevels.size(); ++i) {
                const PriceLevel& level = buyLevels[i];
                long long total = 0;
                Order* current = level.head;
                cout << "Tk " << level.price << "\t";
                while (current != nullptr) {
                    total += current->quantity;
                    current = current->next;
                }
                cout << total << "\t\t";
                current = level.head;
                while (current != nullptr) {
                    cout << "#" << current->id << "(" << current->quantity << ") ";
                    current = current->next;
                }
                cout << "\n";
            }
        }
        cout << "===================================================\n";
    }

    void displayActiveOrders() const {
        bool found = false;
        cout << "\nACTIVE ORDERS\n";
        cout << "ID | Trader | Side | Price | Remaining Qty\n";
        cout << "------------------------------------------------\n";

        for (size_t i = 0; i < orderRegistry.size(); ++i) {
            Order* order = orderRegistry[i];
            if (order != nullptr) {
                found = true;
                cout << order->id << " | " << order->traderName << " | "
                     << (order->isBuy ? "BUY" : "SELL") << " | Tk "
                     << order->price << " | " << order->quantity << "\n";
            }
        }

        if (!found) {
            cout << "No active orders.\n";
        }
    }

    void displayTradeHistory() const {
        if (tradeHead == nullptr) {
            cout << "No trades have been executed yet.\n";
            return;
        }

        cout << "\nTRADE HISTORY (oldest first)\n";
        cout << "ID | Buyer | Seller | Execution Price | Quantity | Value\n";
        cout << "--------------------------------------------------------------\n";

        Trade* current = tradeHead;
        while (current != nullptr) {
            cout << current->tradeId << " | " << current->buyerName << " | "
                 << current->sellerName << " | Tk " << current->executionPrice
                 << " | " << current->executedQuantity << " | Tk "
                 << current->executionPrice * current->executedQuantity << "\n";
            current = current->next;
        }
    }

    void displayMarketStatistics() const {
        long long totalBuyQuantity = 0;
        long long totalSellQuantity = 0;

        for (size_t i = 0; i < buyLevels.size(); ++i) {
            Order* current = buyLevels[i].head;
            while (current != nullptr) {
                totalBuyQuantity += current->quantity;
                current = current->next;
            }
        }

        for (size_t i = 0; i < sellLevels.size(); ++i) {
            Order* current = sellLevels[i].head;
            while (current != nullptr) {
                totalSellQuantity += current->quantity;
                current = current->next;
            }
        }

        cout << "\nMARKET STATISTICS\n";
        if (!buyLevels.empty()) {
            cout << "Best bid: Tk " << buyLevels[0].price << "\n";
        } else {
            cout << "Best bid: unavailable\n";
        }

        if (!sellLevels.empty()) {
            cout << "Best ask: Tk " << sellLevels[0].price << "\n";
        } else {
            cout << "Best ask: unavailable\n";
        }

        if (!buyLevels.empty() && !sellLevels.empty()) {
            cout << "Bid-ask spread: Tk "
                 << sellLevels[0].price - buyLevels[0].price << "\n";
        } else {
            cout << "Bid-ask spread: unavailable (one side of the book is empty)\n";
        }

        cout << "Active buy quantity: " << totalBuyQuantity << "\n";
        cout << "Active sell quantity: " << totalSellQuantity << "\n";
        cout << "Completed trades: " << totalTradeCount << "\n";
        cout << "Total traded quantity: " << totalTradedQuantity << "\n";
        cout << "Total traded value: Tk " << totalTradedValue << "\n";
    }

    void displayTradeReports() {
        vector<TradeRecord> records = makeTradeCopy();
        if (records.empty()) {
            cout << "No trades are available to sort.\n";
            return;
        }

        cout << "\n1. Quick Sort by execution price (high to low)\n";
        cout << "2. Bubble Sort by executed quantity (high to low)\n";
        cout << "Choose: ";
        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input.\n";
            return;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 1) {
            quickSortByPrice(records, 0, static_cast<int>(records.size()) - 1);
            cout << "\nTrades sorted by execution price using Quick Sort:\n";
        } else if (choice == 2) {
            bubbleSortByQuantity(records);
            cout << "\nTrades sorted by executed quantity using Bubble Sort:\n";
        } else {
            cout << "Invalid choice.\n";
            return;
        }

        displayTradeRecords(records);
        cout << "Note: only a copy was sorted; the original trade history is unchanged.\n";
    }

    // Run a fixed, separate demonstration so the user's current book is not changed.
    void runReplayDemo() {
        cout << "\nMARKET REPLAY DEMO\n";
        cout << "This runs in a separate temporary order book. Your current book is unchanged.\n";
        cout << "----------------------------------------------------------\n";

        MatchingEngine demo;
        cout << "\nSTEP 1: Alice places a sell order: 5 units at Tk 100.\n";
        demo.submitOrder("Alice", false, 100, 5);
        demo.displayOrderBook();

        cout << "\nSTEP 2: Bob places a sell order: 8 units at Tk 100.\n";
        demo.submitOrder("Bob", false, 100, 8);
        demo.displayOrderBook();

        cout << "\nSTEP 3: Charlie places a sell order: 4 units at Tk 95.\n";
        demo.submitOrder("Charlie", false, 95, 4);
        demo.displayOrderBook();

        cout << "\nSTEP 4: Rafi places a buy order: 10 units at Tk 100.\n";
        cout << "Expected: 4 from Charlie, 5 from Alice, then 1 from Bob.\n";
        demo.submitOrder("Rafi", true, 100, 10);
        demo.displayOrderBook();
        demo.displayTradeHistory();

        cout << "\nSTEP 5: Sara places a buy order: 3 units at Tk 90.\n";
        demo.submitOrder("Sara", true, 90, 3);
        demo.displayOrderBook();

        cout << "\nSTEP 6: Tanvir places a sell order: 2 units at Tk 88.\n";
        cout << "It matches the best bid at Tk 90 (the resting bid's price).\n";
        demo.submitOrder("Tanvir", false, 88, 2);
        demo.displayOrderBook();
        demo.displayTradeHistory();
        cout << "\nReplay complete. The temporary demonstration book will now be cleared.\n";
    }
};

// Read a whole line for names. The input buffer is already clean after readNumber.
string readName(const string& prompt) {
    string name;
    cout << prompt;
    getline(cin, name);
    return name;
}

// Read a number and recover safely if the user enters letters instead.
long long readNumber(const string& prompt) {
    long long value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Please enter a valid whole number.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

void displayMenu() {
    cout << "\n==============================================\n";
    cout << "          MARKETMATCH - ORDER ENGINE          \n";
    cout << "==============================================\n";
    cout << "1. Place Buy Order\n";
    cout << "2. Place Sell Order\n";
    cout << "3. Cancel an Active Order\n";
    cout << "4. Undo Latest Untouched Order Placement\n";
    cout << "5. Display Order Book\n";
    cout << "6. Display Active Orders\n";
    cout << "7. Display Trade History\n";
    cout << "8. Display Market Statistics\n";
    cout << "9. Sort Trade Reports\n";
    cout << "10. Run Market Replay Demo\n";
    cout << "0. Exit\n";
    cout << "==============================================\n";
}

int main() {
    MatchingEngine market;
    bool running = true;

    cout << "Welcome to MarketMatch!\n";
    cout << "An educational buyer-seller limit order matching simulation.\n";

    while (running) {
        displayMenu();
        int choice = static_cast<int>(readNumber("Enter your choice: "));

        if (choice == 1 || choice == 2) {
            string trader = readName("Trader name: ");
            long long price = readNumber("Limit price (Tk): ");
            long long quantity = readNumber("Quantity: ");
            market.submitOrder(trader, choice == 1, price, quantity);
        } else if (choice == 3) {
            int orderId = static_cast<int>(readNumber("Enter order ID to cancel: "));
            market.cancelOrder(orderId);
        } else if (choice == 4) {
            market.undoLastPlacement();
        } else if (choice == 5) {
            market.displayOrderBook();
        } else if (choice == 6) {
            market.displayActiveOrders();
        } else if (choice == 7) {
            market.displayTradeHistory();
        } else if (choice == 8) {
            market.displayMarketStatistics();
        } else if (choice == 9) {
            market.displayTradeReports();
        } else if (choice == 10) {
            market.runReplayDemo();
        } else if (choice == 0) {
            running = false;
        } else {
            cout << "Invalid menu choice. Try again.\n";
        }
    }

    cout << "Thank you for using MarketMatch!\n";
    return 0;
}
