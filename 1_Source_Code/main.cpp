#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include "DataStructure.h"
#include "Visualizer.h"

// ============================================================
//  main.cpp  -  connects the data (DataStructure.h) with the
//  drawing (Visualizer.h) and decides what each screen does
//
//  What from DataStructure.h is used here:
//    LinkedList      -> all the students + the "recent activity" ticker
//    Queue           -> the quiz questions waiting to be asked
//    Linear search   -> login (is the ID registered?), the search box, rank
//    Binary search   -> "find by ID" on the leaderboard
//    Bubble sort     -> leaderboard by Name  (and tracks A-Z)
//    Selection sort  -> leaderboard by ID
//    Insertion sort  -> leaderboard by Track
//    Merge sort      -> leaderboard by Score, rank, top 3
// ============================================================

enum class Screen { Login, Tracks, Quiz, Result, Leaderboard };
enum class SortMode { Score, Name, Id, Track };

static sf::ContextSettings makeSettings() {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;   // smooth edges
    return settings;
}

static sf::Color trackColor(const Track& t) {
    return sf::Color(static_cast<std::uint8_t>(t.r), static_cast<std::uint8_t>(t.g), static_cast<std::uint8_t>(t.b));
}

class App {
public:
    App()
        : window(sf::VideoMode({static_cast<unsigned>(kWinW), static_cast<unsigned>(kWinH)}), "Learning Paths // Future  [NOVA build 8]",
                 sf::Style::Default, sf::State::Windowed, makeSettings()) {
        window.setFramerateLimit(60);
        window.setMinimumSize(sf::Vector2u(640, 350));
        applyLetterbox();
        fontsOk = loadFonts(fonts);
        if (!fontsOk) return;

        tracks = loadTracks();
        for (const Track& t : tracks) detailDescriptions.push_back(wrapText(fonts.ui, t.description, 14, 196.f));
        leafHover[0] = leafHover[1] = leafHover[2] = leafHover[3] = 0.f;

        // sample students so the leaderboard is not empty (delete this block if you want)
        sample("Ahmed", "2024001", "Data", 75);
        sample("Sara", "2024002", "AI", 100);
        sample("Omar", "2024003", "Cyber Security", 75);
        sample("Mona", "2024004", "Front-End", 50);
        sample("Youssef", "2024005", "Game Dev", 100);
        activity.push_front("Mona scored 50% in Front-End");
        activity.push_front("Sara scored 100% in AI");
        activity.push_front("Youssef scored 100% in Game Dev");

        // login screen
        nameBox = TextBox(makeRect(740, 344, 440, 48), "Your full name", 24, false);
        idBox = TextBox(makeRect(740, 432, 440, 48), "Your student ID", 10, true);
        startBtn = Button(makeRect(740, 520, 440, 54), "Start learning", Theme::cyan, true);

        // shared buttons
        backBtn = Button(makeRect(48, 28, 110, 42), "< Back", sf::Color(130, 150, 210));

        // tree screen
        searchBox = TextBox(makeRect(48, 118, 560, 46), "Search paths...  (data, web, security)", 30, false);
        azBtn = Button(makeRect(624, 118, 120, 46), "A - Z", Theme::violet);
        logoutBtn = Button(makeRect(898, 30, 120, 44), "Log out", sf::Color(130, 150, 210));
        leaderboardBtn = Button(makeRect(1032, 30, 200, 44), "Leaderboard", Theme::magenta, true);
        voiceBtn = Button(makeRect(760, 30, 126, 44), "Voice: EN", Theme::lime);

        // quiz screen
        for (int i = 0; i < 3; i++) {
            optionBtn[i] = Button(makeRect(48, 306.f + 80.f * static_cast<float>(i), 1184, 66), "");
            optionBtn[i].uppercaseLabel = false;
            optionBtn[i].useDisplayFont = false;
            optionBtn[i].leftAlign = true;
        }
        nextBtn = Button(makeRect(972, 596, 260, 60), "Next", Theme::cyan, true);

        // result screen
        continueBtn = Button(makeRect(420, 520, 200, 54), "Continue", Theme::cyan, true);
        boardBtn = Button(makeRect(660, 520, 200, 54), "Leaderboard", Theme::magenta);

        // leaderboard screen
        sortScoreBtn = Button(makeRect(110, 196, 126, 40), "Score", Theme::cyan);
        sortNameBtn = Button(makeRect(246, 196, 126, 40), "Name", Theme::cyan);
        sortIdBtn = Button(makeRect(382, 196, 126, 40), "ID", Theme::cyan);
        sortTrackBtn = Button(makeRect(518, 196, 126, 40), "Track", Theme::cyan);
        findBox = TextBox(makeRect(900, 196, 332, 40), "Find by ID  (binary search)", 10, true);

        resetTree();
    }

    ~App() { stopSpeaking(); }

    bool ready() const { return fontsOk; }

    void run() {
        while (window.isOpen()) {
            time = timer.getElapsedTime().asSeconds();

            while (const std::optional event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) {
                    window.close();
                } else if (event->is<sf::Event::Resized>()) {
                    applyLetterbox();
                } else if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (click->button == sf::Mouse::Button::Left)
                        onClick(window.mapPixelToCoords(click->position));   // window pixels -> design coordinates
                } else if (const auto* typed = event->getIf<sf::Event::TextEntered>()) {
                    onText(typed->unicode);
                } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    onKey(key->code);
                }
            }

            applyLetterbox();                         // cheap, keeps the scaling right at any window size
            mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            update(mousePos);
            draw();
        }
    }

private:
    // ---------------- window and general state ----------------
    sf::RenderWindow window;
    sf::View view;

    // keeps the 1280x700 design and scales it to any window size (black bars if the shape differs)
    void applyLetterbox() {
        view = sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f), sf::Vector2f(kWinW, kWinH)));
        sf::Vector2u size = window.getSize();
        if (size.x == 0 || size.y == 0) return;
        float windowRatio = static_cast<float>(size.x) / static_cast<float>(size.y);
        float viewRatio = kWinW / kWinH;
        float sizeX = 1.f, sizeY = 1.f, posX = 0.f, posY = 0.f;
        if (windowRatio > viewRatio) {
            sizeX = viewRatio / windowRatio;
            posX = (1.f - sizeX) / 2.f;
        } else {
            sizeY = windowRatio / viewRatio;
            posY = (1.f - sizeY) / 2.f;
        }
        view.setViewport(sf::FloatRect(sf::Vector2f(posX, posY), sf::Vector2f(sizeX, sizeY)));
        window.setView(view);
    }

    Fonts fonts;
    Effects fx;                             // click ripples, sparks, confetti
    sf::Vector2f mousePos;
    int voiceMode = 1;                      // NOVA's voice: 0 = off, 1 = English, 2 = Arabic
    std::string lastSayEn;                  // last sentence, so it can be repeated when the voice changes
    std::wstring lastSayAr;
    Button voiceBtn;
    bool fontsOk = false;
    sf::Clock timer;
    float time = 0.f;
    float screenStart = 0.f;                // when the current screen appeared (fade-in)

    Screen screen = Screen::Login;
    std::vector<Screen> history;            // remembers the screens for the Back button

    std::vector<Track> tracks;
    std::vector<std::string> detailDescriptions;

    LinkedList<Student> students;           // LinkedList: all the students
    LinkedList<std::string> activity;       // LinkedList: recent activity, newest first
    Student* current = nullptr;

    // login
    TextBox nameBox, idBox;
    Button startBtn;
    std::string loginError;

    // shared
    Button backBtn;

    // tree screen
    TextBox searchBox;
    Button azBtn, logoutBtn, leaderboardBtn;
    bool sortAZ = false;
    std::vector<int> visible;               // indexes of the tracks that match the search (in tree order)
    std::vector<int> slotOf;                // row of every track in the tree (-1 = hidden)
    int expanded = 0;                       // track whose branches are open (-1 = none)
    int selectedTrack = 0;                  // track used by the quiz
    float treeStart = 0.f;                  // when the tree started growing (intro animation)
    std::vector<float> nodeY, nodeAlpha, branchGrow, nodeHover;   // animated values, one per track
    float leafHover[4];                     // 3 videos + the quiz of the open track

    // NOVA the robot: explains the open track
    int robotFor = -2;                      // which track the robot is talking about (-1 = greeting)
    float robotStart = 0.f;                 // when it started talking (typewriter + wave)
    std::string robotWrapped;

    // NOVA on the login screen
    int loginState = -1;                    // which message NOVA is saying
    float loginStart = 0.f;
    std::string loginWrapped;

    // quiz
    Queue<Question> quizQueue;              // Queue: the questions waiting to be asked
    Question currentQ;
    std::string wrappedQuestion;
    int questionNo = 0, totalQuestions = 0, score = 0, chosen = -1;
    bool answered = false;
    Button optionBtn[3];
    Button nextBtn;

    // result
    int lastPercent = 0, lastRank = 1, totalStudents = 1;
    float resultStart = 0.f;
    Button continueBtn, boardBtn;

    // leaderboard
    std::vector<Student> board;
    std::vector<Student> podium;
    SortMode sortMode = SortMode::Score;
    Button sortScoreBtn, sortNameBtn, sortIdBtn, sortTrackBtn;
    TextBox findBox;
    std::string findResult;
    std::string foundId;

    // ---------------- students ----------------
    Student* addStudent(const std::string& name, const std::string& id) {
        Student s;
        s.name = name;
        s.id = id;
        s.trackBest.assign(tracks.size(), -1);
        students.push_back(s);
        return students.at(students.size() - 1);
    }

    void recordScore(Student* s, int trackIndex, int percent) {
        std::size_t t = static_cast<std::size_t>(trackIndex);
        if (percent > s->trackBest[t]) s->trackBest[t] = percent;
        if (percent > s->score) {
            s->score = percent;
            s->track = tracks[t].name;
        }
    }

    void sample(const std::string& name, const std::string& id, const std::string& trackName, int percent) {
        Student* s = addStudent(name, id);
        std::vector<std::string> names;                       // the track names
        for (const Track& tr : tracks) names.push_back(tr.name);
        int t = linearSearch(names, trackName);               // linear search
        if (t >= 0) recordScore(s, t, percent);
    }

    // ---------------- navigation ----------------
    void unfocusAll() {
        nameBox.focused = idBox.focused = searchBox.focused = findBox.focused = false;
    }

    void go(Screen next) {
        stopSpeaking();
        history.push_back(screen);
        screen = next;
        screenStart = time;
        unfocusAll();
    }

    void goBack() {
        if (!history.empty()) {
            screen = history.back();
            history.pop_back();
        }
        screenStart = time;
        unfocusAll();
    }

    void returnToTracks() {
        while (screen != Screen::Tracks && !history.empty()) goBack();
    }

    // ---------------- logic ----------------
    void tryLogin() {
        std::string name = trim(nameBox.text);
        std::string id = trim(idBox.text);
        if (name.empty() || id.empty()) {
            loginError = "Please enter both your name and your ID.";
            return;
        }
        std::vector<std::string> ids;                         // all the student IDs
        for (const Student& st : students.toVector()) ids.push_back(st.id);
        int pos = linearSearch(ids, id);                      // linear search: is this ID already registered?
        Student* found = students.at(pos);                    // nullptr if pos is -1
        current = found ? found : addStudent(name, id);
        loginError.clear();
        searchBox.text.clear();
        sortAZ = false;
        resetTree();
        go(Screen::Tracks);
    }

    // speaks with the chosen voice (English by default, Arabic if chosen with the Voice button)
    void say(const std::string& en, const std::wstring& ar) {
        lastSayEn = en;
        lastSayAr = ar;
        if (voiceMode == 0) {
            stopSpeaking();
        } else if (voiceMode == 1) {
            speak(en, L"");
        } else {
            speak(en, ar);
        }
    }

    void toggleVoice() {
        voiceMode = (voiceMode + 1) % 3;     // English -> Arabic -> off -> English ...
        voiceBtn.label = voiceMode == 1 ? "Voice: EN" : (voiceMode == 2 ? "Voice: AR" : "Voice: OFF");
        voiceBtn.color = voiceMode == 0 ? sf::Color(130, 150, 210) : (voiceMode == 2 ? Theme::amber : Theme::lime);
        say(lastSayEn, lastSayAr);           // say the current sentence again with the new voice
    }

    void logout() {
        current = nullptr;
        loginState = -1;
        nameBox.text.clear();
        idBox.text.clear();
        loginError.clear();
        goBack();
    }

    // what NOVA says about every track
    static std::string robotSays(const std::string& name) {
        if (name == "AI") return "AI teaches computers to learn from data. Start with Python, then machine learning. Great for smart apps!";
        if (name == "Data") return "Data people turn numbers into answers. Learn SQL and charts, then build dashboards that tell a story.";
        if (name == "Cyber Security") return "Cyber security protects systems from attacks. You will learn networks, passwords and ethical hacking.";
        if (name == "IT") return "IT keeps computers and networks running. Learn hardware, networking and how to fix real problems.";
        if (name == "Front-End") return "Front-end is everything users see. HTML, CSS and JavaScript make pages pretty and interactive.";
        if (name == "Back-End") return "Back-end is the engine behind an app: servers, databases and APIs. Think logic and data.";
        if (name == "Mobile Apps") return "Mobile devs build the apps in everyone's pocket. Learn Android or iOS and ship your own app.";
        if (name == "Game Dev") return "Game dev mixes code, physics and art. Pick an engine, build small games, then go bigger!";
        if (name == "Cloud & DevOps") return "DevOps automates building and deploying software. Learn Linux, Docker and the cloud.";
        if (name == "UI/UX Design") return "UX designers make apps easy and fun to use. Study users, sketch screens and test your ideas.";
        if (name == "Embedded & IoT") return "Embedded code runs tiny devices: sensors, robots, smart homes. Honestly, my favorite path!";
        if (name == "Blockchain") return "Blockchain is a shared ledger nobody can quietly change. Learn smart contracts and Web3.";
        return "";
    }

    // the same explanations in Arabic (written as \u codes so the file stays plain ASCII)
    static std::wstring robotSaysAr(const std::string& name) {
        if (name == "AI") return L"\u0627\u0644\u0630\u0643\u0627\u0621 \u0627\u0644\u0627\u0635\u0637\u0646\u0627\u0639\u064A \u064A\u0639\u0644\u0645 \u0627\u0644\u062D\u0627\u0633\u0648\u0628 \u0623\u0646 \u064A\u062A\u0639\u0644\u0645 \u0645\u0646 \u0627\u0644\u0628\u064A\u0627\u0646\u0627\u062A. \u0627\u0628\u062F\u0623 \u0628\u0628\u0627\u064A\u062B\u0648\u0646 \u062B\u0645 \u062A\u0639\u0644\u0645 \u0627\u0644\u0622\u0644\u0629. \u0645\u0645\u062A\u0627\u0632 \u0644\u0628\u0646\u0627\u0621 \u0627\u0644\u062A\u0637\u0628\u064A\u0642\u0627\u062A \u0627\u0644\u0630\u0643\u064A\u0629!";
        if (name == "Data") return L"\u0639\u0644\u0645 \u0627\u0644\u0628\u064A\u0627\u0646\u0627\u062A \u064A\u062D\u0648\u0644 \u0627\u0644\u0623\u0631\u0642\u0627\u0645 \u0625\u0644\u0649 \u0625\u062C\u0627\u0628\u0627\u062A. \u062A\u0639\u0644\u0645 \u0644\u063A\u0629 \u0625\u0633 \u0643\u064A\u0648 \u0625\u0644 \u0648\u0627\u0644\u0631\u0633\u0648\u0645 \u0627\u0644\u0628\u064A\u0627\u0646\u064A\u0629\u060C \u062B\u0645 \u0627\u0628\u0646 \u0644\u0648\u062D\u0627\u062A \u0645\u0639\u0644\u0648\u0645\u0627\u062A \u062A\u062D\u0643\u064A \u0642\u0635\u0629.";
        if (name == "Cyber Security") return L"\u0627\u0644\u0623\u0645\u0646 \u0627\u0644\u0633\u064A\u0628\u0631\u0627\u0646\u064A \u064A\u062D\u0645\u064A \u0627\u0644\u0623\u0646\u0638\u0645\u0629 \u0645\u0646 \u0627\u0644\u0647\u062C\u0645\u0627\u062A. \u0633\u062A\u062A\u0639\u0644\u0645 \u0627\u0644\u0634\u0628\u0643\u0627\u062A \u0648\u0643\u0644\u0645\u0627\u062A \u0627\u0644\u0645\u0631\u0648\u0631 \u0648\u0627\u0644\u0627\u062E\u062A\u0631\u0627\u0642 \u0627\u0644\u0623\u062E\u0644\u0627\u0642\u064A.";
        if (name == "IT") return L"\u062A\u0642\u0646\u064A\u0629 \u0627\u0644\u0645\u0639\u0644\u0648\u0645\u0627\u062A \u062A\u0628\u0642\u064A \u0627\u0644\u062D\u0648\u0627\u0633\u064A\u0628 \u0648\u0627\u0644\u0634\u0628\u0643\u0627\u062A \u062A\u0639\u0645\u0644. \u062A\u0639\u0644\u0645 \u0627\u0644\u0623\u062C\u0647\u0632\u0629 \u0648\u0627\u0644\u0634\u0628\u0643\u0627\u062A \u0648\u0625\u0635\u0644\u0627\u062D \u0627\u0644\u0645\u0634\u0627\u0643\u0644 \u0627\u0644\u062D\u0642\u064A\u0642\u064A\u0629.";
        if (name == "Front-End") return L"\u0627\u0644\u0648\u0627\u062C\u0647\u0629 \u0627\u0644\u0623\u0645\u0627\u0645\u064A\u0629 \u0647\u064A \u0643\u0644 \u0645\u0627 \u064A\u0631\u0627\u0647 \u0627\u0644\u0645\u0633\u062A\u062E\u062F\u0645. \u0625\u062A\u0634 \u062A\u064A \u0625\u0645 \u0625\u0644 \u0648\u0633\u064A \u0625\u0633 \u0625\u0633 \u0648\u062C\u0627\u0641\u0627 \u0633\u0643\u0631\u064A\u0628\u062A \u062A\u062C\u0639\u0644 \u0627\u0644\u0635\u0641\u062D\u0627\u062A \u062C\u0645\u064A\u0644\u0629 \u0648\u062A\u0641\u0627\u0639\u0644\u064A\u0629.";
        if (name == "Back-End") return L"\u0627\u0644\u0648\u0627\u062C\u0647\u0629 \u0627\u0644\u062E\u0644\u0641\u064A\u0629 \u0647\u064A \u0645\u062D\u0631\u0643 \u0627\u0644\u062A\u0637\u0628\u064A\u0642: \u0627\u0644\u062E\u0648\u0627\u062F\u0645 \u0648\u0642\u0648\u0627\u0639\u062F \u0627\u0644\u0628\u064A\u0627\u0646\u0627\u062A \u0648\u0648\u0627\u062C\u0647\u0627\u062A \u0627\u0644\u0628\u0631\u0645\u062C\u0629. \u0641\u0643\u0631 \u0628\u0627\u0644\u0645\u0646\u0637\u0642 \u0648\u0627\u0644\u0628\u064A\u0627\u0646\u0627\u062A.";
        if (name == "Mobile Apps") return L"\u0645\u0637\u0648\u0631\u0648 \u0627\u0644\u0645\u0648\u0628\u0627\u064A\u0644 \u064A\u0628\u0646\u0648\u0646 \u0627\u0644\u062A\u0637\u0628\u064A\u0642\u0627\u062A \u0627\u0644\u062A\u064A \u0641\u064A \u062C\u064A\u0628 \u0627\u0644\u062C\u0645\u064A\u0639. \u062A\u0639\u0644\u0645 \u0623\u0646\u062F\u0631\u0648\u064A\u062F \u0623\u0648 \u0622\u064A \u0623\u0648 \u0625\u0633 \u0648\u0623\u0637\u0644\u0642 \u062A\u0637\u0628\u064A\u0642\u0643.";
        if (name == "Game Dev") return L"\u062A\u0637\u0648\u064A\u0631 \u0627\u0644\u0623\u0644\u0639\u0627\u0628 \u064A\u062C\u0645\u0639 \u0627\u0644\u0628\u0631\u0645\u062C\u0629 \u0648\u0627\u0644\u0641\u064A\u0632\u064A\u0627\u0621 \u0648\u0627\u0644\u0641\u0646. \u0627\u062E\u062A\u0631 \u0645\u062D\u0631\u0643\u0627\u060C \u0648\u0627\u0628\u0646 \u0623\u0644\u0639\u0627\u0628\u0627 \u0635\u063A\u064A\u0631\u0629\u060C \u062B\u0645 \u0623\u0643\u0628\u0631!";
        if (name == "Cloud & DevOps") return L"\u062F\u064A\u0641 \u0623\u0648\u0628\u0633 \u064A\u0624\u062A\u0645\u062A \u0628\u0646\u0627\u0621 \u0648\u0646\u0634\u0631 \u0627\u0644\u0628\u0631\u0645\u062C\u064A\u0627\u062A. \u062A\u0639\u0644\u0645 \u0644\u064A\u0646\u0643\u0633 \u0648\u062F\u0648\u0643\u0631 \u0648\u0627\u0644\u0633\u062D\u0627\u0628\u0629.";
        if (name == "UI/UX Design") return L"\u0645\u0635\u0645\u0645\u0648 \u062A\u062C\u0631\u0628\u0629 \u0627\u0644\u0645\u0633\u062A\u062E\u062F\u0645 \u064A\u062C\u0639\u0644\u0648\u0646 \u0627\u0644\u062A\u0637\u0628\u064A\u0642\u0627\u062A \u0633\u0647\u0644\u0629 \u0648\u0645\u0645\u062A\u0639\u0629. \u0627\u062F\u0631\u0633 \u0627\u0644\u0645\u0633\u062A\u062E\u062F\u0645\u064A\u0646\u060C \u0648\u0627\u0631\u0633\u0645 \u0627\u0644\u0634\u0627\u0634\u0627\u062A\u060C \u0648\u062C\u0631\u0628 \u0623\u0641\u0643\u0627\u0631\u0643.";
        if (name == "Embedded & IoT") return L"\u0627\u0644\u0628\u0631\u0645\u062C\u0629 \u0627\u0644\u0645\u062F\u0645\u062C\u0629 \u062A\u0634\u063A\u0644 \u0627\u0644\u0623\u062C\u0647\u0632\u0629 \u0627\u0644\u0635\u063A\u064A\u0631\u0629: \u0627\u0644\u062D\u0633\u0627\u0633\u0627\u062A \u0648\u0627\u0644\u0631\u0648\u0628\u0648\u062A\u0627\u062A \u0648\u0627\u0644\u0645\u0646\u0627\u0632\u0644 \u0627\u0644\u0630\u0643\u064A\u0629. \u0648\u0647\u0630\u0627 \u0645\u0633\u0627\u0631\u064A \u0627\u0644\u0645\u0641\u0636\u0644!";
        if (name == "Blockchain") return L"\u0627\u0644\u0628\u0644\u0648\u0643 \u062A\u0634\u064A\u0646 \u0633\u062C\u0644 \u0645\u0634\u062A\u0631\u0643 \u0644\u0627 \u064A\u0645\u0643\u0646 \u062A\u063A\u064A\u064A\u0631\u0647 \u0628\u0633\u0647\u0648\u0644\u0629. \u062A\u0639\u0644\u0645 \u0627\u0644\u0639\u0642\u0648\u062F \u0627\u0644\u0630\u0643\u064A\u0629 \u0648\u062A\u0637\u0628\u064A\u0642\u0627\u062A \u0627\u0644\u0648\u064A\u0628 \u062B\u0644\u0627\u062B\u0629.";
        return L"";
    }

    // the tree starts from the root again and grows out (intro animation)
    void resetTree() {
        robotFor = -2;
        const float rootY = rootPos().y;
        nodeY.assign(tracks.size(), rootY);
        nodeAlpha.assign(tracks.size(), 0.f);
        branchGrow.assign(tracks.size(), 0.f);
        nodeHover.assign(tracks.size(), 0.f);
        expanded = 0;
        treeStart = time;
        rebuildVisible();
    }

    void rebuildVisible() {
        // linear search: check every track, keep the ones that match the search box
        std::vector<int> match;
        for (std::size_t i = 0; i < tracks.size(); i++) {
            if (containsIgnoreCase(tracks[i].name, searchBox.text) || containsIgnoreCase(tracks[i].description, searchBox.text))
                match.push_back(static_cast<int>(i));
        }
        visible.clear();
        if (sortAZ) {
            // bubble sort the matching tracks by name (A to Z)
            std::vector<SortItem> items;
            for (int i : match) items.push_back({toLower(tracks[static_cast<std::size_t>(i)].name), i});
            bubbleSort(items);
            for (const SortItem& item : items) visible.push_back(item.index);
        } else {
            visible = match;
        }
        slotOf.assign(tracks.size(), -1);
        for (std::size_t s = 0; s < visible.size(); s++) slotOf[static_cast<std::size_t>(visible[s])] = static_cast<int>(s);
        if (expanded >= 0 && slotOf[static_cast<std::size_t>(expanded)] < 0)
            expanded = visible.empty() ? -1 : visible[0];
    }

    // ---- tree geometry (design coordinates, window is 1280 x 700) ----
    static sf::Vector2f rootPos() { return sf::Vector2f(118.f, 418.f); }

    float targetY(int slot) const {
        return rootPos().y - static_cast<float>(visible.size()) * 20.f + 20.f + 40.f * static_cast<float>(slot);
    }

    sf::FloatRect nodeRect(int i) const { return makeRect(250.f, nodeY[static_cast<std::size_t>(i)] - 17.f, 240.f, 34.f); }

    float leafTop(int i) const {
        return std::max(186.f, std::min(nodeY[static_cast<std::size_t>(i)] - 146.f, 660.f - 292.f));
    }

    sf::FloatRect leafRect(int i, int k) const {
        return makeRect(620.f, leafTop(i) + 76.f * static_cast<float>(k), 360.f, 64.f);
    }

    // how far leaf k of track i has grown (0..1), leaves grow one after another
    float leafGrowth(int i, int k) const {
        return clamp01((branchGrow[static_cast<std::size_t>(i)] - 0.1f * static_cast<float>(k)) / 0.6f);
    }

    void startQuiz() {
        if (selectedTrack < 0) return;
        const Track& t = tracks[static_cast<std::size_t>(selectedTrack)];
        if (t.questions.empty()) return;
        quizQueue.clear();
        for (const Question& q : t.questions) quizQueue.enqueue(q);
        totalQuestions = static_cast<int>(t.questions.size());
        score = 0;
        questionNo = 0;
        nextQuestion();
        go(Screen::Quiz);
    }

    void nextQuestion() {
        quizQueue.dequeue(currentQ);
        questionNo++;
        answered = false;
        chosen = -1;
        wrappedQuestion = wrapText(fonts.ui, currentQ.text, 26, 1090.f, 1.f, true);
    }

    void finishQuiz() {
        lastPercent = score * 100 / totalQuestions;
        const Track& t = tracks[static_cast<std::size_t>(selectedTrack)];
        recordScore(current, selectedTrack, lastPercent);

        activity.push_front(current->name + " scored " + std::to_string(lastPercent) + "% in " + t.name);
        while (activity.size() > 5) activity.pop_back();      // keep only the 5 newest

        std::vector<Student> all = sortStudents(students.toVector(), SortMode::Score);    // merge sort
        std::vector<std::string> ids;
        for (const Student& st : all) ids.push_back(st.id);
        int pos = linearSearch(ids, current->id);             // linear search: my place in the ranking
        lastRank = pos + 1;
        totalStudents = static_cast<int>(all.size());

        resultStart = time;
        if (lastPercent >= 60) fx.confetti(time);
        go(Screen::Result);
    }

    // ---- sorting the students: build a text key for every student, sort the keys, rebuild the list ----
    static std::string sortKey(const Student& s, SortMode mode) {
        if (mode == SortMode::Score) return padNumber(std::to_string(101 - s.score));   // high score -> small key
        if (mode == SortMode::Name) return toLower(s.name);
        if (mode == SortMode::Id) return padNumber(s.id);
        return toLower(s.track);
    }

    static std::vector<Student> sortStudents(const std::vector<Student>& list, SortMode mode) {
        std::vector<SortItem> items;
        for (std::size_t i = 0; i < list.size(); i++) items.push_back({sortKey(list[i], mode), static_cast<int>(i)});

        if (mode == SortMode::Score) mergeSort(items);
        else if (mode == SortMode::Name) bubbleSort(items);
        else if (mode == SortMode::Id) selectionSort(items);
        else insertionSort(items);

        std::vector<Student> result;
        for (const SortItem& item : items) result.push_back(list[static_cast<std::size_t>(item.index)]);
        return result;
    }

    void refreshBoard() {
        // the table: Score = merge sort, Name = bubble sort, ID = selection sort, Track = insertion sort
        board = sortStudents(students.toVector(), sortMode);

        // top 3: the first three of the score ranking that really have a score
        podium.clear();
        std::vector<Student> ranked = sortStudents(students.toVector(), SortMode::Score);
        for (std::size_t i = 0; i < ranked.size() && podium.size() < 3; i++)
            if (ranked[i].score >= 0) podium.push_back(ranked[i]);

        // binary search needs a list sorted by ID
        findResult.clear();
        foundId.clear();
        std::string key = trim(findBox.text);
        if (!key.empty()) {
            std::vector<Student> byId = sortStudents(students.toVector(), SortMode::Id);   // sorted by ID first
            std::vector<std::string> ids;
            for (const Student& st : byId) ids.push_back(padNumber(st.id));
            int pos = binarySearch(ids, padNumber(key));      // binary search
            if (pos >= 0) {
                foundId = byId[static_cast<std::size_t>(pos)].id;
                findResult = "FOUND: " + uppercase(byId[static_cast<std::size_t>(pos)].name);
            } else {
                findResult = "NO STUDENT WITH THIS ID";
            }
        }
    }

    // ---------------- input ----------------
    void onKey(sf::Keyboard::Key code) {
        if (screen == Screen::Login) {
            if (code == sf::Keyboard::Key::Enter) {
                tryLogin();
            } else if (code == sf::Keyboard::Key::Tab) {
                bool toId = nameBox.focused;
                nameBox.focused = !toId;
                idBox.focused = toId;
            }
        } else if (code == sf::Keyboard::Key::Escape) {
            if (screen == Screen::Result) returnToTracks();
            else if (screen != Screen::Tracks) goBack();
        }
    }

    void onText(char32_t c) {
        switch (screen) {
            case Screen::Login:
                nameBox.handleChar(c);
                idBox.handleChar(c);
                loginError.clear();
                break;
            case Screen::Tracks:
                if (searchBox.focused) {
                    searchBox.handleChar(c);
                    rebuildVisible();
                }
                break;
            case Screen::Leaderboard:
                if (findBox.focused) {
                    findBox.handleChar(c);
                    refreshBoard();
                }
                break;
            default:
                break;
        }
    }

    void onClick(sf::Vector2f m) {
        fx.click(m, time, Theme::cyan);
        switch (screen) {
            case Screen::Login:
                nameBox.focused = nameBox.rect.contains(m);
                idBox.focused = idBox.rect.contains(m);
                if (voiceBtn.contains(m)) toggleVoice();
                else if (startBtn.contains(m)) tryLogin();
                break;

            case Screen::Tracks: {
                searchBox.focused = searchBox.rect.contains(m);
                if (voiceBtn.contains(m)) {
                    toggleVoice();
                } else if (logoutBtn.contains(m)) {
                    logout();
                } else if (leaderboardBtn.contains(m)) {
                    refreshBoard();
                    go(Screen::Leaderboard);
                } else if (azBtn.contains(m)) {
                    sortAZ = !sortAZ;
                    rebuildVisible();
                } else {
                    bool handled = false;
                    if (expanded >= 0) {                              // the leaves of the open branch
                        const Track& t = tracks[static_cast<std::size_t>(expanded)];
                        for (int k = 0; k < 4 && !handled; k++) {
                            if (leafGrowth(expanded, k) > 0.7f && leafRect(expanded, k).contains(m)) {
                                handled = true;
                                if (k < 3) {
                                    if (static_cast<std::size_t>(k) < t.resources.size())
                                        openLink(t.resources[static_cast<std::size_t>(k)].url);
                                } else {
                                    selectedTrack = expanded;
                                    startQuiz();
                                }
                            }
                        }
                    }
                    for (std::size_t slot = 0; slot < visible.size() && !handled; slot++) {
                        int i = visible[slot];
                        if (nodeRect(i).contains(m)) {                // open / close a track
                            expanded = (expanded == i) ? -1 : i;
                            handled = true;
                        }
                    }
                }
                break;
            }

            case Screen::Quiz:
                if (backBtn.contains(m)) {
                    goBack();
                } else if (!answered) {
                    for (int i = 0; i < 3; i++) {
                        if (optionBtn[i].contains(m)) {
                            answered = true;
                            chosen = i;
                            if (i == currentQ.correct) score++;
                            break;
                        }
                    }
                } else if (nextBtn.contains(m)) {
                    if (!quizQueue.empty()) nextQuestion();
                    else finishQuiz();
                }
                break;

            case Screen::Result:
                if (continueBtn.contains(m)) {
                    returnToTracks();
                } else if (boardBtn.contains(m)) {
                    refreshBoard();
                    go(Screen::Leaderboard);
                }
                break;

            case Screen::Leaderboard:
                findBox.focused = findBox.rect.contains(m);
                if (backBtn.contains(m)) {
                    goBack();
                } else if (sortScoreBtn.contains(m)) {
                    sortMode = SortMode::Score;
                    refreshBoard();
                } else if (sortNameBtn.contains(m)) {
                    sortMode = SortMode::Name;
                    refreshBoard();
                } else if (sortIdBtn.contains(m)) {
                    sortMode = SortMode::Id;
                    refreshBoard();
                } else if (sortTrackBtn.contains(m)) {
                    sortMode = SortMode::Track;
                    refreshBoard();
                }
                break;
        }
    }

    // ---------------- animation ----------------
    void update(sf::Vector2f mouse) {
        startBtn.update(mouse);
        backBtn.update(mouse);
        azBtn.update(mouse);
        logoutBtn.update(mouse);
        voiceBtn.update(mouse);
        leaderboardBtn.update(mouse);
        nextBtn.update(mouse);
        continueBtn.update(mouse);
        boardBtn.update(mouse);
        sortScoreBtn.update(mouse);
        sortNameBtn.update(mouse);
        sortIdBtn.update(mouse);
        sortTrackBtn.update(mouse);
        for (Button& b : optionBtn) b.update(answered ? sf::Vector2f(-1000.f, -1000.f) : mouse);

        // tree: nodes fly out of the root one after another, then the open track grows its branches
        float sinceStart = time - treeStart;
        for (std::size_t i = 0; i < tracks.size(); i++) {
            int slot = slotOf[i];
            bool shown = slot >= 0 && sinceStart > 0.06f * static_cast<float>(slot);
            float ty = shown ? targetY(slot) : rootPos().y;
            nodeY[i] += (ty - nodeY[i]) * 0.16f;
            nodeAlpha[i] += ((shown ? 1.f : 0.f) - nodeAlpha[i]) * 0.18f;

            bool open = static_cast<int>(i) == expanded && shown && sinceStart > 0.8f;
            branchGrow[i] += ((open ? 1.f : 0.f) - branchGrow[i]) * 0.10f;

            bool over = screen == Screen::Tracks && shown && nodeRect(static_cast<int>(i)).contains(mouse);
            nodeHover[i] += ((over ? 1.f : 0.f) - nodeHover[i]) * 0.25f;
        }
        for (int k = 0; k < 4; k++) {
            bool over = screen == Screen::Tracks && expanded >= 0 && leafGrowth(expanded, k) > 0.7f &&
                        leafRect(expanded, k).contains(mouse);
            leafHover[k] += ((over ? 1.f : 0.f) - leafHover[k]) * 0.25f;
        }
    }

    // ---------------- drawing ----------------
    void draw() {
        window.clear(Theme::bg0);
        drawBackground(window, time);
        switch (screen) {
            case Screen::Login:       drawLogin(); break;
            case Screen::Tracks:      drawTracks(); break;
            case Screen::Quiz:        drawQuiz(); break;
            case Screen::Result:      drawResult(); break;
            case Screen::Leaderboard: drawLeaderboard(); break;
        }

        fx.draw(window, time);

        // quick fade-in whenever the screen changes
        float fade = 1.f - clamp01((time - screenStart) / 0.3f);
        if (fade > 0.f) {
            sf::RectangleShape veil(sf::Vector2f(kWinW, kWinH));
            veil.setFillColor(sf::Color(4, 6, 16, static_cast<std::uint8_t>(220.f * fade)));
            window.draw(veil);
        }
        window.display();
    }

    void drawLogin() {
        // ---- left side: title + NOVA greets the student ----
        drawNeonText(window, fonts.display, "LEARNING PATHS", 50, sf::Vector2f(60.f, 54.f), Theme::text, 1.25f);
        drawText(window, fonts.mono, "NEURAL LEARNING NETWORK  //  FUTURE EDITION", 14, sf::Vector2f(64.f, 122.f), Theme::cyan, 1.15f);

        sf::Vector2f robotPos(250.f, 440.f);
        drawHex(window, robotPos, 150.f, withAlpha(Theme::violet, 10), withAlpha(Theme::violet, 120), 1.5f, 0.3f, -time * 8.f);
        drawHex(window, robotPos, 200.f, sf::Color::Transparent, withAlpha(Theme::cyan, 70), 1.f, 0.1f, time * 6.f);

        // what NOVA says depends on what the student already typed
        bool hasName = !trim(nameBox.text).empty();
        bool hasId = !trim(idBox.text).empty();
        int state = !loginError.empty() ? 4 : (hasName && hasId) ? 3 : hasName ? 1 : hasId ? 2 : 0;
        if (state != loginState) {
            loginState = state;
            loginStart = time;
            std::string who = trim(nameBox.text);
            if (who.size() > 14) who = who.substr(0, 14);
            std::string say =
                state == 0 ? "Hi! I am NOVA, your learning guide. Tell me your name and your ID to begin." :
                state == 1 ? "Nice to meet you, " + who + "! Now type your student ID." :
                state == 2 ? "Got your ID! And what is your name?" :
                state == 3 ? "Perfect! Press Start learning or hit Enter and let's grow your tree." :
                             "Oops! I need both your name and your ID. Try again!";
            loginWrapped = wrapText(fonts.ui, say, 16, 214.f);
            std::wstring sayAr =
                state == 0 ? L"\u0623\u0647\u0644\u0627! \u0623\u0646\u0627 \u0646\u0648\u0641\u0627\u060C \u0645\u0631\u0634\u062F\u0643 \u0627\u0644\u062A\u0639\u0644\u064A\u0645\u064A. \u0627\u0643\u062A\u0628 \u0627\u0633\u0645\u0643 \u0648\u0631\u0642\u0645\u0643 \u0627\u0644\u062C\u0627\u0645\u0639\u064A \u0644\u0646\u0628\u062F\u0623." :
                state == 1 ? L"\u062A\u0634\u0631\u0641\u062A \u0628\u0645\u0639\u0631\u0641\u062A\u0643 \u064A\u0627 " + widen(who) + L"! \u0627\u0644\u0622\u0646 \u0627\u0643\u062A\u0628 \u0631\u0642\u0645\u0643 \u0627\u0644\u062C\u0627\u0645\u0639\u064A." :
                state == 2 ? L"\u0648\u0635\u0644\u0646\u064A \u0631\u0642\u0645\u0643! \u0648\u0627\u0644\u0622\u0646\u060C \u0645\u0627 \u0647\u0648 \u0627\u0633\u0645\u0643\u061F" :
                state == 3 ? L"\u0645\u0645\u062A\u0627\u0632! \u0627\u0636\u063A\u0637 \u0627\u0628\u062F\u0623 \u0627\u0644\u062A\u0639\u0644\u0645 \u0623\u0648 \u0627\u0636\u063A\u0637 \u0625\u0646\u062A\u0631\u060C \u0648\u0644\u0646\u0628\u0646 \u0634\u062C\u0631\u062A\u0643." :
                             L"\u0639\u0630\u0631\u0627! \u0623\u062D\u062A\u0627\u062C \u0627\u0633\u0645\u0643 \u0648\u0631\u0642\u0645\u0643 \u0645\u0639\u0627. \u062D\u0627\u0648\u0644 \u0645\u0631\u0629 \u0623\u062E\u0631\u0649.";
            this->say(say, sayAr);
        }
        std::size_t chars = static_cast<std::size_t>(std::max(0.f, (time - loginStart) * 34.f));
        bool talking = chars < loginWrapped.size();
        float wave = (time - loginStart) < 1.6f ? 1.f : 0.f;
        sf::Color mood = state == 4 ? Theme::red : Theme::cyan;
        drawRobot(window, robotPos, 1.9f, mood, time, talking, wave, mousePos);
        drawSpeechBubble(window, fonts, makeRect(385.f, 262.f, 250.f, 150.f), 386.f, "NOVA // WELCOME",
                         loginWrapped.substr(0, std::min(chars, loginWrapped.size())), mood, time, talking, 16);

        drawTextLeft(window, fonts.mono, std::to_string(tracks.size()) + " PATHS   //   " + std::to_string(countVideos()) +
                     " VIDEOS   //   " + std::to_string(countQuestions()) + " QUESTIONS", 13, sf::Vector2f(64.f, 660.f), Theme::dim, 1.1f);

        // ---- right side: sign-in card ----
        drawPanel(window, makeRect(700, 100, 520, 500), 26.f, withAlpha(Theme::panel, 235), Theme::edge, 0.5f, 1.5f);

        sf::Vector2f logo(960.f, 178.f);
        drawHex(window, logo, 42.f, withAlpha(Theme::cyan, 40), Theme::cyan, 2.f, 0.8f, time * 20.f);
        drawTextCentered(window, fonts.mono, ">_", 28, logo, Theme::cyan, 1.f, true);

        drawNeonCentered(window, fonts.display, "SIGN IN", 34, sf::Vector2f(960.f, 248.f), Theme::text, 1.25f);
        drawTextCentered(window, fonts.mono, "ENTER YOUR DETAILS TO ENTER THE NETWORK", 13, sf::Vector2f(960.f, 286.f), Theme::cyan, 1.1f);

        drawText(window, fonts.mono, "FULL NAME", 12, sf::Vector2f(740.f, 322.f), Theme::dim, 1.15f);
        nameBox.draw(window, fonts, time);
        drawText(window, fonts.mono, "STUDENT ID  (NUMBERS ONLY)", 12, sf::Vector2f(740.f, 410.f), Theme::dim, 1.15f);
        idBox.draw(window, fonts, time);

        drawTextCentered(window, fonts.ui, loginError, 15, sf::Vector2f(960.f, 498.f), Theme::red);
        startBtn.draw(window, fonts, 18);
        voiceBtn.rect = makeRect(1060, 30, 160, 44);
        voiceBtn.draw(window, fonts, 15);
        drawTextCentered(window, fonts.mono, "TIP: PRESS TAB TO SWITCH FIELDS", 11, sf::Vector2f(960.f, 622.f), Theme::dim, 1.1f);
    }

    int countVideos() const {
        int n = 0;
        for (const Track& t : tracks) n += static_cast<int>(t.resources.size());
        return n;
    }

    int countQuestions() const {
        int n = 0;
        for (const Track& t : tracks) n += static_cast<int>(t.questions.size());
        return n;
    }

    void drawTracks() {
        drawNeonText(window, fonts.display, "YOUR LEARNING TREE", 38, sf::Vector2f(48.f, 22.f), Theme::text, 1.2f);
        if (current)
            drawText(window, fonts.mono, "OPERATOR: " + uppercase(current->name) + "   //   ID " + current->id, 14,
                     sf::Vector2f(50.f, 78.f), Theme::cyan, 1.05f);

        voiceBtn.rect = makeRect(760, 30, 126, 44);
        voiceBtn.draw(window, fonts, 15);
        logoutBtn.draw(window, fonts);
        leaderboardBtn.draw(window, fonts);
        searchBox.draw(window, fonts, time);
        azBtn.filled = sortAZ;
        azBtn.draw(window, fonts);
        drawTextLeft(window, fonts.mono, "CLICK A PATH TO GROW ITS BRANCHES", 12, sf::Vector2f(770.f, 141.f), Theme::dim, 1.1f);
        drawTextRight(window, fonts.mono, std::to_string(visible.size()) + " / " + std::to_string(tracks.size()) + " PATHS",
                      14, sf::Vector2f(1232.f, 141.f), Theme::cyan, 1.1f);

        const sf::Vector2f root = rootPos();

        // 1) trunk: root -> every track
        for (std::size_t i = 0; i < tracks.size(); i++) {
            if (nodeAlpha[i] < 0.02f) continue;
            sf::Color accent = trackColor(tracks[i]);
            float sel = branchGrow[i];
            drawCurve(window, sf::Vector2f(root.x + 46.f, root.y), sf::Vector2f(250.f, nodeY[i]), nodeAlpha[i],
                      lerpColor(fadeColor(accent, 0.42f), accent, sel), 1.4f + 1.6f * sel, time, sel > 0.5f ? 3 : 1,
                      0.13f * static_cast<float>(i));
        }
        drawRootNode(window, fonts, root, time, static_cast<int>(tracks.size()));

        // 2) branches of the open track: track -> 3 videos + quiz
        if (expanded >= 0) {
            std::size_t e = static_cast<std::size_t>(expanded);
            sf::FloatRect nr = nodeRect(expanded);
            sf::Color accent = trackColor(tracks[e]);
            for (int k = 0; k < 4; k++) {
                float g = leafGrowth(expanded, k);
                if (g <= 0.01f) continue;
                sf::FloatRect lr = leafRect(expanded, k);
                float midY = lr.position.y + lr.size.y / 2.f + 2.f * std::sin(time * 1.6f + static_cast<float>(k) * 1.3f);
                drawCurve(window, sf::Vector2f(nr.position.x + nr.size.x + 8.f, nodeY[e]),
                          sf::Vector2f(lr.position.x + (1.f - g) * 40.f, midY), g, k == 3 ? Theme::cyan : accent, 2.2f,
                          time, 2, 0.21f * static_cast<float>(k));
            }
        }

        // 3) the tracks (nodes)
        for (std::size_t i = 0; i < tracks.size(); i++) {
            int best = (current && i < current->trackBest.size()) ? current->trackBest[i] : -1;
            drawTrackNode(window, fonts, nodeRect(static_cast<int>(i)), tracks[i].code, tracks[i].name, trackColor(tracks[i]),
                          nodeHover[i], branchGrow[i], best, nodeAlpha[i], time);
        }

        // 4) leaves (videos and quiz) + details panel
        if (expanded >= 0) {
            std::size_t e = static_cast<std::size_t>(expanded);
            const Track& t = tracks[e];
            sf::Color accent = trackColor(t);
            for (int k = 0; k < 4; k++) {
                float g = leafGrowth(expanded, k);
                if (g <= 0.01f) continue;
                sf::FloatRect lr = leafRect(expanded, k);
                lr.position.x += (1.f - g) * 40.f;
                lr.position.y += 2.f * std::sin(time * 1.6f + static_cast<float>(k) * 1.3f);
                if (k < 3 && static_cast<std::size_t>(k) < t.resources.size()) {
                    drawLeafNode(window, fonts, lr, false, t.resources[static_cast<std::size_t>(k)].title,
                                 "VIDEO 0" + std::to_string(k + 1) + "  //  YOUTUBE", accent, leafHover[k], g * g);
                } else if (k == 3) {
                    drawLeafNode(window, fonts, lr, true, "TAKE THE QUIZ",
                                 std::to_string(t.questions.size()) + " QUESTIONS  //  PASS 60%", Theme::cyan,
                                 leafHover[3], g * g);
                }
            }
            int best = (current && e < current->trackBest.size()) ? current->trackBest[e] : -1;
            drawTrackDetails(window, fonts, makeRect(1000, 186, 232, 330), t.code, t.name, detailDescriptions[e], accent, best,
                             static_cast<int>(t.resources.size()), static_cast<int>(t.questions.size()),
                             branchGrow[e], time);
        }

        if (visible.empty())
            drawTextCentered(window, fonts.mono, "NO PATH MATCHES YOUR SEARCH", 18, sf::Vector2f(640.f, 420.f), Theme::dim, 1.1f);

        // NOVA the robot + its speech bubble (bottom right)
        {
            if (expanded != robotFor) {                   // a new track was opened: say something new
                robotFor = expanded;
                robotStart = time;
                std::string say = "Hi, I am NOVA! Click any path and I will explain it. Then watch a video and take the quiz.";
                std::wstring sayAr = L"\u0623\u0647\u0644\u0627! \u0623\u0646\u0627 \u0646\u0648\u0641\u0627. \u0627\u0636\u063A\u0637 \u0639\u0644\u0649 \u0623\u064A \u0645\u0633\u0627\u0631 \u0648\u0633\u0623\u0634\u0631\u062D\u0647 \u0644\u0643\u060C \u062B\u0645 \u0634\u0627\u0647\u062F \u0641\u064A\u062F\u064A\u0648 \u0648\u0623\u062C\u0628 \u0639\u0646 \u0627\u0644\u0627\u062E\u062A\u0628\u0627\u0631.";
                if (expanded >= 0) {
                    const Track& rt = tracks[static_cast<std::size_t>(expanded)];
                    std::string custom = robotSays(rt.name);
                    say = custom.empty() ? rt.description : custom;
                    sayAr = robotSaysAr(rt.name);
                }
                robotWrapped = wrapText(fonts.ui, say, 12, 128.f);
                this->say(say, sayAr);
            }
            std::size_t chars = static_cast<std::size_t>(std::max(0.f, (time - robotStart) * 38.f));
            bool talking = chars < robotWrapped.size();
            sf::Color accent = expanded >= 0 ? trackColor(tracks[static_cast<std::size_t>(expanded)]) : Theme::cyan;
            float wave = (time - robotStart) < 1.4f ? 1.f : 0.f;
            drawRobot(window, sf::Vector2f(1036.f, 600.f), 0.78f, accent, time, talking, wave, mousePos);
            drawSpeechBubble(window, fonts, makeRect(1082.f, 528.f, 150.f, 142.f), 590.f, "NOVA // GUIDE",
                             robotWrapped.substr(0, std::min(chars, robotWrapped.size())), accent, time, talking);
        }

        // recent activity ticker (LinkedList, newest first)
        std::string line;
        int shown = 0;
        for (const std::string& s : activity.toVector()) {
            if (shown++ == 3) break;
            if (!line.empty()) line += "   //   ";
            line += s;
        }
        drawTextLeft(window, fonts.mono, "LIVE >>", 13, sf::Vector2f(48.f, 685.f), Theme::magenta, 1.1f, true);
        drawTextLeft(window, fonts.mono, line, 13, sf::Vector2f(130.f, 685.f), Theme::dim);
    }

    void drawQuiz() {
        const Track& t = tracks[static_cast<std::size_t>(selectedTrack)];
        sf::Color accent = trackColor(t);
        backBtn.draw(window, fonts);

        drawTextLeft(window, fonts.display,
                     "QUESTION " + std::to_string(questionNo) + " / " + std::to_string(totalQuestions), 24,
                     sf::Vector2f(184.f, 50.f), Theme::text, 1.15f, true);
        drawTextRight(window, fonts.mono, uppercase(t.name) + "  //  QUIZ", 14, sf::Vector2f(1232.f, 50.f), accent, 1.1f);
        drawProgress(window, makeRect(48, 92, 1184, 10),
                     static_cast<float>(questionNo - (answered ? 0 : 1)) / static_cast<float>(totalQuestions), accent);

        drawPanel(window, makeRect(48, 124, 1184, 150), 20.f, withAlpha(Theme::panel, 235), Theme::edge, 0.4f);
        drawText(window, fonts.ui, wrappedQuestion, 26, sf::Vector2f(80.f, 150.f), Theme::text, 1.f, true);

        const std::string letters = "ABC";
        for (int i = 0; i < 3; i++) {
            Button& b = optionBtn[i];
            b.color = Theme::cyan;
            b.filled = false;
            if (answered) {
                if (i == currentQ.correct) { b.color = Theme::lime; b.filled = true; }
                else if (i == chosen)      { b.color = Theme::red; b.filled = true; }
                else                       { b.color = sf::Color(80, 96, 140); }
            }
            b.label = std::string(1, letters[static_cast<std::size_t>(i)]) + "   |   " + currentQ.options[i];
            b.draw(window, fonts, 22);
        }

        if (answered) {
            bool right = chosen == currentQ.correct;
            drawTextLeft(window, fonts.display, right ? "CORRECT!" : "NOT QUITE - THE RIGHT ANSWER IS IN GREEN", 20,
                         sf::Vector2f(48.f, 626.f), right ? Theme::lime : Theme::red, 1.15f, true);
            nextBtn.label = quizQueue.empty() ? "Finish" : "Next";
            nextBtn.draw(window, fonts, 19);
        } else {
            drawTextLeft(window, fonts.mono, "CHOOSE ONE ANSWER", 14, sf::Vector2f(48.f, 626.f), Theme::dim, 1.1f);
        }
    }

    void drawResult() {
        bool passed = lastPercent >= 60;
        sf::Color tone = passed ? Theme::lime : Theme::amber;

        float p = clamp01((time - resultStart) / 1.2f);
        float eased = 1.f - (1.f - p) * (1.f - p) * (1.f - p);
        float fraction = static_cast<float>(lastPercent) / 100.f * eased;
        int shownPercent = static_cast<int>(std::lround(static_cast<float>(lastPercent) * eased));

        drawPanel(window, makeRect(380, 50, 520, 560), 26.f, withAlpha(Theme::panel, 235), Theme::edge, 0.5f);
        drawTextCentered(window, fonts.mono, "QUIZ COMPLETE", 14, sf::Vector2f(640.f, 92.f), Theme::cyan, 1.2f);

        sf::Vector2f center(640.f, 245.f);
        drawRing(window, center, 90.f, 12.f, fraction, tone);
        drawTextCentered(window, fonts.display, std::to_string(shownPercent) + "%", 54, center, Theme::text, 1.f, true);

        std::string message = lastPercent >= 80 ? "EXCELLENT WORK!" : (passed ? "GOOD JOB!" : "KEEP PRACTICING!");
        drawNeonCentered(window, fonts.display, message, 30, sf::Vector2f(640.f, 382.f), tone, 1.2f);
        drawTextCentered(window, fonts.ui, "You answered " + std::to_string(score) + " of " + std::to_string(totalQuestions) + " correctly",
                         18, sf::Vector2f(640.f, 428.f), Theme::dim);
        drawTextCentered(window, fonts.mono, "RANK #" + std::to_string(lastRank) + " OF " + std::to_string(totalStudents), 15,
                         sf::Vector2f(640.f, 462.f), Theme::cyan, 1.2f, true);

        continueBtn.draw(window, fonts, 18);
        boardBtn.draw(window, fonts, 18);
    }

    void drawLeaderboard() {
        backBtn.draw(window, fonts);
        drawNeonText(window, fonts.display, "LEADERBOARD", 36, sf::Vector2f(184.f, 24.f), Theme::text, 1.2f);

        // top 3 students
        const sf::Color medal[3] = {Theme::amber, sf::Color(190, 205, 230), sf::Color(235, 140, 80)};
        for (std::size_t i = 0; i < 3; i++) {
            sf::FloatRect r = makeRect(48.f + static_cast<float>(i) * 402.f, 92.f, 380.f, 84.f);
            if (i < podium.size()) {
                const Student& s = podium[i];
                drawPodiumCard(window, fonts, r, "#" + std::to_string(i + 1), s.name, uppercase(s.track),
                               std::to_string(s.score) + "%", medal[i], 0.5f);
            } else {
                drawPodiumCard(window, fonts, r, "#" + std::to_string(i + 1), "---", "NO DATA YET", "--",
                               sf::Color(80, 96, 140), 0.f);
            }
        }

        drawTextLeft(window, fonts.mono, "SORT BY", 13, sf::Vector2f(48.f, 216.f), Theme::dim, 1.1f);
        sortScoreBtn.filled = sortMode == SortMode::Score;
        sortNameBtn.filled = sortMode == SortMode::Name;
        sortIdBtn.filled = sortMode == SortMode::Id;
        sortTrackBtn.filled = sortMode == SortMode::Track;
        sortScoreBtn.draw(window, fonts, 15);
        sortNameBtn.draw(window, fonts, 15);
        sortIdBtn.draw(window, fonts, 15);
        sortTrackBtn.draw(window, fonts, 15);
        findBox.draw(window, fonts, time);

        std::string info = sortMode == SortMode::Score ? "MERGE SORT  -  HIGHEST SCORE FIRST"
                         : sortMode == SortMode::Name  ? "BUBBLE SORT  -  NAME A TO Z"
                         : sortMode == SortMode::Id    ? "SELECTION SORT  -  SMALLEST ID FIRST"
                                                       : "INSERTION SORT  -  TRACK A TO Z";
        drawTextLeft(window, fonts.mono, info, 13, sf::Vector2f(48.f, 252.f), Theme::cyan, 1.1f);
        drawTextRight(window, fonts.mono, findResult, 13, sf::Vector2f(1232.f, 252.f),
                      foundId.empty() ? Theme::red : Theme::lime, 1.1f);

        drawPanel(window, makeRect(48, 268, 1184, 410), 20.f, withAlpha(Theme::panel, 235), Theme::edge, 0.3f);
        const sf::Color head = Theme::dim;
        drawTextLeft(window, fonts.mono, "#", 13, sf::Vector2f(84.f, 292.f), head, 1.1f, true);
        drawTextLeft(window, fonts.mono, "NAME", 13, sf::Vector2f(150.f, 292.f), head, 1.1f, true);
        drawTextLeft(window, fonts.mono, "ID", 13, sf::Vector2f(440.f, 292.f), head, 1.1f, true);
        drawTextLeft(window, fonts.mono, "BEST TRACK", 13, sf::Vector2f(620.f, 292.f), head, 1.1f, true);
        drawTextLeft(window, fonts.mono, "SCORE", 13, sf::Vector2f(900.f, 292.f), head, 1.1f, true);

        const std::size_t maxRows = 8;
        for (std::size_t i = 0; i < board.size() && i < maxRows; i++) {
            const Student& s = board[i];
            float mid = 332.f + 40.f * static_cast<float>(i);

            if (current && s.id == current->id)
                drawPanel(window, makeRect(64, mid - 17.f, 1152, 34), 8.f, withAlpha(Theme::cyan, 26),
                          withAlpha(Theme::cyan, 90), 0.f, 1.f, false);
            if (!foundId.empty() && s.id == foundId)
                drawPanel(window, makeRect(64, mid - 17.f, 1152, 34), 8.f, withAlpha(Theme::lime, 30),
                          withAlpha(Theme::lime, 140), 0.4f, 1.f, false);

            sf::Color rank = (sortMode == SortMode::Score && i == 0) ? Theme::amber : Theme::text;
            drawTextLeft(window, fonts.display, std::to_string(i + 1), 19, sf::Vector2f(84.f, mid), rank, 1.f, true);
            drawTextLeft(window, fonts.ui, s.name, 19, sf::Vector2f(150.f, mid), Theme::text);
            drawTextLeft(window, fonts.mono, s.id, 16, sf::Vector2f(440.f, mid), Theme::dim);
            drawTextLeft(window, fonts.ui, s.track, 19, sf::Vector2f(620.f, mid), Theme::text);

            float f = s.score < 0 ? 0.f : static_cast<float>(s.score) / 100.f;
            sf::Color bar = s.score >= 60 ? Theme::lime : Theme::cyan;
            drawProgress(window, makeRect(900, mid - 4.f, 190, 8), f, bar);
            drawTextRight(window, fonts.display, s.score >= 0 ? std::to_string(s.score) + "%" : "--", 18,
                          sf::Vector2f(1200.f, mid), s.score >= 60 ? Theme::lime : Theme::text, 1.f, true);
        }
        if (board.size() > maxRows)
            drawTextLeft(window, fonts.mono, "... AND " + std::to_string(board.size() - maxRows) + " MORE", 13,
                         sf::Vector2f(84.f, 656.f), Theme::dim, 1.1f);
    }
};

int main() {
    App app;
    if (!app.ready()) {
        std::cerr << "Could not load a font from C:/Windows/Fonts\n";
        return 1;
    }
    app.run();
    return 0;
}
