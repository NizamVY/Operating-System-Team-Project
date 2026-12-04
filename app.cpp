#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX

#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <map>
#include <random>
#include <climits>

using namespace std;

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// Kontrol ID'leri
#define ID_EDIT_REFS        101
#define ID_EDIT_FRAMES      102
#define ID_BTN_START        103
#define ID_BTN_NEXT         104
#define ID_BTN_RESET        105
#define ID_BTN_REPORT       106
#define ID_BTN_DETAIL_FIFO  107
#define ID_BTN_DETAIL_LRU   108
#define ID_BTN_DETAIL_OPT   109

#define ID_DET_BTN_NEXT     201
#define ID_DET_BTN_RESET    202
#define ID_DET_LISTVIEW     203

// input.txt dosyasının 2. satırından referans dizisini okuma fonksiyonu
wstring LoadRefsFromInputFile() {
    wchar_t exePath[MAX_PATH] = { 0 };
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    wstring dirPath(exePath);
    size_t lastSlash = dirPath.find_last_of(L"\\/");
    if (lastSlash != wstring::npos) {
        dirPath = dirPath.substr(0, lastSlash + 1);
    } else {
        dirPath = L"";
    }

    wstring filePath = dirPath + L"input.txt";
    ifstream file(filePath.c_str());
    if (!file.is_open()) {
        file.open("input.txt");
    }

    if (file.is_open()) {
        string firstLine, secondLine;
        // 1. satırı oku ve atla
        if (getline(file, firstLine) && getline(file, secondLine)) {
            file.close();

            for (char& c : secondLine) {
                if (c == ',' || c == '\r' || c == '\t') {
                    c = ' ';
                }
            }

            stringstream ss(secondLine);
            string token;
            wstring formatted;
            while (ss >> token) {
                try {
                    size_t pos = 0;
                    int val = stoi(token, &pos);
                    if (pos == token.length()) {
                        if (!formatted.empty()) formatted += L", ";
                        formatted += to_wstring(val);
                    }
                } catch (...) {
                    // Sayı olmayan karakterleri atla
                }
            }

            if (!formatted.empty()) {
                return formatted;
            }
        }
        file.close();
    }

    // input.txt bulunamazsa veya 2. satır boşsa varsayılan dizi döner
    return L"7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2";
}

// Renk Paleti Yapısı
struct PageStyle {
    COLORREF color;
    wstring label;
};

PageStyle GetPageStyle(int pageNum) {
    static const map<int, COLORREF> PAGE_COLORS = {
        {0, RGB(0xFF, 0x57, 0x33)},
        {1, RGB(0x33, 0xFF, 0x57)},
        {2, RGB(0x33, 0x57, 0xFF)},
        {3, RGB(0xF3, 0xFF, 0x33)},
        {4, RGB(0xFF, 0x33, 0xF3)},
        {5, RGB(0x33, 0xFF, 0xF0)},
        {6, RGB(0xFF, 0xA5, 0x33)},
        {7, RGB(0xA5, 0x33, 0xFF)},
        {8, RGB(0x33, 0xFF, 0xA5)},
        {9, RGB(0xFF, 0x33, 0x66)}
    };

    wstring lbl = L"P-" + to_wstring(pageNum);
    auto it = PAGE_COLORS.find(pageNum);
    if (it != PAGE_COLORS.end()) {
        return { it->second, lbl };
    } else {
        mt19937 gen(pageNum);
        uniform_int_distribution<int> dist(100, 255);
        int r = dist(gen);
        int g = dist(gen);
        int b = dist(gen);
        return { RGB(r, g, b), lbl };
    }
}

// Simülasyon Veri Yapıları
struct StepInfo {
    int step;
    int page;
    vector<int> frames;
    bool is_hit;
    int replaced;
};

struct AlgoResult {
    wstring key;
    wstring name;
    vector<StepInfo> steps;
    int faults = 0;
    int hits = 0;
};

struct SimulationData {
    AlgoResult fifo;
    AlgoResult lru;
    AlgoResult opt;
    int total = 0;
    int num_frames = 3;
};

// Simülasyon Mantığı
SimulationData RunSimulationLogic(const vector<int>& refs, int num_frames) {
    SimulationData data;
    data.total = (int)refs.size();
    data.num_frames = num_frames;

    data.fifo.key = L"FIFO";
    data.fifo.name = L"FIFO (First-In, First-Out)";
    data.lru.key = L"LRU";
    data.lru.name = L"LRU (Least Recently Used)";
    data.opt.key = L"OPT";
    data.opt.name = L"Optimal (OPT)";

    vector<int> fifo_frames(num_frames, -1);
    int fifo_next = 0;

    vector<int> lru_frames(num_frames, -1);
    vector<int> lru_times(num_frames, -1);

    vector<int> opt_frames(num_frames, -1);
    vector<int> opt_arrival(num_frames, -1);

    for (int step_idx = 0; step_idx < (int)refs.size(); ++step_idx) {
        int page = refs[step_idx];

        // --- FIFO ---
        auto f_it = find(fifo_frames.begin(), fifo_frames.end(), page);
        bool f_hit = (f_it != fifo_frames.end());
        int f_rep = -1;
        if (f_hit) {
            data.fifo.hits++;
        } else {
            data.fifo.faults++;
            auto empty_it = find(fifo_frames.begin(), fifo_frames.end(), -1);
            if (empty_it != fifo_frames.end()) {
                *empty_it = page;
            } else {
                f_rep = fifo_frames[fifo_next];
                fifo_frames[fifo_next] = page;
                fifo_next = (fifo_next + 1) % num_frames;
            }
        }
        data.fifo.steps.push_back({ step_idx + 1, page, fifo_frames, f_hit, f_rep });

        // --- LRU ---
        auto l_it = find(lru_frames.begin(), lru_frames.end(), page);
        bool l_hit = (l_it != lru_frames.end());
        int l_rep = -1;
        if (l_hit) {
            data.lru.hits++;
            int idx = (int)distance(lru_frames.begin(), l_it);
            lru_times[idx] = step_idx;
        } else {
            data.lru.faults++;
            auto empty_it = find(lru_frames.begin(), lru_frames.end(), -1);
            if (empty_it != lru_frames.end()) {
                int idx = (int)distance(lru_frames.begin(), empty_it);
                lru_frames[idx] = page;
                lru_times[idx] = step_idx;
            } else {
                int lru_idx = (int)distance(lru_times.begin(), min_element(lru_times.begin(), lru_times.end()));
                l_rep = lru_frames[lru_idx];
                lru_frames[lru_idx] = page;
                lru_times[lru_idx] = step_idx;
            }
        }
        data.lru.steps.push_back({ step_idx + 1, page, lru_frames, l_hit, l_rep });

        // --- Optimal ---
        auto o_it = find(opt_frames.begin(), opt_frames.end(), page);
        bool o_hit = (o_it != opt_frames.end());
        int o_rep = -1;
        if (o_hit) {
            data.opt.hits++;
        } else {
            data.opt.faults++;
            auto empty_it = find(opt_frames.begin(), opt_frames.end(), -1);
            if (empty_it != opt_frames.end()) {
                int idx = (int)distance(opt_frames.begin(), empty_it);
                opt_frames[idx] = page;
                opt_arrival[idx] = step_idx;
            } else {
                int victim_idx = -1;
                int farthest_use = -1;
                for (int i = 0; i < num_frames; ++i) {
                    int next_use = INT_MAX;
                    for (int future = step_idx + 1; future < (int)refs.size(); ++future) {
                        if (refs[future] == opt_frames[i]) {
                            next_use = future;
                            break;
                        }
                    }
                    if (next_use > farthest_use) {
                        farthest_use = next_use;
                        victim_idx = i;
                    } else if (next_use == farthest_use) {
                        if (opt_arrival[i] < opt_arrival[victim_idx]) {
                            victim_idx = i;
                        }
                    }
                }
                o_rep = opt_frames[victim_idx];
                opt_frames[victim_idx] = page;
                opt_arrival[victim_idx] = step_idx;
            }
        }
        data.opt.steps.push_back({ step_idx + 1, page, opt_frames, o_hit, o_rep });
    }

    return data;
}

// Özel Çerçeve Kutusu Kontrolü (Renk ve Metin Desteği)
struct SlotBoxData {
    wstring text;
    COLORREF bgColor;
    COLORREF fgColor;
};

LRESULT CALLBACK SlotBoxProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    SlotBoxData* data = (SlotBoxData*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        COLORREF bg = data ? data->bgColor : RGB(0xe0, 0xe0, 0xe0);
        COLORREF fg = data ? data->fgColor : RGB(0x33, 0x33, 0x33);
        wstring txt = data ? data->text : L"[ Boş ]";

        HBRUSH hBrush = CreateSolidBrush(bg);
        FillRect(hdc, &rc, hBrush);
        DeleteObject(hBrush);

        DrawEdge(hdc, &rc, EDGE_RAISED, BF_RECT);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, fg);
        HFONT hFont = CreateFont(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, TURKISH_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

        RECT textRc = rc;
        int height = DrawText(hdc, txt.c_str(), -1, &textRc, DT_CENTER | DT_WORDBREAK | DT_CALCRECT);
        textRc = rc;
        textRc.top = (rc.bottom - height) / 2;
        DrawText(hdc, txt.c_str(), -1, &textRc, DT_CENTER | DT_WORDBREAK);

        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        delete data;
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void UpdateSlotBox(HWND hwnd, const wstring& text, COLORREF bg, COLORREF fg) {
    SlotBoxData* data = (SlotBoxData*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    if (!data) {
        data = new SlotBoxData();
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)data);
    }
    data->text = text;
    data->bgColor = bg;
    data->fgColor = fg;
    InvalidateRect(hwnd, NULL, TRUE);
}

// Global Değişkenler
SimulationData g_simData;
bool g_hasSimData = false;
int g_currentStep = 0;

HWND g_hMainWnd;
HWND g_hEditRefs, g_hEditFrames, g_hBtnNext, g_hIncomingLbl, g_hProgressLbl;
HWND g_hStatusFifo, g_hStatusLru, g_hStatusOpt;
HWND g_hBtnDetFifo, g_hBtnDetLru, g_hBtnDetOpt;
vector<HWND> g_slotsFifo, g_slotsLru, g_slotsOpt;
HFONT g_hFontNormal, g_hFontBold, g_hFontConsolas;

// Renkli Statik Metin Yönetimi
map<HWND, COLORREF> g_labelColors;

void SetLabelTextAndColor(HWND hWnd, const wstring& text, COLORREF color) {
    g_labelColors[hWnd] = color;
    SetWindowText(hWnd, text.c_str());
    InvalidateRect(hWnd, NULL, TRUE);
}

// Detaylı İnceleme Penceresi Veri Yapısı
struct DetailWindowState {
    AlgoResult algoData;
    int numFrames;
    int totalRefs;
    int currentStep;
    HWND hStepLbl;
    HWND hStatusLbl;
    HWND hListView;
    vector<HWND> slotBoxes;
};

void UpdateDetailView(DetailWindowState* state) {
    int total = (int)state->algoData.steps.size();
    wstring stepStr = L"Adım: " + to_wstring(state->currentStep) + L" / " + to_wstring(total);
    SetWindowText(state->hStepLbl, stepStr.c_str());

    if (state->currentStep == 0) {
        SetLabelTextAndColor(state->hStatusLbl, L"Durum: Başlangıç (Henüz istek yapılmadı)", RGB(0, 0, 0));
        for (int i = 0; i < state->numFrames; ++i) {
            UpdateSlotBox(state->slotBoxes[i], L"[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x55, 0x55, 0x55));
        }
        return;
    }

    const StepInfo& s_info = state->algoData.steps[state->currentStep - 1];
    wstringstream ss;
    if (s_info.is_hit) {
        ss << L"Adım " << state->currentStep << L" -> Sayfa " << s_info.page << L" İSTENDİ : HİT (Zaten RAM'de var)";
        SetLabelTextAndColor(state->hStatusLbl, ss.str(), RGB(0, 128, 0));
    } else {
        if (s_info.replaced == -1) {
            ss << L"Adım " << state->currentStep << L" -> Sayfa " << s_info.page << L" İSTENDİ : FAULT (Boş çerçeveye yerleşti)";
            SetLabelTextAndColor(state->hStatusLbl, ss.str(), RGB(0xd9, 0x82, 0x2b));
        } else {
            ss << L"Adım " << state->currentStep << L" -> Sayfa " << s_info.page << L" İSTENDİ : FAULT (Kurban Sayfa: " << s_info.replaced << L" atıldı)";
            SetLabelTextAndColor(state->hStatusLbl, ss.str(), RGB(220, 0, 0));
        }
    }

    for (int i = 0; i < state->numFrames; ++i) {
        int f_val = s_info.frames[i];
        if (f_val == -1) {
            UpdateSlotBox(state->slotBoxes[i], L"Çerçeve " + to_wstring(i + 1) + L"\n[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x55, 0x55, 0x55));
        } else {
            PageStyle ps = GetPageStyle(f_val);
            UpdateSlotBox(state->slotBoxes[i], L"Çerçeve " + to_wstring(i + 1) + L"\n⭐ " + ps.label, ps.color, RGB(0, 0, 0));
        }
    }
}

LRESULT CALLBACK DetailWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    DetailWindowState* state = (DetailWindowState*)GetWindowLongPtr(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
        state = (DetailWindowState*)cs->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)state);

        // Üst Bilgi Kartı
        wstring grpTitle = L" " + state->algoData.name + L" Performans Özeti ";
        HWND hGrpHeader = CreateWindow(L"BUTTON", grpTitle.c_str(), WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
            10, 10, 665, 55, hwnd, NULL, NULL, NULL);
        SendMessage(hGrpHeader, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        double fault_rate = state->totalRefs > 0 ? ((double)state->algoData.faults / state->totalRefs) * 100.0 : 0.0;
        wstringstream infoSS;
        infoSS << L"Toplam İstek: " << state->totalRefs
               << L"  |  İsabet (Hit): " << state->algoData.hits
               << L"  |  Hata (Fault): " << state->algoData.faults
               << L"  |  Hata Oranı: " << fixed << setprecision(2) << fault_rate << L"%";

        HWND hInfoLbl = CreateWindow(L"STATIC", infoSS.str().c_str(), WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 32, 645, 20, hwnd, NULL, NULL, NULL);
        SendMessage(hInfoLbl, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
        g_labelColors[hInfoLbl] = RGB(0, 0, 220);

        // Kontrol Butonları
        HWND hBtnNext = CreateWindow(L"BUTTON", L"Sonraki Adım ▶", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            15, 75, 130, 30, hwnd, (HMENU)ID_DET_BTN_NEXT, NULL, NULL);
        SendMessage(hBtnNext, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        HWND hBtnReset = CreateWindow(L"BUTTON", L"Başa Sar ↺", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            155, 75, 110, 30, hwnd, (HMENU)ID_DET_BTN_RESET, NULL, NULL);
        SendMessage(hBtnReset, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        state->hStepLbl = CreateWindow(L"STATIC", L"Adım: 0 / 0", WS_VISIBLE | WS_CHILD | SS_RIGHT,
            520, 80, 150, 20, hwnd, NULL, NULL, NULL);
        SendMessage(state->hStepLbl, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        // Görsel Çerçeve Gösterimi
        HWND hGrpVis = CreateWindow(L"BUTTON", L" Anlık RAM Çerçeve Durumu ", WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
            10, 115, 665, 130, hwnd, NULL, NULL, NULL);
        SendMessage(hGrpVis, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        int boxWidth = 105;
        int spacing = 8;
        int totalW = state->numFrames * boxWidth + (state->numFrames - 1) * spacing;
        int startX = (685 - totalW) / 2;
        if (startX < 20) {
            boxWidth = (640 - (state->numFrames - 1) * 4) / state->numFrames;
            spacing = 4;
            startX = 20;
        }

        for (int i = 0; i < state->numFrames; ++i) {
            HWND hSlot = CreateWindow(L"SlotBoxClass", L"", WS_VISIBLE | WS_CHILD,
                startX + i * (boxWidth + spacing), 140, boxWidth, 60, hwnd, NULL, NULL, NULL);
            UpdateSlotBox(hSlot, L"Çerçeve " + to_wstring(i + 1) + L"\n[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x33, 0x33, 0x33));
            state->slotBoxes.push_back(hSlot);
        }

        state->hStatusLbl = CreateWindow(L"STATIC", L"Durum: Başlamadı", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 212, 645, 22, hwnd, NULL, NULL, NULL);
        SendMessage(state->hStatusLbl, WM_SETFONT, (WPARAM)g_hFontConsolas, TRUE);

        // Adım Geçmişi Tablosu (ListView)
        HWND hGrpTable = CreateWindow(L"BUTTON", L" Tüm Adım Geçmişi Dökümü ", WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
            10, 255, 665, 245, hwnd, NULL, NULL, NULL);
        SendMessage(hGrpTable, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        state->hListView = CreateWindow(WC_LISTVIEW, L"",
            WS_VISIBLE | WS_CHILD | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
            20, 278, 645, 210, hwnd, (HMENU)ID_DET_LISTVIEW, NULL, NULL);
        ListView_SetExtendedListViewStyle(state->hListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        LVCOLUMN lvc = { 0 };
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;

        lvc.fmt = LVCFMT_CENTER; lvc.cx = 80; lvc.pszText = (LPWSTR)L"Adım";
        ListView_InsertColumn(state->hListView, 0, &lvc);

        lvc.fmt = LVCFMT_CENTER; lvc.cx = 80; lvc.pszText = (LPWSTR)L"Talep";
        ListView_InsertColumn(state->hListView, 1, &lvc);

        lvc.fmt = LVCFMT_CENTER; lvc.cx = 100; lvc.pszText = (LPWSTR)L"Sonuç";
        ListView_InsertColumn(state->hListView, 2, &lvc);

        lvc.fmt = LVCFMT_LEFT; lvc.cx = 360; lvc.pszText = (LPWSTR)L"Çerçeve İçerikleri";
        ListView_InsertColumn(state->hListView, 3, &lvc);

        for (size_t i = 0; i < state->algoData.steps.size(); ++i) {
            const auto& s = state->algoData.steps[i];
            wstring sStep = to_wstring(s.step);
            wstring sPage = to_wstring(s.page);
            wstring sRes = s.is_hit ? L"HİT" : L"FAULT";

            wstring fStr = L"[";
            for (size_t j = 0; j < s.frames.size(); ++j) {
                fStr += (s.frames[j] != -1 ? to_wstring(s.frames[j]) : L"-");
                if (j + 1 < s.frames.size()) fStr += L", ";
            }
            fStr += L"]";

            LVITEM lvi = { 0 };
            lvi.mask = LVIF_TEXT;
            lvi.iItem = (int)i;
            lvi.pszText = (LPWSTR)sStep.c_str();
            ListView_InsertItem(state->hListView, &lvi);

            ListView_SetItemText(state->hListView, (int)i, 1, (LPWSTR)sPage.c_str());
            ListView_SetItemText(state->hListView, (int)i, 2, (LPWSTR)sRes.c_str());
            ListView_SetItemText(state->hListView, (int)i, 3, (LPWSTR)fStr.c_str());
        }

        UpdateDetailView(state);
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_DET_BTN_NEXT) {
            if (state->currentStep < (int)state->algoData.steps.size()) {
                state->currentStep++;
                UpdateDetailView(state);
            }
        } else if (id == ID_DET_BTN_RESET) {
            state->currentStep = 0;
            UpdateDetailView(state);
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        HWND hStatic = (HWND)lParam;
        if (g_labelColors.count(hStatic)) {
            SetTextColor(hdcStatic, g_labelColors[hStatic]);
            SetBkMode(hdcStatic, TRANSPARENT);
            return (LRESULT)GetSysColorBrush(COLOR_3DFACE);
        }
        break;
    }
    case WM_DESTROY: {
        delete state;
        return 0;
    }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void OpenDetailWindow(const AlgoResult& algoData) {
    if (!g_hasSimData) return;
    DetailWindowState* state = new DetailWindowState();
    state->algoData = algoData;
    state->numFrames = g_simData.num_frames;
    state->totalRefs = g_simData.total;
    state->currentStep = 0;

    wstring title = L"Detaylı İnceleme: " + algoData.name;
    HWND hDetWnd = CreateWindowEx(0, L"DetailWindowClass", title.c_str(),
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 700, 550,
        g_hMainWnd, NULL, GetModuleHandle(NULL), state);
    ShowWindow(hDetWnd, SW_SHOW);
}

// Genel Karşılaştırma Raporu Penceresi
LRESULT CALLBACK ReportWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HWND hTitle = CreateWindow(L"STATIC", L"ALGORİTMA PERFORMANS KARŞILAŞTIRMASI", WS_VISIBLE | WS_CHILD | SS_CENTER,
            10, 12, 515, 22, hwnd, NULL, NULL, NULL);
        SendMessage(hTitle, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        HWND hEdit = CreateWindow(L"EDIT", L"",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL | WS_HSCROLL,
            15, 42, 505, 255, hwnd, NULL, NULL, NULL);
        SendMessage(hEdit, WM_SETFONT, (WPARAM)g_hFontConsolas, TRUE);

        int tot = g_simData.total;
        vector<AlgoResult*> results = { &g_simData.fifo, &g_simData.lru, &g_simData.opt };
        int min_f = min({ g_simData.fifo.faults, g_simData.lru.faults, g_simData.opt.faults });

        wstringstream ss;
        ss << L"=======================================================\r\n";
        ss << left << setw(25) << L"Algoritma" << L" | "
           << setw(8) << L"Fault" << L" | "
           << setw(8) << L"Hit" << L" | Hata Oranı\r\n";
        ss << L"=======================================================\r\n";

        vector<wstring> best_names;
        for (auto* r : results) {
            double rate = tot > 0 ? ((double)r->faults / tot) * 100.0 : 0.0;
            wstring tag = (r->faults == min_f) ? L" [EN İYİ]" : L"";
            if (r->faults == min_f) best_names.push_back(r->name);

            wstringstream rateSS;
            rateSS << fixed << setprecision(2) << rate << L"%" << tag;

            ss << left << setw(25) << r->name << L" | "
               << setw(8) << r->faults << L" | "
               << setw(8) << r->hits << L" | "
               << rateSS.str() << L"\r\n";
        }

        ss << L"=======================================================\r\n\r\n";
        ss << L"🏆 En Başarılı: ";
        for (size_t i = 0; i < best_names.size(); ++i) {
            ss << best_names[i];
            if (i + 1 < best_names.size()) ss << L", ";
        }

        SetWindowText(hEdit, ss.str().c_str());
        return 0;
    }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void ShowGeneralReport() {
    if (!g_hasSimData) return;
    HWND hRepWnd = CreateWindowEx(0, L"ReportWindowClass", L"Genel Karşılaştırma Raporu",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 550, 350,
        g_hMainWnd, NULL, GetModuleHandle(NULL), NULL);
    ShowWindow(hRepWnd, SW_SHOW);
}

// Ana Ekran Güncelleme
void UpdateMainDisplay() {
    int total = g_hasSimData ? (int)g_simData.fifo.steps.size() : 0;
    if (!g_hasSimData || g_currentStep == 0) {
        wstring progStr = L"Adım: 0 / " + to_wstring(total);
        SetWindowText(g_hProgressLbl, progStr.c_str());
        SetLabelTextAndColor(g_hIncomingLbl, L"Gelen İstek: -", RGB(0, 0, 220));

        SetLabelTextAndColor(g_hStatusFifo, L"Durum: Başlangıç", RGB(0, 0, 0));
        SetLabelTextAndColor(g_hStatusLru, L"Durum: Başlangıç", RGB(0, 0, 0));
        SetLabelTextAndColor(g_hStatusOpt, L"Durum: Başlangıç", RGB(0, 0, 0));

        for (HWND h : g_slotsFifo) UpdateSlotBox(h, L"[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x33, 0x33, 0x33));
        for (HWND h : g_slotsLru)  UpdateSlotBox(h, L"[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x33, 0x33, 0x33));
        for (HWND h : g_slotsOpt)  UpdateSlotBox(h, L"[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x33, 0x33, 0x33));
        return;
    }

    int idx = g_currentStep - 1;
    wstring progStr = L"Adım: " + to_wstring(g_currentStep) + L" / " + to_wstring(total);
    SetWindowText(g_hProgressLbl, progStr.c_str());

    int curr_page = g_simData.fifo.steps[idx].page;
    SetLabelTextAndColor(g_hIncomingLbl, L"Gelen İstek: Sayfa " + to_wstring(curr_page), RGB(0, 0, 220));

    auto updateSection = [&](const AlgoResult& res, HWND hStatus, vector<HWND>& slots) {
        const StepInfo& step_info = res.steps[idx];
        if (step_info.is_hit) {
            SetLabelTextAndColor(hStatus, L"Durum: HİT (İsabet)", RGB(0, 128, 0));
        } else {
            wstring st = (step_info.replaced == -1)
                ? L"Durum: FAULT (Boş)"
                : L"Durum: FAULT (Kurban: " + to_wstring(step_info.replaced) + L")";
            SetLabelTextAndColor(hStatus, st, RGB(220, 0, 0));
        }

        for (int i = 0; i < g_simData.num_frames; ++i) {
            int f_val = step_info.frames[i];
            if (f_val == -1) {
                UpdateSlotBox(slots[i], L"Çerçeve " + to_wstring(i + 1) + L"\n[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x55, 0x55, 0x55));
            } else {
                PageStyle ps = GetPageStyle(f_val);
                UpdateSlotBox(slots[i], L"Çerçeve " + to_wstring(i + 1) + L"\n⭐ " + ps.label, ps.color, RGB(0, 0, 0));
            }
        }
    };

    updateSection(g_simData.fifo, g_hStatusFifo, g_slotsFifo);
    updateSection(g_simData.lru, g_hStatusLru, g_slotsLru);
    updateSection(g_simData.opt, g_hStatusOpt, g_slotsOpt);
}

void InitSimulation() {
    wchar_t refBuf[1024] = { 0 };
    GetWindowText(g_hEditRefs, refBuf, 1024);
    wstring refStr(refBuf);
    for (wchar_t& c : refStr) {
        if (c == L',') c = L' ';
    }

    wstringstream ss(refStr);
    vector<int> refs;
    wstring token;
    while (ss >> token) {
        try {
            size_t pos = 0;
            int val = stoi(token, &pos);
            if (pos != token.length()) throw invalid_argument("invalid");
            refs.push_back(val);
        } catch (...) {
            MessageBox(g_hMainWnd, L"Lütfen geçerli bir referans dizisi girin!", L"Hata", MB_OK | MB_ICONERROR);
            return;
        }
    }

    if (refs.empty()) {
        MessageBox(g_hMainWnd, L"Lütfen geçerli bir referans dizisi girin!", L"Hata", MB_OK | MB_ICONERROR);
        return;
    }

    wchar_t frameBuf[64] = { 0 };
    GetWindowText(g_hEditFrames, frameBuf, 64);
    int num_frames = 0;
    try {
        wstring fStr(frameBuf);
        size_t pos = 0;
        num_frames = stoi(fStr, &pos);
        if (pos != fStr.length() || num_frames <= 0 || num_frames > 10) {
            throw invalid_argument("invalid");
        }
    } catch (...) {
        MessageBox(g_hMainWnd, L"Çerçeve sayısı 1 ile 10 arasında olmalıdır.", L"Hata", MB_OK | MB_ICONERROR);
        return;
    }

    g_simData = RunSimulationLogic(refs, num_frames);
    g_hasSimData = true;
    g_currentStep = 0;

    EnableWindow(g_hBtnNext, TRUE);
    EnableWindow(g_hBtnDetFifo, TRUE);
    EnableWindow(g_hBtnDetLru, TRUE);
    EnableWindow(g_hBtnDetOpt, TRUE);

    auto rebuildSlots = [&](vector<HWND>& slots, int yPos) {
        for (HWND h : slots) DestroyWindow(h);
        slots.clear();
        int boxW = 80;
        int gap = 5;
        for (int i = 0; i < num_frames; ++i) {
            HWND hSlot = CreateWindow(L"SlotBoxClass", L"", WS_VISIBLE | WS_CHILD,
                30 + i * (boxW + gap), yPos, boxW, 55, g_hMainWnd, NULL, NULL, NULL);
            UpdateSlotBox(hSlot, L"Çerçeve " + to_wstring(i + 1) + L"\n[ Boş ]", RGB(0xe0, 0xe0, 0xe0), RGB(0x33, 0x33, 0x33));
            slots.push_back(hSlot);
        }
    };

    rebuildSlots(g_slotsFifo, 200);
    rebuildSlots(g_slotsLru, 355);
    rebuildSlots(g_slotsOpt, 510);

    UpdateMainDisplay();
}

void NextStep() {
    if (!g_hasSimData) return;
    int total = (int)g_simData.fifo.steps.size();
    if (g_currentStep < total) {
        g_currentStep++;
        UpdateMainDisplay();
        if (g_currentStep == total) {
            ShowGeneralReport();
        }
    }
}

void ResetSim() {
    g_currentStep = 0;
    if (g_hasSimData) {
        UpdateMainDisplay();
    }
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // 1. Ayar Paneli
        HWND hGrpSettings = CreateWindow(L"BUTTON", L" Simülasyon Genel Ayarları ", WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
            15, 10, 855, 60, hwnd, NULL, NULL, NULL);
        SendMessage(hGrpSettings, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        HWND hLblRef = CreateWindow(L"STATIC", L"Referans Dizisi:", WS_VISIBLE | WS_CHILD,
            25, 34, 100, 20, hwnd, NULL, NULL, NULL);
        SendMessage(hLblRef, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        wstring initialRefs = LoadRefsFromInputFile();
        g_hEditRefs = CreateWindow(L"EDIT", initialRefs.c_str(),
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            130, 31, 320, 24, hwnd, (HMENU)ID_EDIT_REFS, NULL, NULL);
        SendMessage(g_hEditRefs, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        HWND hLblFrm = CreateWindow(L"STATIC", L"Çerçeve Sayısı:", WS_VISIBLE | WS_CHILD,
            465, 34, 95, 20, hwnd, NULL, NULL, NULL);
        SendMessage(hLblFrm, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hEditFrames = CreateWindow(L"EDIT", L"3",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_CENTER,
            565, 31, 60, 24, hwnd, (HMENU)ID_EDIT_FRAMES, NULL, NULL);
        SendMessage(g_hEditFrames, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        HWND hBtnStart = CreateWindow(L"BUTTON", L"Simülasyonu Başlat",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            645, 29, 150, 28, hwnd, (HMENU)ID_BTN_START, NULL, NULL);
        SendMessage(hBtnStart, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        // 2. Ana Kontrol Çubuğu
        HWND hGrpCtrl = CreateWindow(L"BUTTON", L" Canlı İlerleme Kontrolü ", WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
            15, 80, 855, 65, hwnd, NULL, NULL, NULL);
        SendMessage(hGrpCtrl, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hBtnNext = CreateWindow(L"BUTTON", L"Sonraki Adım [SPACE / TAB]",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON | WS_DISABLED,
            25, 102, 185, 30, hwnd, (HMENU)ID_BTN_NEXT, NULL, NULL);
        SendMessage(g_hBtnNext, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        HWND hBtnReset = CreateWindow(L"BUTTON", L"Başa Sar",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            220, 102, 90, 30, hwnd, (HMENU)ID_BTN_RESET, NULL, NULL);
        SendMessage(hBtnReset, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        HWND hBtnReport = CreateWindow(L"BUTTON", L"Genel İstatistik Raporu",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            320, 102, 165, 30, hwnd, (HMENU)ID_BTN_REPORT, NULL, NULL);
        SendMessage(hBtnReport, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hIncomingLbl = CreateWindow(L"STATIC", L"Gelen İstek: -",
            WS_VISIBLE | WS_CHILD,
            505, 107, 190, 22, hwnd, NULL, NULL, NULL);
        SendMessage(g_hIncomingLbl, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
        g_labelColors[g_hIncomingLbl] = RGB(0, 0, 220);

        g_hProgressLbl = CreateWindow(L"STATIC", L"Adım: 0 / 0",
            WS_VISIBLE | WS_CHILD | SS_RIGHT,
            710, 108, 145, 20, hwnd, NULL, NULL, NULL);
        SendMessage(g_hProgressLbl, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        // 3. 3 Algoritma Bölümü
        auto createAlgoSection = [&](const wchar_t* title, int yTop, int btnId, HWND& hStatus, HWND& hBtnDet) {
            HWND hGrp = CreateWindow(L"BUTTON", title, WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                15, yTop, 855, 145, hwnd, NULL, NULL, NULL);
            SendMessage(hGrp, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

            hStatus = CreateWindow(L"STATIC", L"Durum: Bekleniyor", WS_VISIBLE | WS_CHILD,
                30, yTop + 22, 450, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hStatus, WM_SETFONT, (WPARAM)g_hFontConsolas, TRUE);

            hBtnDet = CreateWindow(L"BUTTON", L"🔍 Detaylı İncele (Ayrı Sekme)",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON | WS_DISABLED,
                645, yTop + 18, 210, 26, hwnd, (HMENU)(UINT_PTR)btnId, NULL, NULL);
            SendMessage(hBtnDet, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        };

        createAlgoSection(L" FIFO Algoritması (First-In, First-Out) ", 155, ID_BTN_DETAIL_FIFO, g_hStatusFifo, g_hBtnDetFifo);
        createAlgoSection(L" LRU Algoritması (Least Recently Used) ", 310, ID_BTN_DETAIL_LRU, g_hStatusLru, g_hBtnDetLru);
        createAlgoSection(L" Optimal Algoritma (OPT) ", 465, ID_BTN_DETAIL_OPT, g_hStatusOpt, g_hBtnDetOpt);

        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        switch (id) {
        case ID_BTN_START:       InitSimulation(); break;
        case ID_BTN_NEXT:        NextStep(); break;
        case ID_BTN_RESET:       ResetSim(); break;
        case ID_BTN_REPORT:      ShowGeneralReport(); break;
        case ID_BTN_DETAIL_FIFO: OpenDetailWindow(g_simData.fifo); break;
        case ID_BTN_DETAIL_LRU:  OpenDetailWindow(g_simData.lru); break;
        case ID_BTN_DETAIL_OPT:  OpenDetailWindow(g_simData.opt); break;
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        HWND hStatic = (HWND)lParam;
        if (g_labelColors.count(hStatic)) {
            SetTextColor(hdcStatic, g_labelColors[hStatic]);
            SetBkMode(hdcStatic, TRANSPARENT);
            return (LRESULT)GetSysColorBrush(COLOR_3DFACE);
        }
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX icex = { sizeof(INITCOMMONCONTROLSEX), ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icex);

    g_hFontNormal = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, TURKISH_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    g_hFontBold = CreateFont(17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, TURKISH_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    g_hFontConsolas = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, TURKISH_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");

    WNDCLASS wcSlot = { 0 };
    wcSlot.lpfnWndProc = SlotBoxProc;
    wcSlot.hInstance = hInstance;
    wcSlot.lpszClassName = L"SlotBoxClass";
    wcSlot.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wcSlot);

    WNDCLASS wcMain = { 0 };
    wcMain.lpfnWndProc = MainWndProc;
    wcMain.hInstance = hInstance;
    wcMain.lpszClassName = L"MainWindowClass";
    wcMain.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
    wcMain.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wcMain);

    WNDCLASS wcDet = { 0 };
    wcDet.lpfnWndProc = DetailWndProc;
    wcDet.hInstance = hInstance;
    wcDet.lpszClassName = L"DetailWindowClass";
    wcDet.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
    wcDet.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wcDet);

    WNDCLASS wcRep = { 0 };
    wcRep.lpfnWndProc = ReportWndProc;
    wcRep.hInstance = hInstance;
    wcRep.lpszClassName = L"ReportWindowClass";
    wcRep.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
    wcRep.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wcRep);

    g_hMainWnd = CreateWindowEx(0, L"MainWindowClass",
        L"OS Sayfa Değiştirme Simülatörü - Ana Kontrol Paneli",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 900, 665,
        NULL, NULL, hInstance, NULL);

    ShowWindow(g_hMainWnd, nCmdShow);

    MSG msg = { 0 };
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (msg.message == WM_KEYDOWN && (msg.wParam == VK_SPACE || msg.wParam == VK_TAB)) {
            HWND hFocus = GetFocus();
            if (msg.hwnd == g_hMainWnd || IsChild(g_hMainWnd, msg.hwnd)) {
                if (hFocus != g_hEditRefs && hFocus != g_hEditFrames) {
                    NextStep();
                    continue;
                }
            }
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    DeleteObject(g_hFontNormal);
    DeleteObject(g_hFontBold);
    DeleteObject(g_hFontConsolas);
    return 0;
}