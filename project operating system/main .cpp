
#include <windows.h>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <iomanip>







using namespace std;

// ================= BUTTON IDs =================

#define BTN_RUN 1
#define BTN_CLEAR 2
#define BTN_ABOUT 3

#define ID_FRAMES 10
#define ID_PAGES 11

#define ID_FIFO 20
#define ID_LRU 21
#define ID_OPTIMAL 22
#define ID_SUMMARY 23

// ================= GLOBAL VARIABLES =================

HWND hFrames, hPages;
HWND hFIFO, hLRU, hOptimal, hSummary;

HFONT hFont, hTitleFont, hResultFont;

HBRUSH hBackgroundBrush;
HBRUSH hEditBrush;

// ================= RESULT STRUCT =================

struct Result
{
    int faults = 0;
    int hits = 0;
    wstring output;
};

// ================= LABEL =================

HWND createLabel(HWND hwnd, const wchar_t* text,
    int x, int y, int width, int height, HFONT font)
{
    HWND h = CreateWindowW(
        L"STATIC", text,
        WS_CHILD | WS_VISIBLE,
        x, y, width, height,
        hwnd, NULL, NULL, NULL
    );

    SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);

    return h;
}

// ================= EDIT =================

HWND createEdit(HWND hwnd, int id,
    int x, int y, int width, int height, DWORD style)
{
    HWND h = CreateWindowW(
        L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | style,
        x, y, width, height,
        hwnd, (HMENU)(INT_PTR)id, NULL, NULL
    );

    SendMessageW(h, WM_SETFONT, (WPARAM)hFont, TRUE);

    return h;
}

// ================= BUTTON =================

HWND createButton(HWND hwnd, int id,
    const wchar_t* text,
    int x, int y, int width, int height)
{
    HWND h = CreateWindowW(
        L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        x, y, width, height,
        hwnd, (HMENU)(INT_PTR)id, NULL, NULL
    );

    SendMessageW(h, WM_SETFONT, (WPARAM)hFont, TRUE);

    return h;
}

// ================= FIFO =================

Result FIFO(vector<int> pages, int frameCount)
{
    Result r;
    vector<int> frames(frameCount, -1);
    int pointer = 0;

    wstringstream out;

    out << L"PAGE    FRAMES       STATUS\n";
    out << L"--------------------------------\n";

    for (int page : pages)
    {
        bool found = false;

        for (int f : frames)
        {
            if (f == page)
            {
                found = true;
                break;
            }
        }

        if (found)
            r.hits++;
        else
        {
            r.faults++;
            frames[pointer] = page;
            pointer = (pointer + 1) % frameCount;
        }

        out << page << L"       ";

        for (int f : frames)
        {
            if (f == -1) out << L"- ";
            else out << f << L" ";
        }

        out << L"      " << (found ? L"HIT" : L"FAULT") << L"\n";
    }

    out << L"\nPage Faults: " << r.faults;
    out << L"\nPage Hits: " << r.hits;

    r.output = out.str();
    return r;
}

// ================= LRU =================

Result LRU(vector<int> pages, int frameCount)
{
    Result r;
    vector<int> frames(frameCount, -1);
    vector<int> lastUsed(frameCount, -1);

    wstringstream out;

    out << L"PAGE    FRAMES       STATUS\n";
    out << L"--------------------------------\n";

    for (int i = 0; i < (int)pages.size(); i++)
    {
        int page = pages[i];
        bool found = false;

        for (int j = 0; j < frameCount; j++)
        {
            if (frames[j] == page)
            {
                found = true;
                lastUsed[j] = i;
                break;
            }
        }

        if (found)
            r.hits++;
        else
        {
            r.faults++;

            int position = -1;

            for (int j = 0; j < frameCount; j++)
            {
                if (frames[j] == -1)
                {
                    position = j;
                    break;
                }
            }

            if (position == -1)
            {
                position = 0;

                for (int j = 1; j < frameCount; j++)
                {
                    if (lastUsed[j] < lastUsed[position])
                        position = j;
                }
            }

            frames[position] = page;
            lastUsed[position] = i;
        }

        out << page << L"       ";

        for (int f : frames)
        {
            if (f == -1) out << L"- ";
            else out << f << L" ";
        }

        out << L"      " << (found ? L"HIT" : L"FAULT") << L"\n";
    }

    out << L"\nPage Faults: " << r.faults;
    out << L"\nPage Hits: " << r.hits;

    r.output = out.str();
    return r;
}

// ================= OPTIMAL =================

Result Optimal(vector<int> pages, int frameCount)
{
    Result r;
    vector<int> frames(frameCount, -1);

    wstringstream out;

    out << L"PAGE    FRAMES       STATUS\n";
    out << L"--------------------------------\n";

    for (int i = 0; i < (int)pages.size(); i++)
    {
        int page = pages[i];
        bool found = false;

        for (int f : frames)
        {
            if (f == page)
            {
                found = true;
                break;
            }
        }

        if (found)
            r.hits++;
        else
        {
            r.faults++;

            int position = -1;

            for (int j = 0; j < frameCount; j++)
            {
                if (frames[j] == -1)
                {
                    position = j;
                    break;
                }
            }

            if (position == -1)
            {
                int farthest = -1;

                for (int j = 0; j < frameCount; j++)
                {
                    int nextUse = -1;

                    for (int k = i + 1; k < (int)pages.size(); k++)
                    {
                        if (pages[k] == frames[j])
                        {
                            nextUse = k;
                            break;
                        }
                    }

                    if (nextUse == -1)
                    {
                        position = j;
                        break;
                    }

                    if (nextUse > farthest)
                    {
                        farthest = nextUse;
                        position = j;
                    }
                }
            }

            frames[position] = page;
        }

        out << page << L"       ";

        for (int f : frames)
        {
            if (f == -1) out << L"- ";
            else out << f << L" ";
        }

        out << L"      " << (found ? L"HIT" : L"FAULT") << L"\n";
    }

    out << L"\nPage Faults: " << r.faults;
    out << L"\nPage Hits: " << r.hits;

    r.output = out.str();
    return r;
}

// ================= RUN SIMULATION =================

void RunSimulation(HWND hwnd)
{
    wchar_t frameText[100] = {};
    wchar_t pageText[2000] = {};

    GetWindowTextW(hFrames, frameText, 100);
    GetWindowTextW(hPages, pageText, 2000);

    int frameCount = _wtoi(frameText);

    if (frameCount <= 0 || frameCount > 100)
    {
        MessageBoxW(hwnd,
            L"Enter a valid number of frames (1-100).",
            L"Input Error", MB_OK | MB_ICONERROR);
        return;
    }

    vector<int> pages;
    wstringstream input(pageText);
    int number;

    while (input >> number)
    {
        if (number < 0)
        {
            MessageBoxW(hwnd,
                L"Page numbers must be zero or positive.",
                L"Input Error", MB_OK | MB_ICONERROR);
            return;
        }

        pages.push_back(number);
    }

    if (pages.empty())
    {
        MessageBoxW(hwnd,
            L"Enter page numbers separated by spaces.",
            L"Input Error", MB_OK | MB_ICONERROR);
        return;
    }

    Result a = FIFO(pages, frameCount);
    Result b = LRU(pages, frameCount);
    Result c = Optimal(pages, frameCount);
    int totalPages = (int)pages.size();


    double fifoFaultRate = (double)a.faults / totalPages * 100.0;
    double fifoHitRate = (double)a.hits / totalPages * 100.0;

    double lruFaultRate = (double)b.faults / totalPages * 100.0;
    double lruHitRate = (double)b.hits / totalPages * 100.0;

    double optimalFaultRate = (double)c.faults / totalPages * 100.0;
    double optimalHitRate = (double)c.hits / totalPages * 100.0;


    wstringstream fifoText, lruText, optimalText;

    fifoText << L"FIFO Results\n";
    fifoText << L"Page Faults: " << a.faults << L"\n";
    fifoText << L"Page Hits: " << a.hits << L"\n";
    fifoText << fixed << setprecision(2);
    fifoText << L"Fault Rate: " << fifoFaultRate << L"%\n";
    fifoText << L"Hit Rate: " << fifoHitRate << L"%";

    lruText << L"LRU Results\n";
    lruText << L"Page Faults: " << b.faults << L"\n";
    lruText << L"Page Hits: " << b.hits << L"\n";
    lruText << fixed << setprecision(2);
    lruText << L"Fault Rate: " << lruFaultRate << L"%\n";
    lruText << L"Hit Rate: " << lruHitRate << L"%";

    optimalText << L"Optimal Results\n";
    optimalText << L"Page Faults: " << c.faults << L"\n";
    optimalText << L"Page Hits: " << c.hits << L"\n";
    optimalText << fixed << setprecision(2);
    optimalText << L"Fault Rate: " << optimalFaultRate << L"%\n";
    optimalText << L"Hit Rate: " << optimalHitRate << L"%";


    

    

    

 




    SetWindowTextW(hFIFO, fifoText.str().c_str());
    SetWindowTextW(hLRU, lruText.str().c_str());
    SetWindowTextW(hOptimal, optimalText.str().c_str());
   

    


    

    // COMPARISON

    int best = a.faults;

    if (b.faults < best) best = b.faults;
    if (c.faults < best) best = c.faults;

    wstringstream summary;

    summary << L"========== ALGORITHM COMPARISON ==========\r\n\r\n";

    summary << L"FIFO: Faults = " << a.faults
        << L" | Hits = " << a.hits << L"\r\n";

    summary << L"LRU: Faults = " << b.faults
        << L" | Hits = " << b.hits << L"\r\n";

    summary << L"OPTIMAL: Faults = " << c.faults
        << L" | Hits = " << c.hits << L"\r\n\r\n";

    summary << L"========== BEST ALGORITHM ==========\r\n";

    if (a.faults == best) summary << L"FIFO ";
    if (b.faults == best) summary << L"LRU ";
    if (c.faults == best) summary << L"OPTIMAL ";

    summary << L"\r\nMinimum Page Faults: " << best;

    SetWindowTextW(hSummary, summary.str().c_str());
    
}

// ================= CLEAR RESULTS =================

void ClearResults()
{
    SetWindowTextW(hFrames, L"");
    SetWindowTextW(hPages, L"");
    SetWindowTextW(hFIFO, L"");
    SetWindowTextW(hLRU, L"");
    SetWindowTextW(hOptimal, L"");
    SetWindowTextW(hSummary, L"");
}

// ================= WINDOW PROCEDURE =================

LRESULT CALLBACK WindowProcedure(
    HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        HDC hdc = (HDC)wp;

        RECT rect;
        GetClientRect(hwnd, &rect);

        HBRUSH brush = CreateSolidBrush(RGB(18, 28, 48));
        FillRect(hdc, &rect, brush);

        DeleteObject(brush);
        return 1;
    }
    
    case WM_CREATE:
    {
        CreateWindowW(
            L"BUTTON", L"FIFO RESULTS",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            30, 220, 290, 250,
            hwnd, (HMENU)2001,
            GetModuleHandle(NULL), NULL
        );
        CreateWindowW(
            L"BUTTON", L"LRU RESULTS",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            350, 220, 290, 250,
            hwnd, (HMENU)2002,
            GetModuleHandle(NULL), NULL
        );
        CreateWindowW(
            L"BUTTON", L"OPTIMAL RESULTS",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            670, 220, 290, 250,
            hwnd, (HMENU)2003,
            GetModuleHandle(NULL), NULL
        );
        CreateWindowW(
            L"STATIC",
            L"ALGORITHM PERFORMANCE COMPARISON",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            200, 490, 600, 40,
            hwnd,
            (HMENU)3001,
            GetModuleHandle(NULL),
            NULL
        );
        CreateWindowW(
            L"STATIC",
            L"BEST ALGORITHM",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            350, 540, 300, 35,
            hwnd,
            (HMENU)3002,
            GetModuleHandle(NULL),
            NULL
        );
        CreateWindowW(
            L"STATIC",
            L"VIRTUAL MEMORY MANAGEMENT SIMULATOR",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            100, 20, 750, 50,
            hwnd,
            (HMENU)1001,
            GetModuleHandle(NULL),
            NULL
        );
        CreateWindowW(
            L"STATIC",
            L"Operating Systems | Page Replacement Algorithms",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            100, 65, 750, 30,
            hwnd,
            (HMENU)1002,
            GetModuleHandle(NULL),
            NULL
        );
        SendMessageW(GetDlgItem(hwnd, 1001), WM_SETFONT, (WPARAM)hTitleFont, TRUE);
        SendMessageW(GetDlgItem(hwnd, 1002), WM_SETFONT, (WPARAM)hFont, TRUE);
        hFont = CreateFontW(
            18, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH, L"Arial");

        hTitleFont = CreateFontW(
            27, 0, 0, 0, FW_BOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH, L"Arial");

        hResultFont = CreateFontW(
            16, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            FIXED_PITCH, L"Consolas");
        SendMessageW(hFIFO, WM_SETFONT, (WPARAM)hResultFont, TRUE);
        SendMessageW(hLRU, WM_SETFONT, (WPARAM)hResultFont, TRUE);
        SendMessageW(hOptimal, WM_SETFONT, (WPARAM)hResultFont, TRUE);
        SendMessageW(hSummary, WM_SETFONT, (WPARAM)hFont, TRUE);
   

        // TITLE

        createLabel(hwnd,
            L"VIRTUAL MEMORY MANAGEMENT SIMULATOR",
            140, 15, 750, 40, hTitleFont);

        // INPUTS

        createLabel(hwnd, L"Number of Frames:",
            30, 80, 160, 30, hFont);

        hFrames = createEdit(hwnd, ID_FRAMES,
            190, 75, 100, 30, ES_AUTOHSCROLL);

        createLabel(hwnd, L"Page Reference String:",
            330, 80, 190, 30, hFont);

        hPages = createEdit(hwnd, ID_PAGES,
            520, 75, 390, 30, ES_AUTOHSCROLL);

        // BUTTONS

        createButton(hwnd, BTN_RUN,
            L"RUN SIMULATION", 30, 120, 170, 40);

        createButton(hwnd, BTN_CLEAR,
            L"CLEAR RESULTS", 215, 120, 170, 40);

        createButton(hwnd, BTN_ABOUT,
            L"ABOUT PROJECT", 400, 120, 170, 40);

        // FIFO

        createLabel(hwnd, L"FIFO ALGORITHM",
            30, 185, 250, 30, hFont);

        hFIFO = createEdit(hwnd, ID_FIFO,
            30, 215, 290, 220,
            ES_MULTILINE | ES_AUTOVSCROLL |
            ES_READONLY | WS_VSCROLL);

        // LRU

        createLabel(hwnd, L"LRU ALGORITHM",
            350, 185, 250, 30, hFont);

        hLRU = createEdit(hwnd, ID_LRU,
            350, 215, 290, 220,
            ES_MULTILINE | ES_AUTOVSCROLL |
            ES_READONLY | WS_VSCROLL);

        // OPTIMAL

        createLabel(hwnd, L"OPTIMAL ALGORITHM",
            670, 185, 270, 30, hFont);

        hOptimal = createEdit(hwnd, ID_OPTIMAL,
            670, 215, 290, 220,
            ES_MULTILINE | ES_AUTOVSCROLL |
            ES_READONLY | WS_VSCROLL);

        SendMessageW(hFIFO, WM_SETFONT, (WPARAM)hResultFont, TRUE);
        SendMessageW(hLRU, WM_SETFONT, (WPARAM)hResultFont, TRUE);
        SendMessageW(hOptimal, WM_SETFONT, (WPARAM)hResultFont, TRUE);

        // SUMMARY

        createLabel(hwnd, L"COMPARISON SUMMARY",
            30, 465, 350, 30, hFont);

        hSummary = createEdit(hwnd, ID_SUMMARY,
            30, 500, 930, 140,
            ES_MULTILINE | ES_AUTOVSCROLL |
            ES_READONLY | WS_VSCROLL);

        SendMessageW(hSummary, WM_SETFONT, (WPARAM)hResultFont, TRUE);
        SetWindowPos(
            hwnd,
            NULL,
            0, 0,
            1020, 680,
            SWP_NOMOVE | SWP_NOZORDER
        );

        return 0;
    }

    // BUTTON COLORS

    case WM_DRAWITEM:
    {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lp;

        if (dis->CtlType != ODT_BUTTON)
            break;

        COLORREF buttonColor;

        if (dis->CtlID == BTN_RUN)
            buttonColor = RGB(40, 160, 90);
        else if (dis->CtlID == BTN_CLEAR)
            buttonColor = RGB(200, 60, 60);
        else
            buttonColor = RGB(40, 100, 180);

        HBRUSH brush = CreateSolidBrush(buttonColor);

        FillRect(dis->hDC, &dis->rcItem, brush);

        DeleteObject(brush);

        SetBkMode(dis->hDC, TRANSPARENT);
        SetTextColor(dis->hDC, RGB(255, 255, 255));

        SelectObject(dis->hDC, hFont);

        wchar_t buttonText[100] = {};
        GetWindowTextW(dis->hwndItem, buttonText, 100);

        RECT rc = dis->rcItem;

        if (dis->itemState & ODS_SELECTED)
            OffsetRect(&rc, 1, 1);

        DrawTextW(dis->hDC, buttonText, -1, &rc,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (dis->itemState & ODS_FOCUS)
            DrawFocusRect(dis->hDC, &dis->rcItem);

        return TRUE;
    }

    // LABEL AND RESULT COLORS

    case WM_CTLCOLORSTATIC:
    {
        HDC hdc = (HDC)wp;
        HWND control = (HWND)lp;

        SetBkMode(hdc, OPAQUE);
        if (control == hFIFO)
        {
            SetTextColor(hdc, RGB(30, 100, 220));
            SetBkColor(hdc, RGB(255, 255, 255));
            return (LRESULT)hEditBrush;
        }

        if (control == hLRU)
        {
            SetTextColor(hdc, RGB(140, 70, 200));
            SetBkColor(hdc, RGB(255, 255, 255));
            return (LRESULT)hEditBrush;
        }

        if (control == hOptimal)
        {
            SetTextColor(hdc, RGB(20, 150, 90));
            SetBkColor(hdc, RGB(255, 255, 255));
            return (LRESULT)hEditBrush;
        }

        if (control == hSummary)
        {
            SetTextColor(hdc, RGB(30, 45, 65));
            SetBkColor(hdc, RGB(255, 255, 255));
            return (LRESULT)hEditBrush;
        }

    }

    case WM_CTLCOLOREDIT:
    {
        HDC hdc = (HDC)wp;

        SetTextColor(hdc, RGB(30, 45, 65));
        SetBkColor(hdc, RGB(255, 255, 255));

        return (LRESULT)hEditBrush;
    }

    // BUTTON ACTIONS

    case WM_COMMAND:
    {
        switch (LOWORD(wp))
        {
        case BTN_RUN:
            RunSimulation(hwnd);
            return 0;

        case BTN_CLEAR:
            ClearResults();
            return 0;

        case BTN_ABOUT:
            MessageBoxW(hwnd,
                L"VIRTUAL MEMORY MANAGEMENT SIMULATOR\r\n\r\n"
                L"This project simulates three page replacement algorithms:\r\n\r\n"
                L"1. FIFO - First In First Out\r\n"
                L"2. LRU - Least Recently Used\r\n"
                L"3. Optimal - Optimal Page Replacement\r\n\r\n"
                L"It compares Page Faults and Page Hits.",
                L"About Project",
                MB_OK | MB_ICONINFORMATION);
            return 0;
        }

        break;
    }

    case WM_DESTROY:
        DeleteObject(hFont);
        DeleteObject(hTitleFont);
        DeleteObject(hResultFont);

        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ================= WIN MAIN =================

int WINAPI WinMain(
    HINSTANCE hInst,
    HINSTANCE hPrev,
    LPSTR lpCmdLine,
    int nCmdShow)
{
    hBackgroundBrush = CreateSolidBrush(RGB(18, 28, 48));
    hEditBrush = CreateSolidBrush(RGB(255, 255, 255));

    WNDCLASSW wc = {};

    wc.hInstance = hInst;
    wc.lpszClassName = L"VirtualMemoryWindow";
    wc.lpfnWndProc = WindowProcedure;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = hBackgroundBrush;
    wc.style = CS_HREDRAW | CS_VREDRAW;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(
        L"VirtualMemoryWindow",
        L"Virtual Memory Management Simulator",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1000, 720,
        NULL, NULL, hInst, NULL);

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};

    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DeleteObject(hBackgroundBrush);
    DeleteObject(hEditBrush);

    return (int)msg.wParam;
}
