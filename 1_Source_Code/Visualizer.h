#ifndef VISUALIZER_H_INCLUDED
#define VISUALIZER_H_INCLUDED

// ============================================================
//  Visualizer.h  -  everything about the look (SFML 3):
//  neon theme, animated background, chamfered "HUD" panels,
//  glowing buttons, text boxes, rings, progress bars, cards
// ============================================================

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <cstdint>
#include <initializer_list>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef NOGDI
        #define NOGDI
    #endif
    #include <windows.h>
    #include <shellapi.h>
#endif

constexpr float kWinW = 1280.f;
constexpr float kWinH = 700.f;
constexpr float kPi = 3.14159265f;

// ------------------------------------------------------------
//  Colors  (change them here and the whole app changes)
// ------------------------------------------------------------
namespace Theme {
    const sf::Color bg0(4, 6, 16);
    const sf::Color bg1(12, 14, 38);
    const sf::Color panel(10, 16, 38);
    const sf::Color panelHi(18, 28, 64);
    const sf::Color field(6, 10, 26);
    const sf::Color edge(40, 70, 124);
    const sf::Color cyan(0, 229, 255);
    const sf::Color violet(150, 92, 255);
    const sf::Color magenta(255, 60, 190);
    const sf::Color lime(80, 255, 170);
    const sf::Color amber(255, 200, 60);
    const sf::Color red(255, 84, 112);
    const sf::Color text(226, 240, 255);
    const sf::Color dim(122, 148, 190);
}

// ------------------------------------------------------------
//  Small helpers
// ------------------------------------------------------------
inline sf::FloatRect makeRect(float x, float y, float w, float h) {
    return sf::FloatRect(sf::Vector2f(x, y), sf::Vector2f(w, h));
}

inline float clamp01(float x) { return std::max(0.f, std::min(1.f, x)); }
inline float fract(float x) { return x - std::floor(x); }

inline sf::Color lerpColor(sf::Color a, sf::Color b, float t) {
    auto mix = [t](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t);
    };
    return sf::Color(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a));
}

inline sf::Color lighten(sf::Color c, float amount) {
    return lerpColor(c, sf::Color(255, 255, 255, c.a), amount);
}

inline sf::Color withAlpha(sf::Color c, int alpha) {
    c.a = static_cast<std::uint8_t>(std::max(0, std::min(255, alpha)));
    return c;
}

// multiplies the alpha of a color (0 = invisible, 1 = unchanged)
inline sf::Color fadeColor(sf::Color c, float k) {
    c.a = static_cast<std::uint8_t>(std::max(0.f, std::min(255.f, static_cast<float>(c.a) * k)));
    return c;
}

inline std::string uppercase(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
    return s;
}

inline void openLink(const std::string& url) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    (void)url;
#endif
}

// ------------------------------------------------------------
//  Voice for NOVA (Windows only): uses the built-in Windows speech
//  through a hidden PowerShell, so no extra libraries are needed.
//  speak() stops the previous sentence first. On other systems it does nothing.
// ------------------------------------------------------------
#ifdef _WIN32
inline PROCESS_INFORMATION& speechProcess() {
    static PROCESS_INFORMATION pi = PROCESS_INFORMATION();
    return pi;
}
#endif

inline void stopSpeaking() {
#ifdef _WIN32
    PROCESS_INFORMATION& pi = speechProcess();
    if (pi.hProcess) {
        TerminateProcess(pi.hProcess, 0);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        pi = PROCESS_INFORMATION();
    }
#endif
}

// plain ASCII text -> wide text
inline std::wstring widen(const std::string& s) {
    return std::wstring(s.begin(), s.end());
}

// keep only safe characters (names are typed by the user): letters, digits, Arabic letters, simple punctuation
inline std::wstring cleanForSpeech(const std::wstring& text) {
    std::wstring clean;
    for (wchar_t ch : text) {
        bool ascii = (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9');
        bool arabic = ch >= 0x0600 && ch <= 0x06FF;
        if (ascii || arabic || ch == L' ' || ch == L'.' || ch == L',' || ch == L'!' || ch == L'?' || ch == L'-') clean += ch;
        else if (ch == L'&' || ch == L'/' || ch == L'\n') clean += L' ';
    }
    return clean;
}

// Says the Arabic text with an Arabic Windows voice if one is installed,
// otherwise says the English text with the default voice.
// It writes a small PowerShell script into the Temp folder and runs it hidden.
// If something goes wrong the reason is saved in  %TEMP%\nova_speech_error.txt
inline void speak(const std::string& english, const std::wstring& arabic) {
#ifdef _WIN32
    stopSpeaking();
    std::wstring en = cleanForSpeech(widen(english));
    std::wstring ar = cleanForSpeech(arabic);
    if (en.empty() && ar.empty()) return;

    std::wstring script =
        L"try {\r\n"
        L"  Add-Type -AssemblyName System.Speech\r\n"
        L"  $s = New-Object System.Speech.Synthesis.SpeechSynthesizer\r\n"
        L"  $s.Volume = 100\r\n"
        L"  $ar = '" + ar + L"'\r\n"
        L"  $en = '" + en + L"'\r\n"
        L"  $v = $s.GetInstalledVoices() | Where-Object { $_.Enabled -and $_.VoiceInfo.Culture.TwoLetterISOLanguageName -eq 'ar' } | Select-Object -First 1\r\n"
        L"  if ($v -and $ar -ne '') { $s.SelectVoice($v.VoiceInfo.Name); $s.Speak($ar) } else { $s.Speak($en) }\r\n"
        L"} catch { $_ | Out-File -FilePath (Join-Path $env:TEMP 'nova_speech_error.txt') }\r\n";

    // save the script as UTF-8 with BOM (so PowerShell reads the Arabic letters correctly)
    wchar_t tempDir[MAX_PATH + 1] = {0};
    GetTempPathW(MAX_PATH, tempDir);
    static int counter = 0;
    counter = (counter + 1) % 4;                         // a few file names, so a file is never still in use
    std::wstring path = std::wstring(tempDir) + L"nova_speak_" + std::to_wstring(counter) + L".ps1";

    int bytes = WideCharToMultiByte(CP_UTF8, 0, script.c_str(), static_cast<int>(script.size()), nullptr, 0, nullptr, nullptr);
    std::string utf8(static_cast<std::size_t>(bytes > 0 ? bytes : 0), '\0');
    if (bytes > 0)
        WideCharToMultiByte(CP_UTF8, 0, script.c_str(), static_cast<int>(script.size()), &utf8[0], bytes, nullptr, nullptr);
    {
        std::string data = "\xEF\xBB\xBF" + utf8;
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        DWORD written = 0;
        WriteFile(file, data.data(), static_cast<DWORD>(data.size()), &written, nullptr);
        CloseHandle(file);
    }

    std::wstring cmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"" + path + L"\"";
    STARTUPINFOW si = STARTUPINFOW();
    si.cb = sizeof(si);
    PROCESS_INFORMATION& pi = speechProcess();
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
        pi = PROCESS_INFORMATION();
#else
    (void)english;
    (void)arabic;
#endif
}

inline sf::Vertex makeVertex(float x, float y, sf::Color c) {
    sf::Vertex v;
    v.position = sf::Vector2f(x, y);
    v.color = c;
    return v;
}

// ------------------------------------------------------------
//  Fonts (uses the fonts that already exist on Windows)
//    ui      : normal text            display : titles and buttons
//    mono    : small HUD labels
// ------------------------------------------------------------
struct Fonts {
    sf::Font ui;
    sf::Font display;
    sf::Font mono;
};

inline bool tryOpenFont(sf::Font& font, std::initializer_list<const char*> paths) {
    for (const char* p : paths)
        if (font.openFromFile(p)) return true;
    return false;
}

inline bool loadFonts(Fonts& f) {
    bool a = tryOpenFont(f.ui, {"C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf",
                                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "arial.ttf"});
    bool b = tryOpenFont(f.display, {"C:/Windows/Fonts/bahnschrift.ttf", "C:/Windows/Fonts/segoeuib.ttf",
                                     "C:/Windows/Fonts/arialbd.ttf",
                                     "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "arial.ttf"});
    bool c = tryOpenFont(f.mono, {"C:/Windows/Fonts/consola.ttf", "C:/Windows/Fonts/cour.ttf",
                                  "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", "arial.ttf"});
    return a && b && c;
}

// ------------------------------------------------------------
//  Text helpers  (spacing: 1 = normal, 1.2 = wider letters)
// ------------------------------------------------------------
inline sf::Text makeText(const sf::Font& font, const std::string& s, unsigned size, sf::Color color,
                         float spacing = 1.f, bool bold = false) {
    sf::Text t(font, s, size);
    t.setFillColor(color);
    t.setLetterSpacing(spacing);
    if (bold) t.setStyle(sf::Text::Bold);
    return t;
}

inline void drawText(sf::RenderWindow& w, const sf::Font& font, const std::string& s, unsigned size,
                     sf::Vector2f topLeft, sf::Color color, float spacing = 1.f, bool bold = false) {
    sf::Text t = makeText(font, s, size, color, spacing, bold);
    t.setPosition(topLeft);
    w.draw(t);
}

inline float textWidth(const sf::Font& font, const std::string& s, unsigned size, float spacing = 1.f,
                       bool bold = false) {
    sf::Text t = makeText(font, s, size, sf::Color::White, spacing, bold);
    sf::FloatRect b = t.getLocalBounds();
    return b.position.x + b.size.x;
}

// left edge at 'leftMiddle.x', vertically centered on 'leftMiddle.y'
inline void drawTextLeft(sf::RenderWindow& w, const sf::Font& font, const std::string& s, unsigned size,
                         sf::Vector2f leftMiddle, sf::Color color, float spacing = 1.f, bool bold = false) {
    drawText(w, font, s, size, sf::Vector2f(leftMiddle.x, leftMiddle.y - font.getLineSpacing(size) / 2.f), color,
             spacing, bold);
}

inline void drawTextRight(sf::RenderWindow& w, const sf::Font& font, const std::string& s, unsigned size,
                          sf::Vector2f rightMiddle, sf::Color color, float spacing = 1.f, bool bold = false) {
    float width = textWidth(font, s, size, spacing, bold);
    drawText(w, font, s, size, sf::Vector2f(rightMiddle.x - width, rightMiddle.y - font.getLineSpacing(size) / 2.f),
             color, spacing, bold);
}

inline void drawTextCentered(sf::RenderWindow& w, const sf::Font& font, const std::string& s, unsigned size,
                             sf::Vector2f center, sf::Color color, float spacing = 1.f, bool bold = false) {
    sf::Text t = makeText(font, s, size, color, spacing, bold);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(sf::Vector2f(b.position.x + b.size.x / 2.f, 0.f));
    t.setPosition(sf::Vector2f(center.x, center.y - font.getLineSpacing(size) / 2.f));
    w.draw(t);
}

// big title with a soft neon halo
inline void drawNeonText(sf::RenderWindow& w, const sf::Font& font, const std::string& s, unsigned size,
                         sf::Vector2f topLeft, sf::Color color, float spacing = 1.15f) {
    const float o = 1.6f;
    const sf::Vector2f offsets[4] = {sf::Vector2f(-o, 0.f), sf::Vector2f(o, 0.f), sf::Vector2f(0.f, -o),
                                     sf::Vector2f(0.f, o)};
    for (const sf::Vector2f& d : offsets)
        drawText(w, font, s, size, topLeft + d, fadeColor(color, 0.22f), spacing, true);
    drawText(w, font, s, size, topLeft, color, spacing, true);
}

inline void drawNeonCentered(sf::RenderWindow& w, const sf::Font& font, const std::string& s, unsigned size,
                             sf::Vector2f center, sf::Color color, float spacing = 1.15f) {
    float width = textWidth(font, s, size, spacing, true);
    drawNeonText(w, font, s, size, sf::Vector2f(center.x - width / 2.f, center.y - font.getLineSpacing(size) / 2.f),
                 color, spacing);
}

// puts line breaks in the text so it fits inside 'maxWidth' pixels
inline std::string wrapText(const sf::Font& font, const std::string& s, unsigned size, float maxWidth,
                            float spacing = 1.f, bool bold = false) {
    std::istringstream in(s);
    std::string word, line, result;
    while (in >> word) {
        std::string test = line.empty() ? word : line + " " + word;
        if (textWidth(font, test, size, spacing, bold) <= maxWidth) {
            line = test;
        } else {
            if (!line.empty()) result += line + "\n";
            line = word;
        }
    }
    return result + line;
}

// shortens the text with "..." until it fits inside 'maxWidth' pixels
inline std::string fitText(const sf::Font& font, std::string s, unsigned size, float maxWidth, float spacing = 1.f,
                           bool bold = false) {
    if (textWidth(font, s, size, spacing, bold) <= maxWidth) return s;
    while (!s.empty() && textWidth(font, s + "...", size, spacing, bold) > maxWidth) s.pop_back();
    return s + "...";
}

// ------------------------------------------------------------
//  Shapes
// ------------------------------------------------------------
inline void drawLine(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    sf::RectangleShape r(sf::Vector2f(len, thickness));
    r.setOrigin(sf::Vector2f(0.f, thickness / 2.f));
    r.setPosition(a);
    r.setRotation(sf::radians(std::atan2(dy, dx)));
    r.setFillColor(color);
    w.draw(r);
}

// rectangle with two cut corners (top-left and bottom-right)
inline sf::ConvexShape cutShape(sf::Vector2f size, float cut) {
    sf::ConvexShape s(6);
    s.setPoint(0, sf::Vector2f(cut, 0.f));
    s.setPoint(1, sf::Vector2f(size.x, 0.f));
    s.setPoint(2, sf::Vector2f(size.x, size.y - cut));
    s.setPoint(3, sf::Vector2f(size.x - cut, size.y));
    s.setPoint(4, sf::Vector2f(0.f, size.y));
    s.setPoint(5, sf::Vector2f(0.f, cut));
    return s;
}

// HUD panel: dark glass + neon edge (+ glow 0..1) + small decoration marks
inline void drawPanel(sf::RenderWindow& w, sf::FloatRect r, float cut, sf::Color fill, sf::Color edge,
                      float glow = 0.f, float thickness = 1.5f, bool shadow = true) {
    float c = std::min(cut, std::min(r.size.x, r.size.y) / 3.f);
    if (shadow) {
        sf::ConvexShape s = cutShape(r.size, c);
        s.setPosition(sf::Vector2f(r.position.x, r.position.y + 8.f));
        s.setFillColor(sf::Color(0, 0, 0, 90));
        w.draw(s);
    }
    if (glow > 0.f) {
        for (int i = 3; i >= 1; --i) {
            sf::ConvexShape g = cutShape(r.size, c);
            g.setPosition(r.position);
            g.setFillColor(sf::Color::Transparent);
            g.setOutlineThickness(2.f * static_cast<float>(i) + 1.f);
            g.setOutlineColor(withAlpha(edge, static_cast<int>(glow * 70.f / static_cast<float>(i))));
            w.draw(g);
        }
    }
    sf::ConvexShape s = cutShape(r.size, c);
    s.setPosition(r.position);
    s.setFillColor(fill);
    s.setOutlineThickness(thickness);
    s.setOutlineColor(edge);
    w.draw(s);

    if (r.size.x > 160.f && r.size.y > 50.f) {            // tiny HUD marks in the top-right corner
        sf::Color mark = lighten(edge, 0.35f);
        float x = r.position.x + r.size.x;
        drawLine(w, sf::Vector2f(x - 40.f, r.position.y + 8.f), sf::Vector2f(x - 14.f, r.position.y + 8.f), 2.f, mark);
        drawLine(w, sf::Vector2f(x - 40.f, r.position.y + 14.f), sf::Vector2f(x - 28.f, r.position.y + 14.f), 2.f,
                 fadeColor(mark, 0.6f));
    }
}

inline void drawHex(sf::RenderWindow& w, sf::Vector2f center, float radius, sf::Color fill, sf::Color edge,
                    float thickness, float glow, float rotationDeg = 0.f) {
    sf::CircleShape hex(radius, 6);
    hex.setOrigin(sf::Vector2f(radius, radius));
    hex.setPosition(center);
    hex.setRotation(sf::degrees(rotationDeg));
    if (glow > 0.f) {
        for (int i = 3; i >= 1; --i) {
            hex.setFillColor(sf::Color::Transparent);
            hex.setOutlineThickness(2.f * static_cast<float>(i) + 1.f);
            hex.setOutlineColor(withAlpha(edge, static_cast<int>(glow * 70.f / static_cast<float>(i))));
            w.draw(hex);
        }
    }
    hex.setFillColor(fill);
    hex.setOutlineThickness(thickness);
    hex.setOutlineColor(edge);
    w.draw(hex);
}

inline void drawProgress(sf::RenderWindow& w, sf::FloatRect r, float fraction, sf::Color color) {
    sf::RectangleShape back(r.size);
    back.setPosition(r.position);
    back.setFillColor(Theme::field);
    back.setOutlineThickness(1.f);
    back.setOutlineColor(withAlpha(color, 70));
    w.draw(back);
    fraction = clamp01(fraction);
    if (fraction > 0.f) {
        sf::RectangleShape glowBar(sf::Vector2f(r.size.x * fraction, r.size.y + 6.f));
        glowBar.setPosition(sf::Vector2f(r.position.x, r.position.y - 3.f));
        glowBar.setFillColor(withAlpha(color, 28));
        w.draw(glowBar);
        sf::RectangleShape bar(sf::Vector2f(r.size.x * fraction, r.size.y));
        bar.setPosition(r.position);
        bar.setFillColor(color);
        w.draw(bar);
        sf::RectangleShape tip(sf::Vector2f(3.f, r.size.y + 4.f));
        tip.setPosition(sf::Vector2f(r.position.x + r.size.x * fraction - 3.f, r.position.y - 2.f));
        tip.setFillColor(lighten(color, 0.7f));
        w.draw(tip);
    }
}

// circular progress (starts at the top, goes clockwise)
inline void drawRing(sf::RenderWindow& w, sf::Vector2f center, float radius, float thickness, float fraction,
                     sf::Color color) {
    auto strip = [&](float frac, sf::Color c, float th) {
        if (frac <= 0.f) return;
        sf::VertexArray va(sf::PrimitiveType::TriangleStrip);
        int n = std::max(2, static_cast<int>(120.f * frac));
        for (int i = 0; i <= n; ++i) {
            float a = -kPi / 2.f + 2.f * kPi * frac * static_cast<float>(i) / static_cast<float>(n);
            float co = std::cos(a);
            float si = std::sin(a);
            va.append(makeVertex(center.x + co * (radius + th / 2.f), center.y + si * (radius + th / 2.f), c));
            va.append(makeVertex(center.x + co * (radius - th / 2.f), center.y + si * (radius - th / 2.f), c));
        }
        w.draw(va);
    };
    strip(1.f, withAlpha(color, 34), thickness);
    strip(fraction, withAlpha(color, 46), thickness + 14.f);
    strip(fraction, withAlpha(color, 90), thickness + 7.f);
    strip(fraction, color, thickness);
}

// ------------------------------------------------------------
//  Animated background: gradient, glowing orbs, moving neon grid,
//  floating particles and a slow scan line
// ------------------------------------------------------------
inline void drawBackground(sf::RenderWindow& w, float time) {
    const float W = kWinW;
    const float H = kWinH;

    sf::VertexArray bg(sf::PrimitiveType::TriangleStrip, 4);
    bg[0].position = sf::Vector2f(0.f, 0.f);
    bg[1].position = sf::Vector2f(W, 0.f);
    bg[2].position = sf::Vector2f(0.f, H);
    bg[3].position = sf::Vector2f(W, H);
    bg[0].color = Theme::bg0;
    bg[1].color = Theme::bg0;
    bg[2].color = Theme::bg1;
    bg[3].color = Theme::bg1;
    w.draw(bg);

    sf::CircleShape orb(320.f, 72);
    orb.setOrigin(sf::Vector2f(320.f, 320.f));
    orb.setFillColor(sf::Color(110, 60, 255, 26));
    orb.setPosition(sf::Vector2f(180.f + 70.f * std::sin(time * 0.30f), 60.f + 40.f * std::cos(time * 0.25f)));
    w.draw(orb);
    orb.setFillColor(sf::Color(0, 220, 255, 20));
    orb.setPosition(sf::Vector2f(W - 160.f + 60.f * std::cos(time * 0.27f), H - 80.f + 40.f * std::sin(time * 0.33f)));
    w.draw(orb);
    orb.setFillColor(sf::Color(255, 60, 190, 14));
    orb.setPosition(sf::Vector2f(W * 0.62f + 80.f * std::sin(time * 0.21f), 40.f + 30.f * std::cos(time * 0.4f)));
    w.draw(orb);

    // perspective grid floor
    const float horizon = H * 0.58f;
    sf::VertexArray lines(sf::PrimitiveType::Lines);
    for (int i = -16; i <= 16; ++i) {
        float x0 = W / 2.f + static_cast<float>(i) * 34.f;
        float x1 = W / 2.f + static_cast<float>(i) * 200.f;
        lines.append(makeVertex(x0, horizon, sf::Color(0, 229, 255, 0)));
        lines.append(makeVertex(x1, H, sf::Color(0, 229, 255, 52)));
    }
    float scroll = fract(time * 0.16f);
    for (int k = 0; k < 14; ++k) {
        float t = (static_cast<float>(k) + scroll) / 14.f;
        float y = horizon + (H - horizon) * t * t;
        int alpha = static_cast<int>(10.f + 60.f * t);
        lines.append(makeVertex(0.f, y, sf::Color(0, 229, 255, alpha)));
        lines.append(makeVertex(W, y, sf::Color(0, 229, 255, alpha)));
    }
    w.draw(lines);

    sf::RectangleShape horizonGlow(sf::Vector2f(W, 2.f));
    horizonGlow.setPosition(sf::Vector2f(0.f, horizon));
    horizonGlow.setFillColor(sf::Color(0, 229, 255, 40));
    w.draw(horizonGlow);

    // drifting particles
    sf::CircleShape dot(2.f, 8);
    for (int i = 0; i < 64; ++i) {
        float s = static_cast<float>(i) * 12.9898f;
        float rx = fract(std::sin(s) * 43758.5453f);
        float ry = fract(std::sin(s * 1.7f + 3.1f) * 24634.6345f);
        float rs = fract(std::sin(s * 2.3f + 1.3f) * 9341.123f);
        float x = rx * W + 14.f * std::sin(time * 0.5f + static_cast<float>(i));
        float y = std::fmod(ry * H + 1.0e6f - time * (6.f + 14.f * rs), H);
        float radius = 0.8f + 1.6f * rs;
        int alpha = static_cast<int>(30.f + 70.f * (0.5f + 0.5f * std::sin(time * 1.5f + static_cast<float>(i))));
        dot.setRadius(radius);
        dot.setOrigin(sf::Vector2f(radius, radius));
        dot.setPosition(sf::Vector2f(x, y));
        dot.setFillColor(withAlpha(i % 3 == 0 ? Theme::magenta : Theme::cyan, alpha));
        w.draw(dot);
    }

    // scan line
    float sy = std::fmod(time * 80.f, H + 100.f) - 50.f;
    sf::RectangleShape band(sf::Vector2f(W, 40.f));
    band.setPosition(sf::Vector2f(0.f, sy - 20.f));
    band.setFillColor(sf::Color(0, 229, 255, 5));
    w.draw(band);
    sf::RectangleShape scan(sf::Vector2f(W, 2.f));
    scan.setPosition(sf::Vector2f(0.f, sy));
    scan.setFillColor(sf::Color(0, 229, 255, 14));
    w.draw(scan);
}

// ------------------------------------------------------------
//  Button  (glows and grows a little when the mouse is over it)
// ------------------------------------------------------------
struct Button {
    sf::FloatRect rect;
    std::string label;
    sf::Color color = Theme::cyan;
    float hover = 0.f;              // 0 = normal, 1 = mouse over (animated)
    bool enabled = true;
    bool filled = false;            // stronger background tint
    bool uppercaseLabel = true;
    bool useDisplayFont = true;
    bool leftAlign = false;

    Button() = default;
    Button(sf::FloatRect r, std::string l, sf::Color c = Theme::cyan, bool isFilled = false)
        : rect(r), label(std::move(l)), color(c), filled(isFilled) {}

    bool contains(sf::Vector2f p) const { return enabled && rect.contains(p); }

    void update(sf::Vector2f mouse) {
        float target = contains(mouse) ? 1.f : 0.f;
        hover += (target - hover) * 0.25f;
    }

    void draw(sf::RenderWindow& w, const Fonts& f, unsigned textSize = 17) const {
        float grow = 5.f * hover;
        sf::FloatRect r(sf::Vector2f(rect.position.x - grow / 2.f, rect.position.y - grow / 2.f),
                        sf::Vector2f(rect.size.x + grow, rect.size.y + grow));

        sf::Color fill = lerpColor(Theme::panel, color, (filled ? 0.26f : 0.f) + 0.22f * hover);
        sf::Color border = lerpColor(lerpColor(Theme::panel, color, 0.75f), lighten(color, 0.45f), hover);
        sf::Color textColor = lerpColor(lighten(color, 0.55f), sf::Color::White, hover);
        float glow = 0.2f + 0.8f * hover;
        if (!enabled) {
            fill = Theme::panel;
            border = sf::Color(60, 70, 100);
            textColor = Theme::dim;
            glow = 0.f;
        }
        drawPanel(w, r, 10.f, fill, border, glow, 1.5f);

        const sf::Font& font = useDisplayFont ? f.display : f.ui;
        std::string shown = uppercaseLabel ? uppercase(label) : label;
        float spacing = uppercaseLabel ? 1.15f : 1.f;
        sf::Vector2f mid(r.position.x + r.size.x / 2.f, r.position.y + r.size.y / 2.f);
        if (leftAlign)
            drawTextLeft(w, font, shown, textSize, sf::Vector2f(r.position.x + 26.f, mid.y), textColor, spacing, useDisplayFont);
        else
            drawTextCentered(w, font, shown, textSize, mid, textColor, spacing, useDisplayFont);
    }
};

// ------------------------------------------------------------
//  Text box (click it, then type)
// ------------------------------------------------------------
struct TextBox {
    sf::FloatRect rect;
    std::string placeholder;
    std::string text;
    bool focused = false;
    std::size_t maxLen = 24;
    bool digitsOnly = false;

    TextBox() = default;
    TextBox(sf::FloatRect r, std::string hint, std::size_t maxLength = 24, bool digits = false)
        : rect(r), placeholder(std::move(hint)), maxLen(maxLength), digitsOnly(digits) {}

    void handleChar(char32_t c) {
        if (!focused) return;
        if (c == 8) {                       // backspace
            if (!text.empty()) text.pop_back();
            return;
        }
        if (c < 32 || c > 126) return;      // ignore Enter, Tab and non-English characters
        if (text.size() >= maxLen) return;
        if (digitsOnly && (c < '0' || c > '9')) return;
        text.push_back(static_cast<char>(c));
    }

    void draw(sf::RenderWindow& w, const Fonts& f, float time) const {
        sf::Color border = focused ? Theme::cyan : Theme::edge;
        drawPanel(w, rect, 8.f, Theme::field, border, focused ? 0.9f : 0.f, focused ? 2.f : 1.f, false);
        sf::Vector2f mid(rect.position.x + 16.f, rect.position.y + rect.size.y / 2.f);
        if (text.empty() && !focused) {
            drawTextLeft(w, f.mono, placeholder, 17, mid, Theme::dim);
        } else {
            drawTextLeft(w, f.mono, text, 19, mid, Theme::text);
            if (focused && std::fmod(time, 1.f) < 0.55f) {
                float cx = mid.x + textWidth(f.mono, text, 19) + 3.f;
                sf::RectangleShape caret(sf::Vector2f(2.f, rect.size.y - 20.f));
                caret.setPosition(sf::Vector2f(cx, rect.position.y + 10.f));
                caret.setFillColor(Theme::cyan);
                w.draw(caret);
            }
        }
    }
};

// ------------------------------------------------------------
//  Composite drawings
// ------------------------------------------------------------

// a track card on the "Choose your path" screen
//   bestFraction: 0..1 of the best quiz score, or -1 when the student did not try it yet
inline void drawTrackCard(sf::RenderWindow& w, const Fonts& f, sf::FloatRect r, int index, const std::string& code,
                          const std::string& name, const std::string& wrappedDescription, sf::Color accent,
                          float hover, float bestFraction) {
    sf::FloatRect box(sf::Vector2f(r.position.x, r.position.y - 6.f * hover), r.size);
    sf::Color fill = lerpColor(lerpColor(Theme::panel, accent, 0.05f), lerpColor(Theme::panelHi, accent, 0.14f), hover);
    sf::Color edge = lerpColor(lerpColor(Theme::panel, accent, 0.55f), lighten(accent, 0.3f), hover);
    drawPanel(w, box, 16.f, fill, edge, 0.15f + 0.85f * hover, 1.5f);

    sf::Vector2f hexCenter(box.position.x + 46.f, box.position.y + 48.f);
    drawHex(w, hexCenter, 27.f, withAlpha(accent, 46), accent, 2.f, 0.4f + 0.6f * hover, 30.f * hover);
    drawTextCentered(w, f.display, code, 17, hexCenter, lighten(accent, 0.55f), 1.f, true);

    std::string number = std::to_string(index + 1);
    if (number.size() < 2) number = "0" + number;
    drawTextLeft(w, f.display, name, 19, sf::Vector2f(box.position.x + 88.f, box.position.y + 36.f), Theme::text, 1.05f, true);
    drawTextLeft(w, f.mono, "PATH " + number, 12, sf::Vector2f(box.position.x + 88.f, box.position.y + 60.f), accent);
    if (hover > 0.05f)
        drawTextRight(w, f.mono, "OPEN >", 12, sf::Vector2f(box.position.x + box.size.x - 18.f, box.position.y + 16.f),
                      fadeColor(lighten(accent, 0.4f), hover));

    drawText(w, f.ui, wrappedDescription, 14, sf::Vector2f(box.position.x + 20.f, box.position.y + 92.f), Theme::dim);
    drawProgress(w, makeRect(box.position.x + 20.f, box.position.y + box.size.y - 20.f, box.size.x - 40.f, 5.f),
                 bestFraction < 0.f ? 0.f : bestFraction, accent);
}

// ------------------------------------------------------------
//  TREE drawing: glowing curved branches with light pulses that
//  travel along them, plus the nodes that sit on the branches
// ------------------------------------------------------------
inline sf::Vector2f bezierPoint(sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, sf::Vector2f p3, float t) {
    float u = 1.f - t;
    float b0 = u * u * u;
    float b1 = 3.f * u * u * t;
    float b2 = 3.f * u * t * t;
    float b3 = t * t * t;
    return sf::Vector2f(b0 * p0.x + b1 * p1.x + b2 * p2.x + b3 * p3.x, b0 * p0.y + b1 * p1.y + b2 * p2.y + b3 * p3.y);
}

// a thick line that follows a list of points
inline void drawRibbon(sf::RenderWindow& w, const std::vector<sf::Vector2f>& pts, float thickness, sf::Color color) {
    if (pts.size() < 2) return;
    sf::VertexArray va(sf::PrimitiveType::TriangleStrip);
    for (std::size_t i = 0; i < pts.size(); ++i) {
        sf::Vector2f a = pts[i == 0 ? 0 : i - 1];
        sf::Vector2f b = pts[i + 1 < pts.size() ? i + 1 : i];
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.0001f) len = 1.f;
        float nx = -dy / len * thickness / 2.f;
        float ny = dx / len * thickness / 2.f;
        va.append(makeVertex(pts[i].x + nx, pts[i].y + ny, color));
        va.append(makeVertex(pts[i].x - nx, pts[i].y - ny, color));
    }
    w.draw(va);
}

// branch from a to b (growth 0..1 draws only the first part, so branches can "grow")
inline void drawCurve(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float growth, sf::Color color,
                      float thickness, float time, int pulses, float phase) {
    growth = clamp01(growth);
    if (growth <= 0.001f) return;
    float dx = (b.x - a.x) * 0.5f;
    sf::Vector2f c1(a.x + dx, a.y);
    sf::Vector2f c2(b.x - dx, b.y);

    std::vector<sf::Vector2f> pts;
    int n = std::max(4, static_cast<int>(36.f * growth));
    for (int i = 0; i <= n; ++i)
        pts.push_back(bezierPoint(a, c1, c2, b, growth * static_cast<float>(i) / static_cast<float>(n)));
    drawRibbon(w, pts, thickness * 5.f, fadeColor(color, 0.08f));
    drawRibbon(w, pts, thickness * 2.6f, fadeColor(color, 0.22f));
    drawRibbon(w, pts, thickness, color);

    sf::CircleShape dot(3.f, 12);
    for (int k = 0; k < pulses; ++k) {                       // light pulses flowing along the branch
        float t = fract(time * 0.32f + phase + static_cast<float>(k) / static_cast<float>(pulses)) * growth;
        sf::Vector2f p = bezierPoint(a, c1, c2, b, t);
        dot.setRadius(7.f);
        dot.setOrigin(sf::Vector2f(7.f, 7.f));
        dot.setPosition(p);
        dot.setFillColor(fadeColor(lighten(color, 0.5f), 0.18f));
        w.draw(dot);
        dot.setRadius(2.6f);
        dot.setOrigin(sf::Vector2f(2.6f, 2.6f));
        dot.setFillColor(fadeColor(lighten(color, 0.8f), 0.95f));
        w.draw(dot);
    }
}

// the trunk of the tree: spinning hexagons and orbiting lights
inline void drawRootNode(sf::RenderWindow& w, const Fonts& f, sf::Vector2f c, float time, int count) {
    float pulse = 0.5f + 0.5f * std::sin(time * 2.f);

    sf::CircleShape orbit(68.f, 72);
    orbit.setOrigin(sf::Vector2f(68.f, 68.f));
    orbit.setPosition(c);
    orbit.setFillColor(sf::Color::Transparent);
    orbit.setOutlineThickness(1.f);
    orbit.setOutlineColor(withAlpha(Theme::cyan, 36));
    w.draw(orbit);

    sf::CircleShape dot(3.f, 10);
    dot.setOrigin(sf::Vector2f(3.f, 3.f));
    for (int i = 0; i < 8; ++i) {
        float a = time * 0.6f + static_cast<float>(i) * kPi / 4.f;
        dot.setPosition(sf::Vector2f(c.x + 68.f * std::cos(a), c.y + 68.f * std::sin(a)));
        dot.setFillColor(withAlpha(i % 2 == 0 ? Theme::cyan : Theme::magenta, 90 + i * 14));
        w.draw(dot);
    }

    drawHex(w, c, 46.f, withAlpha(Theme::cyan, 26), Theme::cyan, 2.f, 0.5f + 0.5f * pulse, time * 18.f);
    drawHex(w, c, 31.f, withAlpha(Theme::violet, 40), Theme::violet, 1.5f, 0.4f, -time * 30.f);
    drawTextCentered(w, f.display, "START", 15, c, Theme::text, 1.2f, true);
    drawTextCentered(w, f.mono, std::to_string(count) + " PATHS", 11, sf::Vector2f(c.x, c.y + 86.f), Theme::dim, 1.1f);
}

// a track on the tree (alpha 0..1 fades it in and out)
inline void drawTrackNode(sf::RenderWindow& w, const Fonts& f, sf::FloatRect r, const std::string& code,
                          const std::string& name, sf::Color accent, float hover, float selected, int bestPercent,
                          float alpha, float time) {
    if (alpha <= 0.02f) return;
    float k = std::max(hover, selected);
    sf::FloatRect box(sf::Vector2f(r.position.x + 8.f * std::max(hover * 0.6f, selected), r.position.y), r.size);

    sf::Color fill = lerpColor(lerpColor(Theme::panel, accent, 0.05f), lerpColor(Theme::panelHi, accent, 0.2f), k);
    sf::Color edge = lerpColor(lerpColor(Theme::panel, accent, 0.5f), lighten(accent, 0.3f), k);
    float pulse = 0.75f + 0.25f * std::sin(time * 3.f);
    drawPanel(w, box, 10.f, fadeColor(fill, alpha), fadeColor(edge, alpha),
              (0.1f + 0.9f * k * (selected > 0.5f ? pulse : 1.f)) * alpha, 1.5f, false);

    sf::Vector2f hexC(box.position.x + 21.f, box.position.y + box.size.y / 2.f);
    drawHex(w, hexC, 12.5f, fadeColor(withAlpha(accent, 50), alpha), fadeColor(accent, alpha), 1.5f, 0.3f * k * alpha,
            selected * time * 40.f);
    drawTextCentered(w, f.display, code, 10, hexC, fadeColor(lighten(accent, 0.6f), alpha), 1.f, true);

    drawTextLeft(w, f.display, fitText(f.display, name, 16, 150.f, 1.03f, true), 16,
                 sf::Vector2f(box.position.x + 44.f, hexC.y), fadeColor(Theme::text, alpha), 1.03f, true);
    drawTextRight(w, f.mono, bestPercent >= 0 ? std::to_string(bestPercent) + "%" : "--", 12,
                  sf::Vector2f(box.position.x + box.size.x - 12.f, hexC.y),
                  fadeColor(bestPercent >= 60 ? Theme::lime : Theme::dim, alpha));
}

// a leaf: one video or the quiz at the end of a branch
inline void drawLeafNode(sf::RenderWindow& w, const Fonts& f, sf::FloatRect r, bool isQuiz, const std::string& title,
                         const std::string& sub, sf::Color accent, float hover, float alpha) {
    if (alpha <= 0.02f) return;
    sf::FloatRect box(sf::Vector2f(r.position.x + 6.f * hover, r.position.y), r.size);
    sf::Color fill = isQuiz ? lerpColor(Theme::panel, accent, 0.2f + 0.12f * hover)
                            : lerpColor(lerpColor(Theme::panel, accent, 0.05f), lerpColor(Theme::panelHi, accent, 0.18f), hover);
    sf::Color edge = lerpColor(lerpColor(Theme::panel, accent, isQuiz ? 0.85f : 0.6f), lighten(accent, 0.35f), hover);
    drawPanel(w, box, 12.f, fadeColor(fill, alpha), fadeColor(edge, alpha), (isQuiz ? 0.5f : 0.15f) * alpha + 0.8f * hover * alpha,
              1.5f, false);

    sf::Vector2f iconC(box.position.x + 32.f, box.position.y + box.size.y / 2.f);
    if (isQuiz) {
        drawHex(w, iconC, 20.f, fadeColor(withAlpha(accent, 70), alpha), fadeColor(accent, alpha), 2.f, 0.6f * alpha, 0.f);
        drawTextCentered(w, f.display, "?", 22, iconC, fadeColor(Theme::text, alpha), 1.f, true);
    } else {
        sf::CircleShape ring(18.f, 32);
        ring.setOrigin(sf::Vector2f(18.f, 18.f));
        ring.setPosition(iconC);
        ring.setFillColor(fadeColor(withAlpha(accent, 40), alpha));
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(fadeColor(accent, alpha));
        w.draw(ring);
        sf::CircleShape play(8.f, 3);
        play.setOrigin(sf::Vector2f(8.f, 8.f));
        play.setPosition(sf::Vector2f(iconC.x + 1.f, iconC.y));
        play.setRotation(sf::degrees(90.f));
        play.setFillColor(fadeColor(lighten(accent, 0.5f), alpha));
        w.draw(play);
    }

    float textX = box.position.x + 66.f;
    drawTextLeft(w, f.display, fitText(f.display, title, 17, box.size.x - 140.f, 1.03f, true), 17,
                 sf::Vector2f(textX, box.position.y + 24.f), fadeColor(Theme::text, alpha), 1.03f, true);
    drawTextLeft(w, f.mono, sub, 11, sf::Vector2f(textX, box.position.y + 46.f), fadeColor(isQuiz ? lighten(accent, 0.4f) : Theme::dim, alpha), 1.1f);
    if (hover > 0.05f)
        drawTextRight(w, f.mono, isQuiz ? "START >" : "OPEN >", 12,
                      sf::Vector2f(box.position.x + box.size.x - 16.f, box.position.y + box.size.y / 2.f),
                      fadeColor(lighten(accent, 0.5f), alpha * hover), 1.1f);
}

// info panel on the right side of the tree for the opened track
inline void drawTrackDetails(sf::RenderWindow& w, const Fonts& f, sf::FloatRect r, const std::string& code,
                             const std::string& name, const std::string& wrappedDescription, sf::Color accent,
                             int bestPercent, int videos, int questions, float alpha, float time) {
    if (alpha <= 0.02f) return;
    drawPanel(w, r, 18.f, fadeColor(withAlpha(Theme::panel, 235), alpha),
              fadeColor(lerpColor(Theme::panel, accent, 0.6f), alpha), 0.5f * alpha, 1.5f, false);
    float cx = r.position.x + r.size.x / 2.f;

    sf::Vector2f hexC(cx, r.position.y + 58.f);
    drawHex(w, hexC, 34.f, fadeColor(withAlpha(accent, 46), alpha), fadeColor(accent, alpha), 2.f, 0.8f * alpha, time * 16.f);
    drawTextCentered(w, f.display, code, 20, hexC, fadeColor(lighten(accent, 0.55f), alpha), 1.f, true);

    drawTextCentered(w, f.display, uppercase(fitText(f.display, name, 19, r.size.x - 30.f, 1.1f, true)), 19,
                     sf::Vector2f(cx, r.position.y + 116.f), fadeColor(Theme::text, alpha), 1.1f, true);
    drawText(w, f.ui, wrappedDescription, 14, sf::Vector2f(r.position.x + 18.f, r.position.y + 138.f),
             fadeColor(Theme::dim, alpha));

    sf::Vector2f ringC(cx, r.position.y + r.size.y - 92.f);
    drawRing(w, ringC, 32.f, 7.f, bestPercent < 0 ? 0.f : static_cast<float>(bestPercent) / 100.f * alpha,
             fadeColor(accent, alpha));
    drawTextCentered(w, f.display, bestPercent >= 0 ? std::to_string(bestPercent) + "%" : "--", 16, ringC,
                     fadeColor(Theme::text, alpha), 1.f, true);
    drawTextCentered(w, f.mono, "YOUR BEST SCORE", 11, sf::Vector2f(cx, r.position.y + r.size.y - 44.f),
                     fadeColor(Theme::dim, alpha), 1.1f);
    drawTextCentered(w, f.mono, std::to_string(videos) + " VIDEOS  //  " + std::to_string(questions) + " QUESTIONS", 11,
                     sf::Vector2f(cx, r.position.y + r.size.y - 22.f), fadeColor(lighten(accent, 0.3f), alpha), 1.05f);
}

// rank card used for the top three students
inline void drawPodiumCard(sf::RenderWindow& w, const Fonts& f, sf::FloatRect r, const std::string& rank,
                           const std::string& name, const std::string& sub, const std::string& score,
                           sf::Color color, float glow) {
    drawPanel(w, r, 14.f, lerpColor(Theme::panel, color, 0.07f), lerpColor(Theme::panel, color, 0.6f), glow, 1.5f);
    drawTextLeft(w, f.display, rank, 34, sf::Vector2f(r.position.x + 22.f, r.position.y + r.size.y / 2.f), color, 1.f, true);
    drawTextLeft(w, f.display, name, 20, sf::Vector2f(r.position.x + 84.f, r.position.y + r.size.y / 2.f - 11.f),
                 Theme::text, 1.05f, true);
    drawTextLeft(w, f.mono, sub, 12, sf::Vector2f(r.position.x + 84.f, r.position.y + r.size.y / 2.f + 14.f), Theme::dim);
    drawTextRight(w, f.display, score, 30, sf::Vector2f(r.position.x + r.size.x - 24.f, r.position.y + r.size.y / 2.f),
                  color, 1.f, true);
}

inline sf::FloatRect R_(sf::Vector2f c, float s, float x, float y, float wd, float h) {
    return makeRect(c.x + x * s, c.y + y * s, wd * s, h * s);
}

// ------------------------------------------------------------
//  NOVA the guide robot (drawn only with shapes - no image files)
//  c = center of the body, s = scale, wave 0..1 = waves hello,
//  talking = mouth moves, the eyes follow the mouse
// ------------------------------------------------------------
inline void drawRobot(sf::RenderWindow& w, sf::Vector2f c, float s, sf::Color accent, float time, bool talking,
                      float wave, sf::Vector2f mouse) {
    const float bob = 4.f * std::sin(time * 2.f);
    const float groundY = c.y + 84.f * s;                 // shadow stays on the ground
    c.y += bob * s;

    auto P = [&](float x, float y) { return sf::Vector2f(c.x + x * s, c.y + y * s); };
    auto box = [&](float x, float y, float wd, float h, sf::Color col) {
        sf::RectangleShape r(sf::Vector2f(wd * s, h * s));
        r.setPosition(P(x, y));
        r.setFillColor(col);
        w.draw(r);
    };
    auto ball = [&](float x, float y, float rad, sf::Color col) {
        sf::CircleShape o(rad * s, 28);
        o.setOrigin(sf::Vector2f(rad * s, rad * s));
        o.setPosition(P(x, y));
        o.setFillColor(col);
        w.draw(o);
    };
    auto arm = [&](float sx, float sy, float degrees) {
        sf::RectangleShape r(sf::Vector2f(7.f * s, 24.f * s));
        r.setOrigin(sf::Vector2f(3.5f * s, 2.f * s));
        r.setPosition(P(sx, sy));
        r.setRotation(sf::degrees(degrees));
        r.setFillColor(lerpColor(Theme::panel, accent, 0.55f));
        w.draw(r);
        float a = degrees * kPi / 180.f;
        ball(sx - std::sin(a) * 24.f, sy + std::cos(a) * 24.f, 4.5f, lighten(accent, 0.25f));
    };

    // shadow on the floor
    sf::CircleShape shadow(30.f * s, 32);
    shadow.setOrigin(sf::Vector2f(30.f * s, 30.f * s));
    shadow.setPosition(sf::Vector2f(c.x, groundY));
    shadow.setScale(sf::Vector2f(1.f - 0.08f * std::sin(time * 2.f), 0.16f));
    shadow.setFillColor(sf::Color(0, 0, 0, 90));
    w.draw(shadow);

    // thruster flame under the body
    sf::ConvexShape flame(3);
    float len = 16.f + 6.f * std::sin(time * 30.f);
    flame.setPoint(0, P(-9.f, 52.f));
    flame.setPoint(1, P(9.f, 52.f));
    flame.setPoint(2, P(0.f, 52.f + len));
    flame.setFillColor(withAlpha(accent, 150));
    w.draw(flame);
    ball(0.f, 54.f, 6.f, withAlpha(lighten(accent, 0.5f), 120));

    // left arm (behind the body)
    arm(-24.f, 20.f, 12.f + 5.f * std::sin(time * 2.f));

    // neck + body
    box(-6.f, 0.f, 12.f, 12.f, sf::Color(70, 86, 130));
    drawPanel(w, R_(c, s, -24.f, 10.f, 48.f, 42.f), 9.f * s, lerpColor(Theme::panel, accent, 0.14),
              lerpColor(Theme::panel, accent, 0.85), 0.35f, 1.5f, false);
    box(-14.f, 20.f, 28.f, 20.f, sf::Color(5, 9, 24));
    for (int i = 0; i < 4; i++) {                    // little "heartbeat" bars on the chest
        float h = 3.f + 13.f * std::fabs(std::sin(time * 3.f + static_cast<float>(i) * 1.1f));
        box(-10.f + 6.f * static_cast<float>(i), 30.f - h / 2.f, 4.f, h, lighten(accent, 0.2f));
    }

    // head
    box(-35.f, -34.f, 4.f, 18.f, withAlpha(accent, 190));       // ears
    box(31.f, -34.f, 4.f, 18.f, withAlpha(accent, 190));
    drawPanel(w, R_(c, s, -31.f, -46.f, 62.f, 46.f), 11.f * s, lerpColor(Theme::panel, accent, 0.12),
              lerpColor(Theme::panel, accent, 0.9), 0.5f, 1.5f, false);
    box(-25.f, -40.f, 50.f, 34.f, sf::Color(4, 8, 22));          // face screen

    // eyes: blink now and then, look toward the mouse
    float blink = fract(time / 3.4f) < 0.05f ? 0.15f : 1.f;
    float dx = std::max(-1.f, std::min(1.f, (mouse.x - c.x) / 300.f)) * 2.6f;
    float dy = std::max(-1.f, std::min(1.f, (mouse.y - c.y) / 300.f)) * 2.f;
    sf::Color eye = lighten(accent, 0.4f);
    for (int side = -1; side <= 1; side += 2) {
        float ex = 12.f * static_cast<float>(side);
        ball(ex + dx, -26.f + dy, 9.f, withAlpha(accent, 40));
        box(ex - 4.5f + dx, -26.f - 5.5f * blink + dy, 9.f, 11.f * blink, eye);
    }

    // mouth
    if (talking) {
        float mh = 2.f + 6.f * std::fabs(std::sin(time * 16.f));
        box(-6.f, -13.f - mh / 2.f, 12.f, mh, accent);
    } else {
        box(-6.f, -13.f, 12.f, 2.f, accent);
        box(-9.f, -15.f, 2.f, 2.f, accent);
        box(7.f, -15.f, 2.f, 2.f, accent);
    }

    // antenna with a pulsing light
    float pulse = 0.5f + 0.5f * std::sin(time * 4.f);
    box(-1.f, -60.f, 2.f, 14.f, sf::Color(90, 108, 160));
    ball(0.f, -62.f, 9.f, withAlpha(accent, static_cast<int>(25.f + 50.f * pulse)));
    ball(0.f, -62.f, 4.f, lerpColor(accent, sf::Color::White, pulse * 0.6f));

    // right arm (in front) - waves when "wave" > 0
    arm(24.f, 20.f, -(12.f + wave * (95.f + 30.f * std::sin(time * 10.f))));
}

// speech bubble for the robot (tail points to the left, at height tailY)
inline void drawSpeechBubble(sf::RenderWindow& w, const Fonts& f, sf::FloatRect r, float tailY, const std::string& header,
                             const std::string& text, sf::Color accent, float time, bool typing, unsigned textSize = 12) {
    sf::Color fill = withAlpha(Theme::panel, 245);
    sf::Color edge = lerpColor(Theme::panel, accent, 0.75f);

    sf::ConvexShape tail(3);
    tail.setPoint(0, sf::Vector2f(r.position.x + 2.f, tailY - 8.f));
    tail.setPoint(1, sf::Vector2f(r.position.x - 13.f, tailY));
    tail.setPoint(2, sf::Vector2f(r.position.x + 2.f, tailY + 8.f));
    tail.setFillColor(fill);
    tail.setOutlineColor(edge);
    tail.setOutlineThickness(1.5f);
    w.draw(tail);

    drawPanel(w, r, 12.f, fill, edge, 0.4f, 1.5f, false);
    sf::ConvexShape seam(3);                              // hides the panel border where the tail joins
    seam.setPoint(0, sf::Vector2f(r.position.x + 1.f, tailY - 7.f));
    seam.setPoint(1, sf::Vector2f(r.position.x - 11.f, tailY));
    seam.setPoint(2, sf::Vector2f(r.position.x + 1.f, tailY + 7.f));
    seam.setFillColor(fill);
    w.draw(seam);

    drawText(w, f.mono, header, 10, sf::Vector2f(r.position.x + 12.f, r.position.y + 9.f), accent, 1.1f, true);
    drawText(w, f.ui, text, textSize, sf::Vector2f(r.position.x + 12.f, r.position.y + 28.f), Theme::text);
    if (typing && std::fmod(time, 0.6f) < 0.3f)
        drawTextRight(w, f.mono, "_", 12, sf::Vector2f(r.position.x + r.size.x - 10.f, r.position.y + r.size.y - 12.f), accent);
}

// ------------------------------------------------------------
//  Effects: click ripples, sparks and confetti
// ------------------------------------------------------------
struct Effects {
    struct Ripple { sf::Vector2f pos; float born; sf::Color color; };
    struct Spark  { sf::Vector2f pos, vel; float born, life, size; sf::Color color; bool confetti; };

    std::vector<Ripple> ripples;
    std::vector<Spark> sparks;
    unsigned seed = 12345u;

    float rnd() {                                   // simple random number 0..1
        seed = seed * 1664525u + 1013904223u;
        return static_cast<float>((seed >> 8) & 0xFFFFu) / 65535.f;
    }

    void click(sf::Vector2f p, float time, sf::Color c) {
        ripples.push_back({p, time, c});
        for (int i = 0; i < 12; i++) {
            float a = rnd() * 2.f * kPi;
            float sp = 60.f + 140.f * rnd();
            sparks.push_back({p, sf::Vector2f(std::cos(a) * sp, std::sin(a) * sp), time, 0.5f + 0.3f * rnd(),
                              1.5f + 1.5f * rnd(), c, false});
        }
    }

    void confetti(float time) {
        const sf::Color palette[5] = {Theme::cyan, Theme::violet, Theme::magenta, Theme::lime, Theme::amber};
        for (int i = 0; i < 110; i++) {
            sf::Vector2f start(kWinW * rnd(), -20.f - 80.f * rnd());
            sparks.push_back({start, sf::Vector2f(-60.f + 120.f * rnd(), 60.f + 140.f * rnd()), time + 0.4f * rnd(),
                              2.6f + 1.6f * rnd(), 4.f + 4.f * rnd(), palette[i % 5], true});
        }
    }

    void draw(sf::RenderWindow& w, float time) {
        // ripples: a ring that grows and fades
        for (std::size_t i = 0; i < ripples.size();) {
            float age = (time - ripples[i].born) / 0.7f;
            if (age >= 1.f) { ripples.erase(ripples.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
            float r = 6.f + 70.f * (1.f - (1.f - age) * (1.f - age));
            sf::CircleShape ring(r, 48);
            ring.setOrigin(sf::Vector2f(r, r));
            ring.setPosition(ripples[i].pos);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f);
            ring.setOutlineColor(withAlpha(ripples[i].color, static_cast<int>(200.f * (1.f - age))));
            w.draw(ring);
            i++;
        }

        // sparks and confetti
        sf::CircleShape dot(1.f, 10);
        sf::RectangleShape paper;
        for (std::size_t i = 0; i < sparks.size();) {
            const Spark& s = sparks[i];
            float age = time - s.born;
            if (age >= s.life) { sparks.erase(sparks.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
            i++;
            if (age < 0.f) continue;
            float gravity = s.confetti ? 120.f : 160.f;
            sf::Vector2f p(s.pos.x + s.vel.x * age + (s.confetti ? 18.f * std::sin(age * 5.f + s.size) : 0.f),
                           s.pos.y + s.vel.y * age + 0.5f * gravity * age * age);
            float fade = 1.f - clamp01((age / s.life - 0.6f) / 0.4f);
            sf::Color c = withAlpha(s.color, static_cast<int>(230.f * fade));
            if (s.confetti) {
                paper.setSize(sf::Vector2f(s.size, s.size * 0.55f));
                paper.setOrigin(sf::Vector2f(s.size / 2.f, s.size * 0.275f));
                paper.setPosition(p);
                paper.setRotation(sf::degrees(age * 260.f + s.size * 40.f));
                paper.setFillColor(c);
                w.draw(paper);
            } else {
                dot.setRadius(s.size * (1.f - 0.5f * age / s.life));
                dot.setOrigin(sf::Vector2f(dot.getRadius(), dot.getRadius()));
                dot.setPosition(p);
                dot.setFillColor(c);
                w.draw(dot);
            }
        }
    }
};

#endif // VISUALIZER_H_INCLUDED
