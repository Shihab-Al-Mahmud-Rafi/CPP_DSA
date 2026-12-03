BloodChain - Trusted Emergency Blood Donor Network (CSE207 Project)
===================================================================

How to compile and run (using g++):
-----------------------------------
Open a terminal inside this folder and run:

    g++ -Wall -Wextra src/main.cpp src/BloodNetwork.cpp src/LinkedQueue.cpp src/LinkedStack.cpp src/Sorting.cpp -o BloodChain

Then run:
    ./BloodChain        (Linux / macOS)
    BloodChain.exe      (Windows)

Data Structures & Algorithms Used:
----------------------------------
1. Adjacency List using custom Singly Linked Lists (Donor.h / BloodNetwork.cpp)
2. Custom Linked Queue (LinkedQueue.h / LinkedQueue.cpp) -> used in BFS
3. Custom Linked Stack (LinkedStack.h / LinkedStack.cpp) -> used to reconstruct trust paths
4. Breadth-First Search (BFS) -> finds nearest compatible available donors by trust hops
5. Depth-First Search (DFS) -> detects disconnected donor clusters
6. Binary Search -> O(log V) member lookup by ID
7. QuickSort -> ranks top volunteer hub connectors
8. File I/O (fstream) -> saves and loads the donor network from network_data.txt
