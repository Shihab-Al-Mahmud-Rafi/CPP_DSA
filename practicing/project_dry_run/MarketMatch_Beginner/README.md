# MarketMatch — Beginner Edition

A console-based C++ educational limit order book and buyer-seller matching simulation.

## What the program does

Users submit **limit buy orders** and **limit sell orders**. The engine matches compatible orders using **price-time priority**:

1. Better prices have priority.
2. When prices are equal, the earlier order has priority (FIFO).
3. A trade executes at the resting order's price — the order that was already waiting in the book.
4. Orders can be partially executed. Any remaining quantity stays in the book.

This is a classroom simulation, not a real exchange or financial trading system. It handles one generic product and uses integer prices and quantities.

## Files

- `main.cpp` — all structures, the matching engine, algorithms and menu in one file to make learning and tracing easier.
- `build_and_run.bat` — builds with MinGW g++ and runs the program on Windows.
- `CMakeLists.txt` — optional CMake build configuration.

The project intentionally uses beginner-friendly C++: `struct`, `class`, `vector`, pointers, `new`, `delete`, linked lists, loops, functions and arrays. It uses `using namespace std;` to keep the code readable for this learning project. It avoids smart pointers, lambdas, templates written for this project, `auto`, and other advanced features.

## Build on Windows (MinGW)

1. Install MinGW-w64 and make sure `g++` is available in PATH.
2. Open this folder in File Explorer.
3. Double-click `build_and_run.bat`.

Or run these commands in the terminal:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o MarketMatch.exe
./MarketMatch.exe
```

If using Windows Command Prompt, run `MarketMatch.exe` after compiling.

## Suggested first demonstration

Choose `10. Run Market Replay Demo`.

The separate demo order book submits:

- Alice: sell 5 at Tk 100
- Bob: sell 8 at Tk 100
- Charlie: sell 4 at Tk 95
- Rafi: buy 10 at Tk 100

The buy should execute 4 units with Charlie at Tk 95, then 5 with Alice at Tk 100, then 1 with Bob at Tk 100. Bob should have 7 units remaining.

This demonstrates:

- Better price priority: Charlie's Tk 95 ask is matched before the Tk 100 asks.
- FIFO priority: Alice is matched before Bob because both asked Tk 100 and Alice arrived first.
- Partial execution: Bob's order is only partly filled.
- Resting-price execution: each trade uses the price of the order already resting in the book.

The replay uses a temporary engine, so it does not alter the user's current order book.

## Data structures and why they are used

| Structure | Where it is used | Reason |
|---|---|---|
| `vector<PriceLevel>` | Buy and sell sides | Keeps distinct price levels sorted; binary search locates a level. |
| Binary search | Price-level lookup | Finds a price level in `O(log P)`, where `P` is the number of price levels. |
| Doubly linked list | Orders within each price level | Appending at the tail preserves FIFO; a known order can be unlinked in `O(1)`. |
| Queue behavior | Each price level's order list | The oldest order is at `head`; new orders join `tail`. Cancellation also requires removing a known middle node, so a doubly linked list is useful. |
| `vector<Order*>` registry | Active order lookup by ID | IDs are sequential, so `ID - 1` gives direct lookup. |
| Singly linked list | Trade history | Trades are appended in chronological order. |
| Stack (linked nodes) | Undo last placement | The most recently submitted order ID is checked first. |
| Quick Sort | Trade report by execution price | Sorts a copy of the trade history, not the live order book. |
| Bubble Sort | Trade report by executed quantity | Demonstrates the course algorithm on a report copy. |

## Important functions to study

1. `findPriceLevel()` — binary search for an existing price level.
2. `findInsertPosition()` — finds where a new price level belongs in the sorted vector.
3. `enqueueOrder()` — adds an order to the tail of a price-level queue.
4. `unlinkOrder()` — removes a known order from the doubly linked list.
5. `matchBuyOrder()` — a new buy order consumes the best compatible asks.
6. `matchSellOrder()` — a new sell order consumes the best compatible bids.
7. `recordTrade()` — records and explains each execution.
8. `cancelOrder()` — cancels an active order by ID.
9. `undoLastPlacement()` — only cancels the latest order if it is still active and has not been executed at all.
10. `runReplayDemo()` — walks through a fixed example one order at a time.

## Matching logic in plain language

### Incoming buy

1. Look at the lowest selling price (the first ask level).
2. If that ask is higher than the buyer's limit, stop.
3. Otherwise, match against the oldest order at that ask price.
4. Execute the smaller of the two remaining quantities.
5. Reduce both quantities and record the trade at the resting ask's price.
6. If the resting order is fully filled, remove it. If its price level becomes empty, remove that level.
7. Repeat while the incoming buy still has quantity and a compatible ask exists.
8. Add any unfilled remainder to the bid side.

### Incoming sell

The process is symmetric: it matches the highest bid first, provided that bid is at least the seller's limit price. The trade executes at the resting bid's price.

## Complexity

Let:

- `P` = number of distinct price levels on the relevant side.
- `K` = number of resting orders executed by one incoming order.
- `L` = number of price levels completely removed by that incoming order.
- `N` = number of active orders.
- `T` = number of recorded trades.

| Operation | Complexity | Explanation |
|---|---|---|
| Find a price level | `O(log P)` | Binary search in the sorted vector. |
| Append at an existing price | `O(1)` | Add to the linked-list tail. |
| Insert a new price level | `O(P)` | Vector elements may need to shift. |
| Remove a price level | `O(P)` | Vector elements may need to shift. |
| Find order by ID | `O(1)` | Direct registry index. |
| Unlink a known order | `O(1)` | The order has `prev` and `next` pointers. |
| Cancel an order | `O(log P)` normally; up to `O(P)` if its level becomes empty | Search level, unlink, and possibly erase a vector element. |
| Process a matching order | `O(K + L*P)` conservative worst case with this vector design | Each execution is constant work, but removing each emptied front price level shifts the vector. |
| Display the order book | `O(N + P)` | Visit every level and active order. |
| Display trade history | `O(T)` | Traverse the trade linked list. |
| Quick Sort report | Average `O(T log T)`, worst `O(T^2)` | Standard Quick Sort. |
| Bubble Sort report | `O(T^2)` worst case | Standard Bubble Sort with early stopping. |

This vector-based design is intentionally suitable for a modest educational simulation. A production high-speed exchange would need different performance and reliability design choices.

## Important limitations to explain to faculty

- There is one generic product, not a portfolio of different securities or goods.
- Only limit orders are supported; market orders are not implemented.
- There is no network connection, database, authentication or real money.
- Integer prices and quantities are used to avoid floating-point comparison errors.
- The order book is in memory and is cleared when the application exits.
- The matching rules are simplified for teaching.

## Test cases

1. Buy 10 at Tk 500, then sell 10 at Tk 490: all 10 should trade at Tk 500 because the buy is resting.
2. Sell 6 at Tk 490 and sell 8 at Tk 495, then buy 10 at Tk 500: execute 6 at Tk 490 and 4 at Tk 495; 4 remain on the second sell.
3. Buy 10 at Tk 490, then sell 10 at Tk 500: no trade; both orders remain active.
4. Two sells at the same price: the earlier sell must execute first.
5. Cancel an active order: it disappears from the book.
6. Cancel an already filled or cancelled order: the program rejects it.
7. Partially fill an order, then try undo: undo must refuse because part of the order has already executed.
8. Try price or quantity zero/negative: the program rejects it.
9. Run the market replay: check the expected execution sequence described above.

## Suggested learning order

Study the project in this order rather than reading all of `main.cpp` at once:

1. `Order`, `PriceLevel` and `Trade` structures.
2. `MatchingEngine` data members and constructor/destructor.
3. `findPriceLevel()` and `findInsertPosition()`.
4. `enqueueOrder()` and `unlinkOrder()`.
5. `matchBuyOrder()` and `matchSellOrder()`.
6. `submitOrder()` and `recordTrade()`.
7. Cancellation and undo.
8. Display functions and statistics.
9. Quick Sort, Bubble Sort and the replay demo.
10. `main()` and the menu.

Do not claim that every syllabus topic is part of the central matching algorithm. The main algorithm genuinely relies on sorted price levels, binary search, linked-list FIFO queues and order matching. Sorting is used for reports; stack is used for a limited undo feature.
