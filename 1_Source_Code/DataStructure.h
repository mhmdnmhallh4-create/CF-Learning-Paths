#ifndef DATASTRUCTURE_H_INCLUDED
#define DATASTRUCTURE_H_INCLUDED

// ============================================================
//  DataStructure.h  -  pure C++ (no SFML in this file)
//
//  Simple, textbook-style code, in this order:
//    1) Linear search
//    2) Binary search
//    3) Bubble sort
//    4) Selection sort
//    5) Insertion sort
//    6) Linked list
//    7) Queue
//    8) Merge sort
//    9) App data (Student, Track, quiz questions)  <- just data
//
//  "template <typename T>" only means: the same code works for
//  int, double, string ...   (T is the type of the items).
//  The items are compared with  <  and  ==  only.
// ============================================================

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

// ------------------------------------------------------------
//  1) LINEAR SEARCH
//  Look at the items one by one, from the first to the last.
//  Works on any list.   Time: O(n)
//  Returns the index of the item, or -1 if it is not there.
// ------------------------------------------------------------
template <typename T>
int linearSearch(const std::vector<T>& v, const T& target) {
    for (int i = 0; i < (int)v.size(); i++) {
        if (v[i] == target) return i;
    }
    return -1;
}

// ------------------------------------------------------------
//  2) BINARY SEARCH
//  The list MUST be sorted (small -> big).
//  Look at the middle item:
//     equal   -> found it
//     smaller -> search the right half
//     bigger  -> search the left half
//  Every step removes half of the list.   Time: O(log n)
//  Returns the index of the item, or -1 if it is not there.
// ------------------------------------------------------------
template <typename T>
int binarySearch(const std::vector<T>& v, const T& target) {
    int low = 0;
    int high = (int)v.size() - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (v[mid] == target) return mid;
        else if (v[mid] < target) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

// ------------------------------------------------------------
//  3) BUBBLE SORT
//  Compare each two neighbours and swap them if they are in the
//  wrong order. After every round the biggest item is at the end.
//  Time: O(n^2)
// ------------------------------------------------------------
template <typename T>
void bubbleSort(std::vector<T>& v) {
    int n = (int)v.size();
    for (int round = 0; round < n - 1; round++) {
        for (int j = 0; j < n - 1 - round; j++) {
            if (v[j + 1] < v[j]) {
                T temp = v[j];
                v[j] = v[j + 1];
                v[j + 1] = temp;
            }
        }
    }
}

// ------------------------------------------------------------
//  4) SELECTION SORT
//  Find the smallest item in the unsorted part,
//  swap it with the first item of that part, then repeat.
//  Time: O(n^2)
// ------------------------------------------------------------
template <typename T>
void selectionSort(std::vector<T>& v) {
    int n = (int)v.size();
    for (int i = 0; i < n - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < n; j++) {
            if (v[j] < v[smallest]) smallest = j;
        }
        T temp = v[i];
        v[i] = v[smallest];
        v[smallest] = temp;
    }
}

// ------------------------------------------------------------
//  5) INSERTION SORT
//  Take the next item and move it left until it is in its place
//  (like sorting playing cards in your hand).
//  Time: O(n^2)
// ------------------------------------------------------------
template <typename T>
void insertionSort(std::vector<T>& v) {
    int n = (int)v.size();
    for (int i = 1; i < n; i++) {
        T key = v[i];
        int j = i - 1;
        while (j >= 0 && key < v[j]) {
            v[j + 1] = v[j];           // shift the bigger item to the right
            j--;
        }
        v[j + 1] = key;                // put the item in its place
    }
}

// ------------------------------------------------------------
//  6) LINKED LIST
//  A chain of nodes. Every node has:  data  +  pointer to the next node.
//  'head' points to the first node. The last node points to nullptr.
// ------------------------------------------------------------
template <typename T>
struct Node {
    T data;
    Node* next;
};

template <typename T>
class LinkedList {
    Node<T>* head;
    int count;

public:
    LinkedList() {
        head = nullptr;
        count = 0;
    }

    ~LinkedList() {
        while (head != nullptr) {
            Node<T>* temp = head;
            head = head->next;
            delete temp;
        }
    }

    // add a new node at the BEGINNING
    void push_front(const T& value) {
        Node<T>* newNode = new Node<T>;
        newNode->data = value;
        newNode->next = head;
        head = newNode;
        count++;
    }

    // add a new node at the END
    void push_back(const T& value) {
        Node<T>* newNode = new Node<T>;
        newNode->data = value;
        newNode->next = nullptr;
        if (head == nullptr) {
            head = newNode;
        } else {
            Node<T>* current = head;
            while (current->next != nullptr) current = current->next;   // go to the last node
            current->next = newNode;
        }
        count++;
    }

    // delete the LAST node
    void pop_back() {
        if (head == nullptr) return;
        if (head->next == nullptr) {
            delete head;
            head = nullptr;
        } else {
            Node<T>* current = head;
            while (current->next->next != nullptr) current = current->next;
            delete current->next;
            current->next = nullptr;
        }
        count--;
    }

    // pointer to the item at this position (0 = first), or nullptr
    T* at(int index) {
        if (index < 0 || index >= count) return nullptr;
        Node<T>* current = head;
        for (int i = 0; i < index; i++) current = current->next;
        return &current->data;
    }

    int size() const { return count; }

    // copy all the items into a vector
    std::vector<T> toVector() const {
        std::vector<T> v;
        for (Node<T>* current = head; current != nullptr; current = current->next) v.push_back(current->data);
        return v;
    }
};

// ------------------------------------------------------------
//  7) QUEUE   (FIFO = first in, first out, like people in a line)
//  enqueue = add at the back,  dequeue = remove from the front.
//  Built from nodes: 'front' is the first node, 'rear' is the last.
// ------------------------------------------------------------
template <typename T>
class Queue {
    Node<T>* front;
    Node<T>* rear;
    int count;

public:
    Queue() {
        front = nullptr;
        rear = nullptr;
        count = 0;
    }

    ~Queue() { clear(); }

    // add at the back
    void enqueue(const T& value) {
        Node<T>* newNode = new Node<T>;
        newNode->data = value;
        newNode->next = nullptr;
        if (rear == nullptr) {         // empty queue
            front = newNode;
            rear = newNode;
        } else {
            rear->next = newNode;
            rear = newNode;
        }
        count++;
    }

    // remove the first item and give it back in 'out' (false if the queue is empty)
    bool dequeue(T& out) {
        if (front == nullptr) return false;
        Node<T>* temp = front;
        out = temp->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        count--;
        return true;
    }

    bool empty() const { return count == 0; }
    int size() const { return count; }

    void clear() {
        T unused;
        while (dequeue(unused)) {}
    }
};

// ------------------------------------------------------------
//  8) MERGE SORT   (divide and conquer)
//  1) split the list into two halves
//  2) sort each half (by calling mergeSort again)
//  3) merge the two sorted halves: always take the smaller first item
//  Time: O(n log n)
// ------------------------------------------------------------
template <typename T>
void mergeSort(std::vector<T>& v) {
    int n = (int)v.size();
    if (n < 2) return;                         // 0 or 1 item is already sorted

    int mid = n / 2;
    std::vector<T> left(v.begin(), v.begin() + mid);
    std::vector<T> right(v.begin() + mid, v.end());

    mergeSort(left);
    mergeSort(right);

    int i = 0, j = 0, k = 0;
    while (i < (int)left.size() && j < (int)right.size()) {
        if (right[j] < left[i]) v[k++] = right[j++];
        else v[k++] = left[i++];
    }
    while (i < (int)left.size()) v[k++] = left[i++];
    while (j < (int)right.size()) v[k++] = right[j++];
}

// ------------------------------------------------------------
//  small text helpers (used by the search box and the links)
// ------------------------------------------------------------
inline std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

inline bool containsIgnoreCase(const std::string& text, const std::string& key) {
    return toLower(text).find(toLower(key)) != std::string::npos;
}

inline std::string trim(const std::string& s) {
    std::size_t a = 0;
    std::size_t b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) a++;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) b--;
    return s.substr(a, b - a);
}

inline std::string urlEncode(const std::string& s) {
    std::string out;
    char buf[8];
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += static_cast<char>(c);
        else if (c == ' ') out += '+';
        else {
            std::snprintf(buf, sizeof buf, "%%%02X", static_cast<unsigned>(c));
            out += buf;
        }
    }
    return out;
}

// ------------------------------------------------------------
//  9) APP DATA  (just data - not part of the algorithms)
// ------------------------------------------------------------
struct Student {
    std::string name;
    std::string id;
    std::string track = "-";        // track of the best score
    int score = -1;                 // best quiz score in %, -1 = no quiz yet
    std::vector<int> trackBest;     // best score for every track (-1 = not tried)
};

struct Resource {
    std::string title;
    std::string url;
};

struct Question {
    std::string text;
    std::string options[3];
    int correct = 0;                // index of the right option (0..2)
};

struct Track {
    std::string name;
    std::string code;               // short tag shown inside the icon
    std::string description;        // keep it short (2 lines on the card)
    int r = 0, g = 0, b = 0;        // track color
    std::vector<Resource> resources;
    std::vector<Question> questions;
};

// builds a YouTube search link (always valid; replace it with a real playlist link if you want)
inline std::string youtube(const std::string& query) {
    return "https://www.youtube.com/results?search_query=" + urlEncode(query);
}

inline Track makeTrack(const std::string& name, const std::string& code, const std::string& description,
                       int r, int g, int b, const std::vector<std::string>& videos,
                       const std::vector<Question>& questions) {
    Track t;
    t.name = name;
    t.code = code;
    t.description = description;
    t.r = r; t.g = g; t.b = b;
    for (const std::string& title : videos) t.resources.push_back(Resource{title, youtube(title)});
    t.questions = questions;
    return t;
}

// all the tracks, their learning links and quiz questions
inline std::vector<Track> loadTracks() {
    std::vector<Track> t;

    t.push_back(makeTrack(
        "AI", "AI", "Machine learning, neural nets and smart apps.", 139, 92, 246,
        {"Machine Learning for Beginners", "Neural Networks Explained", "Python for AI and Data"},
        {{"What is machine learning?",
          {"Writing HTML pages", "Computers learning patterns from data", "Repairing hardware"}, 1},
         {"Which language is the most popular for AI?", {"Python", "HTML", "CSS"}, 0},
         {"A neural network is inspired by...", {"A hard disk", "A web server", "The human brain"}, 2},
         {"Training a model means...",
          {"Showing it data so it can learn", "Printing its source code", "Turning off the GPU"}, 0}}));

    t.push_back(makeTrack(
        "Data", "DS", "Analyze data, build dashboards, find insights.", 56, 189, 248,
        {"Data Science Full Course", "SQL Tutorial for Beginners", "Data Visualization with Python"},
        {{"Which language is used to query databases?", {"CSS", "Photoshop", "SQL"}, 2},
         {"What does the mean of a dataset tell you?", {"Its file size", "Its average value", "Its color"}, 1},
         {"Which chart is best for a trend over time?", {"Line chart", "Pie chart", "Venn diagram"}, 0},
         {"What is a CSV file?",
          {"A video format", "A plain text table separated by commas", "A security protocol"}, 1}}));

    t.push_back(makeTrack(
        "Cyber Security", "SEC", "Defend systems, networks and people online.", 255, 84, 112,
        {"Cyber Security Full Course", "Ethical Hacking for Beginners", "Network Security Fundamentals"},
        {{"What is phishing?",
          {"Fake messages that trick you into giving data", "A fast internet type", "A backup tool"}, 0},
         {"Which password is the strongest?", {"password123", "Tr!9x#Lp2$vQ", "12345678"}, 1},
         {"What does a firewall do?", {"Cools the CPU", "Edits photos", "Filters network traffic"}, 2},
         {"What does two-factor authentication add?",
          {"A second proof of identity", "A faster login", "A bigger screen"}, 0}}));

    t.push_back(makeTrack(
        "IT", "IT", "Hardware, networks and technical support.", 52, 211, 153,
        {"IT Fundamentals Full Course", "Computer Networking Basics", "CompTIA A+ Full Course"},
        {{"What does RAM do?",
          {"Stores files forever", "Holds data the computer is using now", "Connects to Wi-Fi"}, 1},
         {"What does an IP address identify?", {"A device on a network", "A keyboard layout", "A file type"}, 0},
         {"Which one is an operating system?", {"Chrome", "Excel", "Windows"}, 2},
         {"What does a router do?",
          {"Prints documents", "Connects networks and directs traffic", "Stores backups"}, 1}}));

    t.push_back(makeTrack(
        "Front-End", "FE", "Build the websites users see and click.", 251, 191, 36,
        {"HTML and CSS Full Course", "JavaScript for Beginners", "React JS Crash Course"},
        {{"Which language structures a web page?", {"Python", "HTML", "SQL"}, 1},
         {"What is CSS used for?", {"Styling web pages", "Storing data", "Compiling C++"}, 0},
         {"Which language adds interactivity in the browser?", {"SQL", "Bash", "JavaScript"}, 2},
         {"What is React?",
          {"A database", "A JavaScript library for building UIs", "An operating system"}, 1}}));

    t.push_back(makeTrack(
        "Back-End", "BE", "Servers, databases and APIs behind the scenes.", 244, 114, 182,
        {"Backend Developer Roadmap", "Node.js Crash Course", "REST API Design Tutorial"},
        {{"What does a back-end usually handle?",
          {"Button colors", "Server logic and databases", "Font sizes"}, 1},
         {"What does API stand for?",
          {"Application Programming Interface", "Advanced Page Index", "Applied Program Input"}, 0},
         {"Which one is a database language?", {"HTML", "CSS", "SQL"}, 2},
         {"Which HTTP method usually reads data?", {"GET", "DELETE", "PATCH"}, 0}}));

    t.push_back(makeTrack(
        "Mobile Apps", "APP", "Build Android and iOS apps people carry daily.", 45, 212, 191,
        {"Flutter Crash Course", "Android Development for Beginners", "React Native Tutorial"},
        {{"Which language is used for native Android apps?", {"Kotlin", "COBOL", "Fortran"}, 0},
         {"Flutter apps are written in...", {"Swift", "Dart", "Ruby"}, 1},
         {"What is an APK?", {"An iOS crash log", "An Android app package", "A cloud database"}, 1},
         {"Which company makes iOS?", {"Google", "Microsoft", "Apple"}, 2}}));

    t.push_back(makeTrack(
        "Game Dev", "GD", "Create games with engines, physics and graphics.", 251, 146, 60,
        {"Unity Game Dev for Beginners", "C++ Game Programming with SFML", "Godot Engine Tutorial"},
        {{"What is a game engine?",
          {"A car motor", "A video card driver", "Software with tools to build games"}, 2},
         {"Which engine uses C# scripting?", {"Unity", "Notepad", "Excel"}, 0},
         {"What does FPS measure in games?", {"Frames per second", "Files per server", "Fast pixel sync"}, 0},
         {"What is a sprite?",
          {"A network cable", "A type of compiler", "A 2D image or animation in a game"}, 2}}));

    t.push_back(makeTrack(
        "Cloud & DevOps", "OPS", "Deploy, scale and automate in the cloud.", 96, 165, 250,
        {"Docker for Beginners", "Kubernetes Crash Course", "AWS Cloud Practitioner Course"},
        {{"What does Docker package?",
          {"Applications with their dependencies", "Only images", "Only emails"}, 0},
         {"Which tool manages many containers?", {"Notepad", "Paint", "Kubernetes"}, 2},
         {"What does CI/CD automate?",
          {"Typing speed", "Building, testing and deploying code", "Screen brightness"}, 1},
         {"AWS, Azure and Google Cloud are...", {"Cloud platforms", "Text editors", "Antivirus programs"}, 0}}));

    t.push_back(makeTrack(
        "UI/UX Design", "UX", "Design interfaces people love to use.", 232, 121, 249,
        {"UI UX Design Full Course", "Figma Tutorial for Beginners", "Design Systems Explained"},
        {{"What does UX stand for?", {"User Experience", "Ultra Xtreme", "Unified Xcode"}, 0},
         {"Which tool is popular for interface design?", {"Docker", "Wireshark", "Figma"}, 2},
         {"What is a wireframe?",
          {"A network cable", "A basic layout sketch of a screen", "A color palette only"}, 1},
         {"Good contrast between text and background helps...",
          {"Readability", "Download speed", "Battery life"}, 0}}));

    t.push_back(makeTrack(
        "Embedded & IoT", "IoT", "Program smart devices, sensors and robots.", 163, 230, 53,
        {"Arduino Full Course", "ESP32 Projects for Beginners", "Raspberry Pi Basics"},
        {{"What is an Arduino?", {"A web browser", "A cloud provider", "A microcontroller board"}, 2},
         {"What does a sensor do?",
          {"Measures something from the real world", "Prints pages", "Edits videos"}, 0},
         {"Which protocol is common for tiny IoT messages?", {"JPEG", "MQTT", "BMP"}, 1},
         {"ESP32 is known for built-in...", {"Wi-Fi and Bluetooth", "A printer", "A hard disk"}, 0}}));

    t.push_back(makeTrack(
        "Blockchain", "BC", "Smart contracts, crypto and decentralized apps.", 250, 204, 21,
        {"Blockchain Explained", "Solidity Smart Contracts Course", "Ethereum for Beginners"},
        {{"What is a blockchain?",
          {"A shared ledger of linked blocks", "A single central database", "A video codec"}, 0},
         {"Which language is common for Ethereum smart contracts?", {"HTML", "Solidity", "SQL"}, 1},
         {"What is a smart contract?",
          {"A paper agreement", "A program that runs on a blockchain", "A phone plan"}, 1},
         {"What links each block to the previous one?", {"A cable", "A font", "A hash"}, 2}}));

    return t;
}

// ------------------------------------------------------------
//  SortItem: lets the same simple sorts above sort the students
//  by ANY field. 'key' is a text that sorts in the order we want
//  and 'index' remembers which student it came from.
// ------------------------------------------------------------
struct SortItem {
    std::string key;
    int index;
    bool operator<(const SortItem& other) const {
        if (key != other.key) return key < other.key;
        return index < other.index;
    }
    bool operator==(const SortItem& other) const { return key == other.key && index == other.index; }
};

// number as text with leading zeros, so "7" < "30" works as text: 7 -> "0000000007"
inline std::string padNumber(const std::string& digits) {
    std::string s = digits;
    while (s.size() < 12) s = "0" + s;
    return s;
}

#endif // DATASTRUCTURE_H_INCLUDED
