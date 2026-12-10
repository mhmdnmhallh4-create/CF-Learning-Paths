// ============================================================
//  test_datastructure.cpp
//  Console test program for DataStructure.h (no graphics needed).
//  Every test prints:  ID | group | test | input | expected | actual | PASS/FAIL
//
//  Build:  g++ -std=c++17 -I.. test_datastructure.cpp -o test_datastructure
//  Run:    ./test_datastructure        (Windows: test_datastructure.exe)
// ============================================================
#include "DataStructure.h"
#include <iostream>
#include <sstream>

static int total = 0, passed = 0;

template <typename T>
static std::string show(const std::vector<T>& v) {
    std::ostringstream o;
    o << "{";
    for (std::size_t i = 0; i < v.size(); i++) o << (i ? "," : "") << v[i];
    o << "}";
    return o.str();
}

static void report(const std::string& group, const std::string& name, const std::string& input,
                   const std::string& expected, const std::string& actual) {
    total++;
    bool ok = expected == actual;
    if (ok) passed++;
    char id[16];
    std::snprintf(id, sizeof(id), "TC%02d", total);
    std::cout << id << " | " << group << " | " << name << " | " << input << " | " << expected << " | " << actual
              << " | " << (ok ? "PASS" : "FAIL") << "\n";
}

// ---- sorting: all four sorts must give the expected result ----
static void sortCase(const std::string& name, std::vector<int> input, std::vector<int> expected) {
    std::vector<int> a = input, b = input, c = input, d = input;
    bubbleSort(a);
    selectionSort(b);
    insertionSort(c);
    mergeSort(d);
    bool allSame = (a == expected) && (b == expected) && (c == expected) && (d == expected);
    report("Sorting", name + " (bubble, selection, insertion, merge)", show(input), show(expected),
           allSame ? show(expected) : "MISMATCH bubble=" + show(a) + " sel=" + show(b) + " ins=" + show(c) + " merge=" + show(d));
}

int main() {
    // ================= 1) LINEAR SEARCH =================
    {
        std::vector<int> v = {5, 3, 8, 1};
        report("Linear search", "target in the middle", "v={5,3,8,1}, target=8", "2", std::to_string(linearSearch(v, 8)));
        report("Linear search", "target is the first item", "v={5,3,8,1}, target=5", "0", std::to_string(linearSearch(v, 5)));
        report("Linear search", "target is the last item", "v={5,3,8,1}, target=1", "3", std::to_string(linearSearch(v, 1)));
        report("Linear search", "target not in list", "v={5,3,8,1}, target=7", "-1", std::to_string(linearSearch(v, 7)));
        std::vector<int> empty;
        report("Linear search", "EDGE: empty list", "v={}, target=1", "-1", std::to_string(linearSearch(empty, 1)));
        std::vector<int> dup = {4, 9, 4, 4};
        report("Linear search", "EDGE: duplicates (first match)", "v={4,9,4,4}, target=4", "0", std::to_string(linearSearch(dup, 4)));
        std::vector<std::string> names = {"Sara", "Omar", "Mona"};
        report("Linear search", "strings", "v={Sara,Omar,Mona}, target=Mona", "2", std::to_string(linearSearch(names, std::string("Mona"))));
    }

    // ================= 2) BINARY SEARCH =================
    {
        std::vector<int> v = {1, 3, 5, 8, 9, 12};
        report("Binary search", "target in the right half", "v={1,3,5,8,9,12}, target=9", "4", std::to_string(binarySearch(v, 9)));
        report("Binary search", "target is the first item", "v={1,3,5,8,9,12}, target=1", "0", std::to_string(binarySearch(v, 1)));
        report("Binary search", "target is the last item", "v={1,3,5,8,9,12}, target=12", "5", std::to_string(binarySearch(v, 12)));
        report("Binary search", "target missing (between items)", "v={1,3,5,8,9,12}, target=4", "-1", std::to_string(binarySearch(v, 4)));
        report("Binary search", "EDGE: smaller than all items", "v={1,3,5,8,9,12}, target=-5", "-1", std::to_string(binarySearch(v, -5)));
        report("Binary search", "EDGE: bigger than all items", "v={1,3,5,8,9,12}, target=100", "-1", std::to_string(binarySearch(v, 100)));
        std::vector<int> empty;
        report("Binary search", "EDGE: empty list", "v={}, target=3", "-1", std::to_string(binarySearch(empty, 3)));
        std::vector<int> one = {7};
        report("Binary search", "EDGE: one item (found)", "v={7}, target=7", "0", std::to_string(binarySearch(one, 7)));
        report("Binary search", "EDGE: one item (not found)", "v={7}, target=2", "-1", std::to_string(binarySearch(one, 2)));
        std::vector<int> dup = {2, 2, 2, 2};
        int pos = binarySearch(dup, 2);
        report("Binary search", "EDGE: duplicates (any valid index)", "v={2,2,2,2}, target=2", "found",
               (pos >= 0 && dup[pos] == 2) ? "found" : "not found");
        std::vector<std::string> ids = {"000000000010", "000000000200", "000000003000"};
        report("Binary search", "padded student IDs (strings)", "v={...10,...200,...3000}, target=...200", "1",
               std::to_string(binarySearch(ids, std::string("000000000200"))));
    }

    // ================= 3-5 + 8) SORTING =================
    sortCase("random numbers", {5, 1, 4, 2, 8}, {1, 2, 4, 5, 8});
    sortCase("already sorted", {1, 2, 3, 4}, {1, 2, 3, 4});
    sortCase("EDGE: reverse order", {9, 7, 5, 3, 1}, {1, 3, 5, 7, 9});
    sortCase("EDGE: empty list", {}, {});
    sortCase("EDGE: one item", {42}, {42});
    sortCase("EDGE: two items swapped", {2, 1}, {1, 2});
    sortCase("EDGE: all equal", {6, 6, 6, 6}, {6, 6, 6, 6});
    sortCase("duplicates", {3, 1, 3, 2, 1}, {1, 1, 2, 3, 3});
    sortCase("negative numbers", {0, -4, 7, -1}, {-4, -1, 0, 7});
    {
        std::vector<std::string> words = {"pear", "apple", "fig"};
        std::vector<std::string> a = words, b = words, c = words, d = words;
        bubbleSort(a); selectionSort(b); insertionSort(c); mergeSort(d);
        bool ok = a == b && b == c && c == d && a[0] == "apple" && a[2] == "pear";
        report("Sorting", "strings (all four sorts)", "{pear,apple,fig}", "{apple,fig,pear}", ok ? "{apple,fig,pear}" : "MISMATCH");
    }

    // ================= 6) LINKED LIST =================
    {
        LinkedList<int> list;
        report("Linked list", "EDGE: new list is empty", "new list", "size=0", "size=" + std::to_string(list.size()));
        list.push_back(10); list.push_back(20); list.push_back(30);
        report("Linked list", "push_back x3", "push_back(10,20,30)", "{10,20,30}", show(list.toVector()));
        list.push_front(5);
        report("Linked list", "push_front", "push_front(5)", "{5,10,20,30}", show(list.toVector()));
        report("Linked list", "at(index) valid", "at(2)", "20", std::to_string(*list.at(2)));
        report("Linked list", "EDGE: at(index) too big", "at(4) on 4 items", "nullptr", list.at(4) == nullptr ? "nullptr" : "value");
        report("Linked list", "EDGE: at(negative)", "at(-1)", "nullptr", list.at(-1) == nullptr ? "nullptr" : "value");
        list.pop_back();
        report("Linked list", "pop_back (last node)", "pop_back()", "{5,10,20}", show(list.toVector()));
        report("Linked list", "size after changes", "size()", "3", std::to_string(list.size()));

        LinkedList<int> one;
        one.push_back(1);
        one.pop_back();
        report("Linked list", "EDGE: pop_back on a single node", "push_back(1), pop_back()", "size=0", "size=" + std::to_string(one.size()));
        LinkedList<int> none;
        none.pop_back();
        report("Linked list", "EDGE: pop_back on empty list", "pop_back() on {}", "size=0 (no crash)", "size=" + std::to_string(none.size()) + " (no crash)");
        one.push_back(99);
        report("Linked list", "EDGE: reuse after becoming empty", "push_back(99)", "{99}", show(one.toVector()));
    }

    // ================= 7) QUEUE =================
    {
        Queue<int> q;
        int out = -1;
        report("Queue", "EDGE: dequeue from empty queue", "dequeue() on {}", "false", q.dequeue(out) ? "true" : "false");
        q.enqueue(1); q.enqueue(2); q.enqueue(3);
        report("Queue", "size after 3 enqueue", "enqueue(1,2,3)", "3", std::to_string(q.size()));
        q.dequeue(out);
        report("Queue", "FIFO: first in, first out", "dequeue()", "1", std::to_string(out));
        q.dequeue(out);
        report("Queue", "FIFO: second item", "dequeue()", "2", std::to_string(out));
        q.enqueue(4);
        q.dequeue(out);
        report("Queue", "enqueue while not empty keeps order", "enqueue(4), dequeue()", "3", std::to_string(out));
        q.dequeue(out);
        report("Queue", "last item", "dequeue()", "4", std::to_string(out));
        report("Queue", "EDGE: empty after all removed", "empty()", "true", q.empty() ? "true" : "false");
        q.enqueue(7);
        report("Queue", "EDGE: reuse after becoming empty", "enqueue(7), dequeue()", "7", (q.dequeue(out), std::to_string(out)));
        q.enqueue(1); q.enqueue(2);
        q.clear();
        report("Queue", "clear()", "enqueue(1,2), clear()", "empty", q.empty() ? "empty" : "not empty");
    }

    // ================= 9) APP HELPERS (SortItem / padNumber) =================
    {
        report("App helpers", "padNumber adds leading zeros", "padNumber(\"7\")", "000000000007", padNumber("7"));
        report("App helpers", "padNumber keeps numeric order as text", "\"7\" < \"30\" after padding", "true",
               padNumber("7") < padNumber("30") ? "true" : "false");
        report("App helpers", "EDGE: without padding the order is wrong", "\"7\" < \"30\" as plain text", "false",
               std::string("7") < std::string("30") ? "true" : "false");

        // students sorted by score (high first): key = padNumber(101 - score), ties keep the original order
        struct S { std::string name; int score; };
        std::vector<S> st = {{"Ahmed", 75}, {"Sara", 100}, {"Mona", -1}, {"Omar", 100}};
        std::vector<SortItem> items;
        for (int i = 0; i < (int)st.size(); i++) items.push_back({padNumber(std::to_string(101 - st[i].score)), i});
        mergeSort(items);
        std::string order;
        for (std::size_t i = 0; i < items.size(); i++) order += (i ? "," : "") + st[items[i].index].name;
        report("App helpers", "leaderboard by score (ties keep order, no-score last)", "Ahmed 75, Sara 100, Mona -, Omar 100",
               "Sara,Omar,Ahmed,Mona", order);

        // quiz result rule used by the app: percent = score * 100 / total, pass if >= 60
        auto percent = [](int score, int total) { return score * 100 / total; };
        report("App helpers", "quiz: 3 of 4 correct", "score=3, total=4", "75% (pass)", std::to_string(percent(3, 4)) + "% " + (percent(3, 4) >= 60 ? "(pass)" : "(fail)"));
        report("App helpers", "EDGE: quiz: 2 of 4 correct", "score=2, total=4", "50% (fail)", std::to_string(percent(2, 4)) + "% " + (percent(2, 4) >= 60 ? "(pass)" : "(fail)"));
        report("App helpers", "EDGE: quiz: all wrong", "score=0, total=4", "0% (fail)", std::to_string(percent(0, 4)) + "% " + (percent(0, 4) >= 60 ? "(pass)" : "(fail)"));
    }

    std::cout << "\nTOTAL: " << passed << " / " << total << " passed\n";
    return passed == total ? 0 : 1;
}
