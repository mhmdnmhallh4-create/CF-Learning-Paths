# Learning Paths // Future

**Course:** CF216 - Data Structures

An interactive C++ desktop application (SFML 3) that guides students through 12 learning tracks:
login -> animated learning tree -> YouTube videos -> quiz -> leaderboard, with a robot guide named **NOVA**.
It uses a hand-written linked list, queue, linear/binary search and bubble/selection/insertion/merge sort.

## Team

| # | Student name | University ID |
|---|--------------|---------------|
| 1 | Ahmed Maged Mohamed | 25030423 |
| 2 | Naira Elsayed Mohamed | 25030435 |
| 3 | Shahd Abdelhasseb | 25030378 |
| 4 | Mohamed Sabry Abdelwahab | 25030110 |
| 5 | Mamdoh Tamer | 25030443 |
| 6 | Ahmed Wael Fawzy | 25030083 |

## Repository content

```
1_Source_Code/        main.cpp, DataStructure.h, Visualizer.h, tests/test_datastructure.cpp
2_Project_Report/     Project_Report.pdf, Test_Output.txt, Screenshots/
3_Presentation/       Presentation.html  (open in any browser, use arrow keys)
GitHub_Link.txt       link of this repository
```

## How to run (Windows, Code::Blocks 25.03 + MinGW + SFML 3)

1. Install SFML 3 for MinGW (for example in `C:\SFML`).
2. In Code::Blocks create a new **Console application (C++)** project and add the 3 files from `1_Source_Code`
   (`main.cpp`, `DataStructure.h`, `Visualizer.h`).
3. Project -> Build options:
   - Compiler setting: use **C++17** (`-std=c++17`)
   - Search directories -> Compiler: `C:\SFML\include`
   - Search directories -> Linker: `C:\SFML\lib`
   - Linker settings: `sfml-graphics`, `sfml-window`, `sfml-system`
4. Copy the SFML `.dll` files from `C:\SFML\bin` next to the generated `.exe`.
5. Build -> **Rebuild**, then run with **F9**.

Notes: fonts are loaded from `C:\Windows\Fonts`; NOVA's voice uses Windows PowerShell (Windows only, can be turned off with the Voice button).

## How to use

Enter a name and an ID -> pick a track in the tree -> watch the videos -> take the quiz (pass = 60%) -> see the leaderboard
(sort by score / name / ID / track, find a student by ID).

## Run the tests (no SFML needed)

```
cd 1_Source_Code/tests
g++ -std=c++17 -I.. test_datastructure.cpp -o test_datastructure
./test_datastructure          # Windows: test_datastructure.exe
```
Expected last line: `TOTAL: 55 / 55 passed`
