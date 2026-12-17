// ============================================================
//  Restaurant Delivery Orders
//  Algorithm Design and Analysis - practical project
//
//  Each order has an id, a value, a load, a priority and an
//  expected profit. The program sorts the orders, answers rank
//  questions about them, and plans one delivery run (0/1 knapsack).
//
//  Build:  g++ -std=c++17 -O2 -o restaurant_orders restaurant_orders.cpp
// ============================================================

#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <iomanip>
using namespace std;


// ------------------------------------------------------------
//  Order: one delivery order
// ------------------------------------------------------------
class Order {
private:
    string id;
    long long value;
    int load;
    int priority;
    long long expectedProfit;

public:
    Order() {
        id = "";
        value = 0;
        load = 0;
        priority = 0;
        expectedProfit = 0;
    }

    Order(string orderId, long long orderValue, int orderLoad,
          int orderPriority, long long orderProfit) {
        id = orderId;
        value = orderValue;
        load = orderLoad;
        priority = orderPriority;
        expectedProfit = orderProfit;
    }

    string getId() const { return id; }
    long long getValue() const { return value; }
    int getLoad() const { return load; }
    int getPriority() const { return priority; }
    long long getExpectedProfit() const { return expectedProfit; }

    // One line of the order table.
    void print() const {
        cout << left << setw(11) << id << right
             << setw(8) << value
             << setw(7) << load
             << setw(6) << priority
             << setw(10) << expectedProfit << endl;
    }
};


// The order used by both sorts: ascending value, and when two values
// are equal the smaller id comes first so the result never changes.
bool comesBefore(const Order& a, const Order& b) {
    if (a.getValue() != b.getValue()) return a.getValue() < b.getValue();
    return a.getId() < b.getId();
}

// Same idea, but ranking by expected profit.
bool lessProfitable(const Order& a, const Order& b) {
    if (a.getExpectedProfit() != b.getExpectedProfit())
        return a.getExpectedProfit() < b.getExpectedProfit();
    return a.getId() < b.getId();
}

// The partition needs one comparison function, so the same partition
// code serves the value order and the profit order.
bool isBefore(const Order& a, const Order& b, bool byProfit) {
    if (byProfit) return lessProfitable(a, b);
    return comesBefore(a, b);
}

// Milliseconds since the program started. Used by the timing test only.
double getTimeMs() {
    long long microseconds = chrono::duration_cast<chrono::microseconds>(
        chrono::steady_clock::now().time_since_epoch()).count();
    return (double)microseconds / 1000.0;
}

// Small insertion sort for the measured times (at most a few hundred values).
void sortTimes(vector<double>& times) {
    for (int i = 1; i < (int)times.size(); i++) {
        double key = times[i];
        int j = i - 1;
        while (j >= 0 && times[j] > key) {
            times[j + 1] = times[j];
            j--;
        }
        times[j + 1] = key;
    }
}


// ------------------------------------------------------------
//  DeliveryManager: owns the orders and does all the work
// ------------------------------------------------------------
class DeliveryManager {
private:
    vector<Order> orders;
    long long comparisons;      // comparisons made by the last sort or selection
    bool countNow;              // off while we measure time, on when we want the count
    vector<Order> temp;         // scratch space for the merge, sized once

    // ---------- merge sort ----------
    // Merges the two sorted halves a[left..mid] and a[mid+1..right] into temp,
    // then copies them back. temp is allocated once, not at every merge.
    void mergeParts(vector<Order>& a, int left, int mid, int right, bool byProfit) {
        // One comparison can save the whole merge when the halves are in order.
        if (countNow) comparisons++;
        if (!isBefore(a[mid + 1], a[mid], byProfit)) return;

        int i = left;
        int j = mid + 1;
        int t = left;

        while (i <= mid && j <= right) {
            if (countNow) comparisons++;
            if (!isBefore(a[j], a[i], byProfit)) {
                temp[t] = a[i];
                i++;
                t++;
            } else {
                temp[t] = a[j];
                j++;
                t++;
            }
        }
        while (i <= mid) {
            temp[t] = a[i];
            i++;
            t++;
        }
        while (j <= right) {
            temp[t] = a[j];
            j++;
            t++;
        }
        for (int k = left; k <= right; k++) a[k] = temp[k];
    }

    // Entry point: makes room for the scratch space once, then sorts.
    void mergeSortAll(vector<Order>& a, bool byProfit) {
        temp.resize(a.size());
        mergeSortRange(a, 0, (int)a.size() - 1, byProfit);
    }

    void mergeSortRange(vector<Order>& a, int left, int right, bool byProfit) {
        if (left >= right) return;
        int mid = (left + right) / 2;
        mergeSortRange(a, left, mid, byProfit);
        mergeSortRange(a, mid + 1, right, byProfit);
        mergeParts(a, left, mid, right, byProfit);
    }

    // ---------- quick sort ----------
    // Three-way partition around a pivot moved to a[left]: everything smaller
    // goes left, everything equal stays in the middle, everything larger goes
    // right. lt and gt come back as the first and last index of the equal part.
    // Three parts instead of two, so many equal values cannot slow us down.
    void partitionRange(vector<Order>& a, int left, int right, bool byProfit,
                        int& lt, int& gt) {
        Order pivot = a[left];
        lt = left;
        gt = right;
        int i = left + 1;

        while (i <= gt) {
            if (countNow) comparisons++;
            if (isBefore(a[i], pivot, byProfit)) {
                swap(a[lt], a[i]);
                lt++;
                i++;
            } else {
                if (countNow) comparisons++;
                if (isBefore(pivot, a[i], byProfit)) {
                    swap(a[i], a[gt]);
                    gt--;
                } else {
                    i++;
                }
            }
        }
    }

    void quickSortRange(vector<Order>& a, int left, int right, bool byProfit) {
        if (left >= right) return;
        // نختار المحور عشوائياً وننقله لأول المقطع
        int chosen = left + rand() % (right - left + 1);
        swap(a[chosen], a[left]);

        int lt, gt;
        partitionRange(a, left, right, byProfit, lt, gt);
        quickSortRange(a, left, lt - 1, byProfit);
        quickSortRange(a, gt + 1, right, byProfit);
    }

    // ---------- quickselect ----------
    // Puts the element of rank k in place and returns its index.
    // It only follows the side that contains k, so it never sorts the whole array.
    int quickSelect(vector<Order>& a, int k, bool byProfit) {
        int left = 0;
        int right = (int)a.size() - 1;

        while (true) {
            if (left == right) return left;
            int chosen = left + rand() % (right - left + 1);
            swap(a[chosen], a[left]);

            int lt, gt;
            partitionRange(a, left, right, byProfit, lt, gt);
            if (k < lt) right = lt - 1;
            else if (k <= gt) return k;
            else left = gt + 1;
        }
    }

    // ---------- knapsack, profit only ----------
    // One row of the DP table: enough for the value, not for the chosen orders.
    long long knapsackProfit(const vector<Order>& list, int capacity) {
        vector<long long> best(capacity + 1, 0);
        for (int i = 0; i < (int)list.size(); i++) {
            int load = list[i].getLoad();
            for (int w = capacity; w >= load; w--) {
                long long take = best[w - load] + list[i].getExpectedProfit();
                if (take > best[w]) best[w] = take;
            }
        }
        return best[capacity];
    }

    // ---------- small helpers ----------
    string makeId(int number) {
        string digits = to_string(number);
        while ((int)digits.size() < 6) digits = "0" + digits;
        return "ORD-" + digits;
    }

    vector<Order> makeRandomOrders(int n) {
        vector<Order> list;
        for (int i = 0; i < n; i++) {
            long long value = 40 + rand() % 861;            // 40 .. 900 EGP
            int load = 1 + rand() % 20;                     // 1 .. 20 units
            int priority = 1 + rand() % 5;                  // 1 .. 5
            long long profit = value * (10 + rand() % 26) / 100;   // 10% .. 35%
            if (profit < 1) profit = 1;
            list.push_back(Order(makeId(i + 1), value, load, priority, profit));
        }
        return list;
    }

    // ---------- sort and print, used by the four sort methods ----------
    void doMergeSort(bool byProfit) {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }
        comparisons = 0;
        double start = getTimeMs();
        mergeSortAll(orders, byProfit);
        double end = getTimeMs();

        printTable(orders);
        cout << "comparisons: " << comparisons << endl;
        cout << "time: " << (end - start) << " ms" << endl;
    }

    void doQuickSort(bool byProfit) {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }
        comparisons = 0;
        double start = getTimeMs();
        quickSortRange(orders, 0, (int)orders.size() - 1, byProfit);
        double end = getTimeMs();

        printTable(orders);
        cout << "comparisons: " << comparisons << endl;
        cout << "time: " << (end - start) << " ms" << endl;
    }

    // ---------- printing ----------
    void printHeader() {
        cout << left << setw(11) << "id" << right << setw(8) << "value"
             << setw(7) << "load" << setw(6) << "prio" << setw(10) << "profit" << endl;
    }

    void printTable(const vector<Order>& list) {
        printHeader();
        for (int i = 0; i < (int)list.size(); i++) list[i].print();
    }

    void printTimingHeader() {
        cout << left << setw(10) << "n" << right
             << setw(12) << "merge val" << setw(12) << "merge prf"
             << setw(12) << "quick val" << setw(12) << "quick prf"
             << setw(12) << "selection" << setw(12) << "knapsack" << endl;
    }

    void printTimingRow(int n, double mv, double mp, double qv, double qp,
                        double selection, double knapsack) {
        cout << left << setw(10) << n << right
             << setw(12) << mv << setw(12) << mp << setw(12) << qv << setw(12) << qp
             << setw(12) << selection << setw(12) << knapsack << endl;
    }

    void printTimingRow(int n, long long mv, long long mp, long long qv, long long qp,
                        long long selection, long long knapsack) {
        cout << left << setw(10) << n << right
             << setw(12) << mv << setw(12) << mp << setw(12) << qv << setw(12) << qp
             << setw(12) << selection << setw(12) << knapsack << endl;
    }

    void printOne(const Order& o) {
        printHeader();
        o.print();
    }

    // ---------- measuring ----------
    // Runs one sort many times and reports the median and the smallest time.
    void timeSort(const vector<Order>& data, int repeats, bool useMerge, bool byProfit,
                  double& medianMs, double& minMs, long long& count) {
        vector<double> times;
        for (int r = 0; r < repeats; r++) {
            vector<Order> work = data;
            countNow = false;
            double start = getTimeMs();
            if (useMerge) mergeSortAll(work, byProfit);
            else quickSortRange(work, 0, (int)work.size() - 1, byProfit);
            double end = getTimeMs();
            times.push_back(end - start);
        }

        // one extra run, this time counted
        vector<Order> counted = data;
        comparisons = 0;
        countNow = true;
        if (useMerge) mergeSortAll(counted, byProfit);
        else quickSortRange(counted, 0, (int)counted.size() - 1, byProfit);
        count = comparisons;

        sortTimes(times);
        minMs = times[0];
        medianMs = times[times.size() / 2];
    }

    // Times the median query, which is the same quickselect the menu uses.
    void timeMedianSelect(const vector<Order>& data, int repeats,
                          double& medianMs, double& minMs, long long& count) {
        vector<double> times;
        for (int r = 0; r < repeats; r++) {
            vector<Order> work = data;
            countNow = false;
            double start = getTimeMs();
            quickSelect(work, ((int)work.size() - 1) / 2, false);
            double end = getTimeMs();
            times.push_back(end - start);
        }

        vector<Order> counted = data;
        comparisons = 0;
        countNow = true;
        quickSelect(counted, ((int)counted.size() - 1) / 2, false);
        count = comparisons;

        sortTimes(times);
        minMs = times[0];
        medianMs = times[times.size() / 2];
    }

    // Times the knapsack with the one-row version, so the memory stays small.
    void timeKnapsack(const vector<Order>& data, int capacity, int repeats,
                      double& medianMs, double& minMs) {
        vector<double> times;
        for (int r = 0; r < repeats; r++) {
            double start = getTimeMs();
            knapsackProfit(data, capacity);
            double end = getTimeMs();
            times.push_back(end - start);
        }
        sortTimes(times);
        minMs = times[0];
        medianMs = times[times.size() / 2];
    }

    // ---------- helpers for the self test ----------
    // Insertion sort: short, slow, and easy to trust, so it is the answer
    // the self test compares the fast sorts against.
    void insertionSort(vector<Order>& a, bool byProfit) {
        for (int i = 1; i < (int)a.size(); i++) {
            Order key = a[i];
            int j = i - 1;
            while (j >= 0 && isBefore(key, a[j], byProfit)) {
                a[j + 1] = a[j];
                j--;
            }
            a[j + 1] = key;
        }
    }

    bool sameOrder(const vector<Order>& a, const vector<Order>& b) {
        if (a.size() != b.size()) return false;
        for (int i = 0; i < (int)a.size(); i++) {
            if (a[i].getId() != b[i].getId()) return false;
        }
        return true;
    }

    // Tries taking and leaving every order: the slow but obviously correct answer.
    long long bruteForceProfit(const vector<Order>& list, int index, int loadSoFar, int capacity) {
        if (index == (int)list.size()) return 0;
        long long best = bruteForceProfit(list, index + 1, loadSoFar, capacity);
        if (loadSoFar + list[index].getLoad() <= capacity) {
            long long take = list[index].getExpectedProfit()
                + bruteForceProfit(list, index + 1, loadSoFar + list[index].getLoad(), capacity);
            if (take > best) best = take;
        }
        return best;
    }

public:
    DeliveryManager() {
        comparisons = 0;
        countNow = true;
        loadSampleOrders();
    }

    // 1) The 20 sample orders.
    void loadSampleOrders() {
        orders.clear();
        orders.push_back(Order("ORD-001", 240, 6, 2, 58));
        orders.push_back(Order("ORD-002", 95, 2, 1, 26));
        orders.push_back(Order("ORD-003", 300, 9, 3, 62));
        orders.push_back(Order("ORD-004", 180, 4, 2, 44));
        orders.push_back(Order("ORD-005", 420, 12, 1, 96));
        orders.push_back(Order("ORD-006", 60, 1, 1, 18));
        orders.push_back(Order("ORD-007", 300, 7, 4, 55));
        orders.push_back(Order("ORD-008", 150, 3, 3, 39));
        orders.push_back(Order("ORD-009", 520, 14, 2, 118));
        orders.push_back(Order("ORD-010", 75, 2, 5, 21));
        orders.push_back(Order("ORD-011", 210, 5, 3, 47));
        orders.push_back(Order("ORD-012", 340, 10, 2, 71));
        orders.push_back(Order("ORD-013", 120, 3, 4, 33));
        orders.push_back(Order("ORD-014", 480, 15, 1, 105));
        orders.push_back(Order("ORD-015", 90, 2, 2, 24));
        orders.push_back(Order("ORD-016", 265, 6, 3, 60));
        orders.push_back(Order("ORD-017", 175, 4, 5, 42));
        orders.push_back(Order("ORD-018", 610, 18, 1, 132));
        orders.push_back(Order("ORD-019", 130, 3, 4, 35));
        orders.push_back(Order("ORD-020", 380, 11, 2, 84));
        cout << "20 sample orders loaded" << endl;
    }

    // 2) Generate random orders.
    void generateOrders() {
        int n;
        cout << "Enter N (number of orders): ";
        cin >> n;
        if (n <= 0) {
            cout << "N must be positive" << endl;
            return;
        }
        orders = makeRandomOrders(n);
        cout << n << " orders generated" << endl;
    }

    // 3) Show the orders in the queue.
    void showOrders() {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }
        printTable(orders);
    }

    // 4) Merge sort by order value.
    void mergeSortByValue() {
        cout << "Merge sort, ordered by value" << endl;
        doMergeSort(false);
    }

    // 5) Merge sort by expected profit.
    void mergeSortByProfit() {
        cout << "Merge sort, ordered by expected profit" << endl;
        doMergeSort(true);
    }

    // 6) Quick sort by order value, with a random pivot.
    void quickSortByValue() {
        cout << "Quick sort, ordered by value" << endl;
        doQuickSort(false);
    }

    // 7) Quick sort by expected profit, with a random pivot.
    void quickSortByProfit() {
        cout << "Quick sort, ordered by expected profit" << endl;
        doQuickSort(true);
    }

    // 8) The k-th cheapest order, with quickselect and no full sort.
    void showKthCheapest() {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }
        int k;
        cout << "Enter k (1 = cheapest): ";
        cin >> k;
        if (k < 1 || k > (int)orders.size()) {
            cout << "k must be between 1 and " << orders.size() << endl;
            return;
        }

        vector<Order> copy = orders;
        comparisons = 0;
        int index = quickSelect(copy, k - 1, false);

        cout << "Order number " << k << " from the cheapest:" << endl;
        printOne(copy[index]);
        cout << "comparisons: " << comparisons << endl;
    }

    // 9) The median order by value. With an even count we return the lower median.
    void showMedian() {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }

        vector<Order> copy = orders;
        comparisons = 0;
        int rank = ((int)copy.size() - 1) / 2;
        int index = quickSelect(copy, rank, false);

        cout << "Median order (rank " << rank + 1 << " of " << copy.size() << "):" << endl;
        printOne(copy[index]);
        cout << "comparisons: " << comparisons << endl;
    }

    // 10) The k-th most profitable order, also with quickselect.
    void showKthMostProfitable() {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }
        int k;
        cout << "Enter k (1 = most profitable): ";
        cin >> k;
        if (k < 1 || k > (int)orders.size()) {
            cout << "k must be between 1 and " << orders.size() << endl;
            return;
        }

        vector<Order> copy = orders;
        comparisons = 0;
        // number k from the top is number n-k from the bottom
        int index = quickSelect(copy, (int)copy.size() - k, true);

        cout << "Order number " << k << " from the most profitable:" << endl;
        printOne(copy[index]);
        cout << "comparisons: " << comparisons << endl;
    }

    // 11) Plan one delivery run: 0/1 knapsack over the driver load limit.
    void planDeliveryRun() {
        if (orders.empty()) {
            cout << "No orders loaded" << endl;
            return;
        }
        int capacity;
        cout << "Enter the driver load limit for one run: ";
        cin >> capacity;
        if (capacity <= 0) {
            cout << "The capacity must be positive" << endl;
            return;
        }

        int n = (int)orders.size();
        long long cells = (long long)(n + 1) * (capacity + 1);
        if (cells > 5000000) {
            cout << "Too many orders for the table that recovers the chosen orders." << endl;
            cout << "Best expected profit only: " << knapsackProfit(orders, capacity) << " EGP" << endl;
            return;
        }

        // dp[i][w] = best profit using the first i orders with load limit w
        vector<vector<long long> > dp(n + 1, vector<long long>(capacity + 1, 0));
        for (int i = 1; i <= n; i++) {
            for (int w = 0; w <= capacity; w++) {
                dp[i][w] = dp[i - 1][w];
                if (orders[i - 1].getLoad() <= w) {
                    long long take = dp[i - 1][w - orders[i - 1].getLoad()]
                                   + orders[i - 1].getExpectedProfit();
                    if (take > dp[i][w]) dp[i][w] = take;
                }
            }
        }

        // نمشي على الجدول بالعكس لنعرف أي طلبات اختيرت
        vector<int> chosen;
        int w = capacity;
        for (int i = n; i >= 1; i--) {
            if (dp[i][w] != dp[i - 1][w]) {
                chosen.push_back(i - 1);
                w = w - orders[i - 1].getLoad();
            }
        }

        vector<Order> chosenOrders;
        for (int i = (int)chosen.size() - 1; i >= 0; i--) {
            chosenOrders.push_back(orders[chosen[i]]);
        }

        long long totalLoad = 0;
        long long totalProfit = 0;
        long long totalValue = 0;
        for (int i = 0; i < (int)chosenOrders.size(); i++) {
            totalLoad += chosenOrders[i].getLoad();
            totalProfit += chosenOrders[i].getExpectedProfit();
            totalValue += chosenOrders[i].getValue();
        }

        cout << "Best expected profit: " << dp[n][capacity] << " EGP" << endl;
        printTable(chosenOrders);
        cout << "Chosen orders: " << chosenOrders.size() << " of " << n << endl;
        cout << "Total load   : " << totalLoad << " / " << capacity << " units" << endl;
        cout << "Total value  : " << totalValue << " EGP" << endl;
        if (totalLoad <= capacity && totalProfit == dp[n][capacity])
            cout << "Check: the load fits and the profit matches the table" << endl;
        else
            cout << "Check FAILED" << endl;
    }

    // 12) Timing comparison at 100, 1,000, 10,000 and 100,000 orders,
    //     for both orderings of both sorts.
    void runTimingTest() {
        // fixed seed, so the four sizes always measure the same data
        srand(20261221);

        int sizes[4] = {100, 1000, 10000, 100000};
        int repeats[4] = {200, 100, 30, 10};
        int capacity = 60;

        double mergeValue[4], mergeProfit[4], quickValue[4], quickProfit[4];
        double selectMedian[4], knapMedian[4];
        double mergeValueMin[4], mergeProfitMin[4], quickValueMin[4], quickProfitMin[4];
        double selectMin[4], knapMin[4];
        long long mergeValueCount[4], mergeProfitCount[4], quickValueCount[4], quickProfitCount[4];
        long long selectCount[4];

        cout << fixed << setprecision(4);
        for (int s = 0; s < 4; s++) {
            vector<Order> data = makeRandomOrders(sizes[s]);
            timeSort(data, repeats[s], true, false, mergeValue[s], mergeValueMin[s], mergeValueCount[s]);
            timeSort(data, repeats[s], true, true, mergeProfit[s], mergeProfitMin[s], mergeProfitCount[s]);
            timeSort(data, repeats[s], false, false, quickValue[s], quickValueMin[s], quickValueCount[s]);
            timeSort(data, repeats[s], false, true, quickProfit[s], quickProfitMin[s], quickProfitCount[s]);
            timeMedianSelect(data, repeats[s], selectMedian[s], selectMin[s], selectCount[s]);
            timeKnapsack(data, capacity, repeats[s], knapMedian[s], knapMin[s]);
            cout << "n = " << sizes[s] << " measured" << endl;
        }

        cout << endl << "Median time in milliseconds (val = by value, prf = by profit)" << endl;
        printTimingHeader();
        for (int s = 0; s < 4; s++) {
            printTimingRow(sizes[s], mergeValue[s], mergeProfit[s], quickValue[s],
                           quickProfit[s], selectMedian[s], knapMedian[s]);
        }

        cout << endl << "Fastest run in milliseconds" << endl;
        printTimingHeader();
        for (int s = 0; s < 4; s++) {
            printTimingRow(sizes[s], mergeValueMin[s], mergeProfitMin[s], quickValueMin[s],
                           quickProfitMin[s], selectMin[s], knapMin[s]);
        }

        cout << endl << "Comparisons (knapsack column: table cells n*capacity)" << endl;
        printTimingHeader();
        for (int s = 0; s < 4; s++) {
            printTimingRow(sizes[s], mergeValueCount[s], mergeProfitCount[s], quickValueCount[s],
                           quickProfitCount[s], selectCount[s], (long long)sizes[s] * capacity);
        }
    }

    // 13) Check the algorithms against answers that are easy to trust.
    void runSelfTest() {
        int sizes[4] = {5, 20, 100, 500};
        int passed = 0;
        int total = 0;

        for (int s = 0; s < 4; s++) {
            vector<Order> data = makeRandomOrders(sizes[s]);

            vector<Order> expected = data;
            insertionSort(expected, false);

            vector<Order> expectedProfit = data;
            insertionSort(expectedProfit, true);

            vector<Order> merged = data;
            mergeSortAll(merged, false);
            total++;
            if (sameOrder(merged, expected)) passed++;

            vector<Order> quick = data;
            quickSortRange(quick, 0, (int)quick.size() - 1, false);
            total++;
            if (sameOrder(quick, expected)) passed++;

            vector<Order> mergedByProfit = data;
            mergeSortAll(mergedByProfit, true);
            total++;
            if (sameOrder(mergedByProfit, expectedProfit)) passed++;

            vector<Order> quickByProfit = data;
            quickSortRange(quickByProfit, 0, (int)quickByProfit.size() - 1, true);
            total++;
            if (sameOrder(quickByProfit, expectedProfit)) passed++;

            int ranks[3];
            ranks[0] = 1;
            ranks[1] = (int)data.size() / 2;
            ranks[2] = (int)data.size();
            for (int r = 0; r < 3; r++) {
                vector<Order> copy = data;
                int index = quickSelect(copy, ranks[r] - 1, false);
                total++;
                if (copy[index].getId() == expected[ranks[r] - 1].getId()) passed++;
            }
        }

        // the knapsack is checked against trying every subset, on small sets only
        for (int round = 0; round < 3; round++) {
            vector<Order> small = makeRandomOrders(12);
            int capacity = 20 + round * 15;
            total++;
            if (knapsackProfit(small, capacity) == bruteForceProfit(small, 0, 0, capacity)) passed++;
        }

        cout << "Self test: " << passed << " of " << total << " checks passed" << endl;
    }
};


int main() {
    srand((unsigned int)time(0));
    DeliveryManager manager;

    int choice;
    while (true) {
        cout << endl << "===== Restaurant Delivery Orders =====" << endl;
        cout << "1  Load the 20 sample orders" << endl;
        cout << "2  Generate random orders" << endl;
        cout << "3  Show the orders" << endl;
        cout << "4  Merge sort by order value" << endl;
        cout << "5  Merge sort by expected profit" << endl;
        cout << "6  Quick sort by order value (random pivot)" << endl;
        cout << "7  Quick sort by expected profit (random pivot)" << endl;
        cout << "8  k-th cheapest order" << endl;
        cout << "9  Median order" << endl;
        cout << "10 k-th most profitable order" << endl;
        cout << "11 Plan one delivery run (0/1 knapsack)" << endl;
        cout << "12 Timing comparison (both orderings, 100 / 1,000 / 10,000 / 100,000)" << endl;
        cout << "13 Self test" << endl;
        cout << "0  Exit" << endl;
        cout << "Choose problem number: ";
        if (!(cin >> choice)) break;

        if (choice == 0) break;
        else if (choice == 1) manager.loadSampleOrders();
        else if (choice == 2) manager.generateOrders();
        else if (choice == 3) manager.showOrders();
        else if (choice == 4) manager.mergeSortByValue();
        else if (choice == 5) manager.mergeSortByProfit();
        else if (choice == 6) manager.quickSortByValue();
        else if (choice == 7) manager.quickSortByProfit();
        else if (choice == 8) manager.showKthCheapest();
        else if (choice == 9) manager.showMedian();
        else if (choice == 10) manager.showKthMostProfitable();
        else if (choice == 11) manager.planDeliveryRun();
        else if (choice == 12) manager.runTimingTest();
        else if (choice == 13) manager.runSelfTest();
        else cout << "Invalid choice" << endl;
    }
    return 0;
}
