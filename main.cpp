// =====================================================================
//  DSA MUSIC PLAYER  -  C++ / Win32 (no external libraries)
//  3rd Semester Data Structures & Algorithms - Exhibition Project
//
//  Data Structures used (all written by hand, no STL containers for the
//  core logic):
//    1. Doubly Linked List  -> the playlist (insert / remove / move / reverse)
//    2. Merge Sort          -> sort playlist A-Z (on the linked list)
//    3. Stack (linked)      -> play HISTORY ("Previous" button pops it)
//    4. Queue (linked)      -> "Play Next" QUEUE (FIFO)
//    5. Linear Search       -> live search / filter
//    6. Random pick         -> shuffle
// =====================================================================
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <string>
#include <vector>
#include <cwctype>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <ctime>

#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#endif

typedef std::wstring wstr;

// ---------------------------------------------------------------------
//  Small helpers
// ---------------------------------------------------------------------
static wstr toLower(const wstr& s) {
    wstr r = s;
    for (size_t i = 0; i < r.size(); ++i) r[i] = (wchar_t)towlower(r[i]);
    return r;
}
static wstr N(long v) {
    wchar_t b[40];
    wsprintfW(b, L"%ld", v);
    return wstr(b);
}
static wstr fmtTime(DWORD ms) {
    DWORD s = ms / 1000;
    wchar_t b[32];
    wsprintfW(b, L"%d:%02d", (int)(s / 60), (int)(s % 60));
    return wstr(b);
}
static std::string toUtf8(const wstr& w) {
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, NULL, NULL);
    return s;
}
static wstr fromUtf8(const std::string& s) {
    if (s.empty()) return wstr();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    wstr w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

// =====================================================================
//  DATA STRUCTURE 1 : DOUBLY LINKED LIST  (the playlist)
// =====================================================================
struct Song {
    int   id;
    wstr  path;
    wstr  title;
    wstr  key;      // lower-case title, used for sorting & searching
    bool  fav;
    Song* prev;
    Song* next;
    Song(int i, const wstr& p, const wstr& t)
        : id(i), path(p), title(t), key(toLower(t)), fav(false), prev(NULL), next(NULL) {}
};

class Playlist {
    Song* head;
    Song* tail;
    int   count;

    // unlink a node from its neighbours (does NOT delete it, does NOT touch count)
    void detach(Song* s) {
        if (s->prev) s->prev->next = s->next; else head = s->next;
        if (s->next) s->next->prev = s->prev; else tail = s->prev;
        s->prev = s->next = NULL;
    }
    // link node s just before node pos  (pos == NULL  ->  append at the tail)
    void attachBefore(Song* s, Song* pos) {
        if (pos == NULL) {
            s->prev = tail; s->next = NULL;
            if (tail) tail->next = s; else head = s;
            tail = s;
            return;
        }
        s->next = pos;
        s->prev = pos->prev;
        if (pos->prev) pos->prev->next = s; else head = s;
        pos->prev = s;
    }

    // ---- merge sort helpers (work on the 'next' pointers only) ----
    static Song* mergeLists(Song* a, Song* b) {
        Song dummy(0, L"", L"");
        Song* t = &dummy;
        while (a && b) {
            if (a->key <= b->key) { t->next = a; a = a->next; }
            else                  { t->next = b; b = b->next; }
            t = t->next;
        }
        t->next = a ? a : b;
        return dummy.next;
    }
    static Song* mergeSortList(Song* h) {
        if (!h || !h->next) return h;
        Song* slow = h;
        Song* fast = h->next;
        while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }
        Song* mid = slow->next;
        slow->next = NULL;
        return mergeLists(mergeSortList(h), mergeSortList(mid));
    }

public:
    Playlist() : head(NULL), tail(NULL), count(0) {}
    ~Playlist() { clear(); }

    Song* first() const { return head; }
    Song* last()  const { return tail; }
    int   size()  const { return count; }

    void clear() {
        Song* c = head;
        while (c) { Song* n = c->next; delete c; c = n; }
        head = tail = NULL;
        count = 0;
    }

    // get node at index - walks from whichever end is closer
    Song* get(int index) const {
        if (index < 0 || index >= count) return NULL;
        if (index < count / 2) {
            Song* c = head;
            for (int i = 0; i < index; ++i) c = c->next;
            return c;
        }
        Song* c = tail;
        for (int i = count - 1; i > index; --i) c = c->prev;
        return c;
    }
    Song* findById(int id) const {
        for (Song* c = head; c; c = c->next) if (c->id == id) return c;
        return NULL;
    }
    int indexOf(const Song* s) const {
        int i = 0;
        for (Song* c = head; c; c = c->next, ++i) if (c == s) return i;
        return -1;
    }

    // insert a brand-new song at index (index >= size  ->  at the end)
    Song* insertAt(int index, int id, const wstr& path, const wstr& title) {
        Song* s = new Song(id, path, title);
        Song* pos = (index >= count) ? NULL : get(index < 0 ? 0 : index);
        attachBefore(s, pos);
        ++count;
        return s;
    }
    Song* addBack(int id, const wstr& path, const wstr& title) {
        return insertAt(count, id, path, title);
    }

    void remove(Song* s) {
        if (!s) return;
        detach(s);
        delete s;
        --count;
    }

    bool moveUp(Song* s) {
        if (!s || !s->prev) return false;
        Song* p = s->prev;
        detach(s);
        attachBefore(s, p);
        return true;
    }
    bool moveDown(Song* s) {
        if (!s || !s->next) return false;
        Song* after = s->next->next;
        detach(s);
        attachBefore(s, after);
        return true;
    }

    void reverse() {
        Song* c = head;
        while (c) {
            Song* n = c->next;
            c->next = c->prev;
            c->prev = n;
            c = n;
        }
        Song* t = head; head = tail; tail = t;
    }

    // DATA STRUCTURE 2 : MERGE SORT on a linked list  (O(n log n))
    void sortByTitle() {
        head = mergeSortList(head);
        Song* p = NULL;
        for (Song* c = head; c; c = c->next) { c->prev = p; p = c; }
        tail = p;
    }
};

// =====================================================================
//  DATA STRUCTURE 3 : STACK (linked)  - play history
//  DATA STRUCTURE 4 : QUEUE (linked)  - "play next" queue
// =====================================================================
struct IntNode { int v; IntNode* next; };

class IntStack {
    IntNode* top;
    int n;
public:
    IntStack() : top(NULL), n(0) {}
    ~IntStack() { clear(); }
    int size() const { return n; }
    void push(int v) { IntNode* x = new IntNode; x->v = v; x->next = top; top = x; ++n; }
    bool pop(int& v) {
        if (!top) return false;
        IntNode* x = top; v = x->v; top = x->next; delete x; --n; return true;
    }
    void clear() { int t; while (pop(t)) {} }
    void removeAll(int v) {
        IntNode* prev = NULL; IntNode* c = top;
        while (c) {
            IntNode* nx = c->next;
            if (c->v == v) { if (prev) prev->next = nx; else top = nx; delete c; --n; }
            else prev = c;
            c = nx;
        }
    }
    void toVector(std::vector<int>& out) const {      // most recent first
        out.clear();
        for (IntNode* c = top; c; c = c->next) out.push_back(c->v);
    }
};

class IntQueue {
    IntNode* front;
    IntNode* rear;
    int n;
public:
    IntQueue() : front(NULL), rear(NULL), n(0) {}
    ~IntQueue() { clear(); }
    int size() const { return n; }
    void enqueue(int v) {
        IntNode* x = new IntNode; x->v = v; x->next = NULL;
        if (rear) rear->next = x; else front = x;
        rear = x; ++n;
    }
    bool dequeue(int& v) {
        if (!front) return false;
        IntNode* x = front; v = x->v; front = x->next;
        if (!front) rear = NULL;
        delete x; --n; return true;
    }
    void clear() { int t; while (dequeue(t)) {} }
    void removeNth(int idx) {
        IntNode* prev = NULL; IntNode* c = front; int i = 0;
        while (c && i < idx) { prev = c; c = c->next; ++i; }
        if (!c) return;
        if (prev) prev->next = c->next; else front = c->next;
        if (c == rear) rear = prev;
        delete c; --n;
    }
    void removeAll(int v) {
        IntNode* prev = NULL; IntNode* c = front;
        while (c) {
            IntNode* nx = c->next;
            if (c->v == v) {
                if (prev) prev->next = nx; else front = nx;
                if (c == rear) rear = prev;
                delete c; --n;
            } else prev = c;
            c = nx;
        }
    }
    void toVector(std::vector<int>& out) const {
        out.clear();
        for (IntNode* c = front; c; c = c->next) out.push_back(c->v);
    }
};

// =====================================================================
//  GLOBAL STATE
// =====================================================================
static const int WIN_W = 1020, WIN_H = 660;
static const int LIST_L = 380, LIST_R = 1000, LIST_T = 118;
static const int ROW_H = 42, VIS_ROWS = 9;
static const int LIST_B = LIST_T + VIS_ROWS * ROW_H;

#define C_BG     RGB(14, 14, 20)
#define C_PANEL  RGB(24, 24, 34)
#define C_PANEL2 RGB(38, 38, 54)
#define C_TEXT   RGB(236, 236, 246)
#define C_DIM    RGB(135, 135, 160)
#define C_ACC    RGB(124, 92, 255)
#define C_ACC2   RGB(0, 214, 255)
#define C_PINK   RGB(255, 85, 130)

enum {
    B_SHUF, B_PREV, B_PLAY, B_NEXT, B_REP,
    B_TAB0, B_TAB1, B_TAB2, B_TAB3,
    B_ADD, B_INSERT, B_REMOVE, B_UP, B_DOWN,
    B_SORT, B_REVERSE, B_FAV, B_QUEUE, B_CLEAR,
    B_COUNT
};
static RECT btnR[B_COUNT];

#define ID_SEARCH 201
#define ID_POS    202
#define TIMER_ID  1
#define ALIAS     L"dsa_player_audio"

static Playlist  pl;
static IntStack  history;
static IntQueue  upNext;
static int       nextId = 1;

static Song* playing   = NULL;
static bool  devOpen   = false;
static bool  isPaused  = false;
static bool  shuffleOn = false;
static int   repeatMode = 0;          // 0 off, 1 all, 2 one
static int   volume    = 800;         // 0..1000
static bool  muted     = false;
static DWORD curPos = 0, curLen = 0;

static int   tab = 0;                 // 0 playlist, 1 favourites, 2 queue, 3 history
static wstr  filterText;
static std::vector<Song*> view;
static std::vector<int>   queueIds;
static int   favCount = 0;
static int   sel = -1;
static int   scrollTop = 0;
static wstr  statusMsg = L"Welcome!  Click  + Add Songs  or drag & drop music files onto this window.";

static HWND  hwndMain, hSearch, hPos;
static HFONT fTitle, fBig, fNorm, fSmall, fSym, fSymBig;
static HBRUSH editBrush;
static int   hoverBtn = -1, hoverRow = -1;
static bool  dragSeek = false, dragVol = false;
static float bars[28];
static float spin = 0.0f;
static wstr  dataFile;

static const RECT PROG_R = { 40, 426, 340, 452 };
static const RECT VOL_R  = { 80, 566, 300, 590 };

// =====================================================================
//  PLAYLIST VIEW  (what is shown in the list, depends on tab + search)
// =====================================================================
static void setStatus(const wstr& s) { statusMsg = s; }

static void clampScroll() {
    int maxTop = (int)view.size() - VIS_ROWS;
    if (maxTop < 0) maxTop = 0;
    if (scrollTop > maxTop) scrollTop = maxTop;
    if (scrollTop < 0) scrollTop = 0;
}
static void ensureVisible() {
    if (sel < 0) return;
    if (sel < scrollTop) scrollTop = sel;
    else if (sel >= scrollTop + VIS_ROWS) scrollTop = sel - VIS_ROWS + 1;
    clampScroll();
}

static void rebuildView() {
    view.clear();
    wstr key = toLower(filterText);
    favCount = 0;
    for (Song* c = pl.first(); c; c = c->next) if (c->fav) ++favCount;
    upNext.toVector(queueIds);

    if (tab == 0 || tab == 1) {
        for (Song* c = pl.first(); c; c = c->next) {                 // linear search over the DLL
            if (tab == 1 && !c->fav) continue;
            if (!key.empty() && c->key.find(key) == wstr::npos) continue;
            view.push_back(c);
        }
    } else if (tab == 2) {
        for (size_t i = 0; i < queueIds.size(); ++i) {
            Song* s = pl.findById(queueIds[i]);
            if (s) view.push_back(s);
        }
    } else {
        std::vector<int> h;
        history.toVector(h);
        for (size_t i = 0; i < h.size(); ++i) {
            Song* s = pl.findById(h[i]);
            if (s) view.push_back(s);
        }
    }
    if (sel >= (int)view.size()) sel = (int)view.size() - 1;
    clampScroll();
}

// =====================================================================
//  SAVE / LOAD  (playlist survives closing the program)
// =====================================================================
static void savePlaylist() {
    FILE* f = _wfopen(dataFile.c_str(), L"wb");
    if (!f) return;
    for (Song* c = pl.first(); c; c = c->next) {
        std::string line = std::string(c->fav ? "1|" : "0|") + toUtf8(c->path) + "\n";
        fwrite(line.c_str(), 1, line.size(), f);
    }
    fclose(f);
}

static wstr makeTitle(const wstr& path) {
    size_t p = path.find_last_of(L"\\/");
    wstr name = (p == wstr::npos) ? path : path.substr(p + 1);
    size_t d = name.find_last_of(L'.');
    if (d != wstr::npos && d > 0) name = name.substr(0, d);
    for (size_t i = 0; i < name.size(); ++i) if (name[i] == L'_') name[i] = L' ';
    return name;
}
static wstr extOf(const wstr& path) {
    size_t d = path.find_last_of(L'.');
    if (d == wstr::npos) return L"";
    wstr e = toLower(path.substr(d + 1));
    for (size_t i = 0; i < e.size(); ++i) e[i] = (wchar_t)towupper(e[i]);
    return e;
}
static bool isAudioPath(const wstr& path) {
    wstr e = toLower(extOf(path));
    return e == L"mp3" || e == L"wav" || e == L"m4a" || e == L"wma" || e == L"aac" ||
           e == L"mpeg" || e == L"mpg" || e == L"mp4" || e == L"flac";
}

static void loadPlaylist() {
    FILE* f = _wfopen(dataFile.c_str(), L"rb");
    if (!f) return;
    std::string all;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) all.append(buf, n);
    fclose(f);
    size_t pos = 0;
    while (pos < all.size()) {
        size_t e = all.find('\n', pos);
        if (e == std::string::npos) e = all.size();
        std::string line = all.substr(pos, e - pos);
        pos = e + 1;
        while (!line.empty() && (line[line.size() - 1] == '\r')) line.erase(line.size() - 1);
        if (line.size() < 3 || line[1] != '|') continue;
        wstr path = fromUtf8(line.substr(2));
        if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) continue;   // file deleted
        Song* s = pl.addBack(nextId++, path, makeTitle(path));
        s->fav = (line[0] == '1');
    }
}

// =====================================================================
//  AUDIO  (Windows MCI)
// =====================================================================
static bool mci(const wstr& cmd, wstr* result = NULL) {
    wchar_t out[128]; out[0] = 0;
    MCIERROR e = mciSendStringW(cmd.c_str(), out, 128, NULL);
    if (result) *result = out;
    return e == 0;
}

static void applyVolume() {
    if (!devOpen) return;
    mci(wstr(L"setaudio ") + ALIAS + L" volume to " + N(muted ? 0 : volume));
}

static void closeAudio() {
    if (devOpen) {
        mci(wstr(L"stop ") + ALIAS);
        mci(wstr(L"close ") + ALIAS);
    }
    devOpen = false;
    isPaused = false;
}

static bool playSong(Song* s, bool pushHistory) {
    if (!s) return false;
    if (playing && pushHistory && playing != s) history.push(playing->id);
    closeAudio();

    wstr ext = toLower(extOf(s->path));
    wstr type;
    if (ext == L"wav") type = L" type waveaudio";
    else if (ext == L"mp3" || ext == L"mpeg" || ext == L"mpg") type = L" type mpegvideo";

    wstr cmd = wstr(L"open \"") + s->path + L"\"" + type + L" alias " + ALIAS;
    if (!mci(cmd)) {
        playing = s;
        curPos = curLen = 0;
        setStatus(L"Cannot play this file: " + s->title);
        return false;
    }
    mci(wstr(L"set ") + ALIAS + L" time format milliseconds");
    wstr len;
    mci(wstr(L"status ") + ALIAS + L" length", &len);
    curLen = (DWORD)_wtol(len.c_str());
    curPos = 0;
    devOpen = true;
    applyVolume();
    mci(wstr(L"play ") + ALIAS);
    playing = s;
    isPaused = false;
    setStatus(L"Now playing:  " + s->title);
    return true;
}

static void seekTo(DWORD ms) {
    if (!devOpen) return;
    if (curLen > 0 && ms > curLen) ms = curLen;
    mci(wstr(L"seek ") + ALIAS + L" to " + N((long)ms));
    if (!isPaused) mci(wstr(L"play ") + ALIAS);
    curPos = ms;
}

static Song* randomSong(Song* avoid) {
    int n = pl.size();
    if (n == 0) return NULL;
    int idx = rand() % n;
    Song* s = pl.get(idx);
    if (n > 1 && s == avoid) s = pl.get((idx + 1 + rand() % (n - 1)) % n);
    return s;
}

static void nextSong(bool fromAuto) {
    if (pl.size() == 0) return;
    Song* n = NULL;
    int qid;
    while (n == NULL && upNext.dequeue(qid)) n = pl.findById(qid);   // QUEUE has priority
    if (n == NULL) {
        if (shuffleOn) n = randomSong(playing);
        else if (playing) {
            n = playing->next;
            if (!n) {
                if (repeatMode == 1 || !fromAuto) n = pl.first();
                else {
                    closeAudio(); curPos = 0;
                    setStatus(L"Playlist finished.");
                    return;
                }
            }
        } else n = pl.first();
    }
    playSong(n, true);
}

static void prevSong() {
    if (pl.size() == 0) return;
    if (devOpen && curPos > 3000) { seekTo(0); return; }     // restart current song
    int id;
    while (history.pop(id)) {                                 // STACK pop
        Song* s = pl.findById(id);
        if (s) { playSong(s, false); return; }
    }
    Song* n = playing ? playing->prev : NULL;
    if (!n) n = pl.last();
    playSong(n, false);
}

static void togglePlay() {
    if (!devOpen) {
        Song* s = NULL;
        if (sel >= 0 && sel < (int)view.size()) s = view[sel];
        else if (playing) s = playing;
        else s = pl.first();
        if (s) playSong(s, true);
        else setStatus(L"Playlist is empty - add some songs first.");
        return;
    }
    if (isPaused) { mci(wstr(L"resume ") + ALIAS); isPaused = false; setStatus(L"Playing:  " + playing->title); }
    else          { mci(wstr(L"pause ")  + ALIAS); isPaused = true;  setStatus(L"Paused."); }
}

// =====================================================================
//  PLAYLIST ACTIONS
// =====================================================================
static void selectSong(Song* s) {
    sel = -1;
    for (size_t i = 0; i < view.size(); ++i) if (view[i] == s) { sel = (int)i; break; }
    ensureVisible();
}

static Song* addFile(const wstr& path, int index) {
    Song* s = (index < 0) ? pl.addBack(nextId++, path, makeTitle(path))
                          : pl.insertAt(index, nextId++, path, makeTitle(path));
    return s;
}

static int addPathRecursive(const wstr& path, int depth) {
    DWORD a = GetFileAttributesW(path.c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return 0;
    int added = 0;
    if (a & FILE_ATTRIBUTE_DIRECTORY) {
        if (depth > 4) return 0;
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((path + L"\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return 0;
        do {
            wstr name = fd.cFileName;
            if (name == L"." || name == L"..") continue;
            added += addPathRecursive(path + L"\\" + name, depth + 1);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    } else if (isAudioPath(path)) {
        addFile(path, -1);
        added = 1;
    }
    return added;
}

static std::vector<wstr> pickFiles(HWND owner) {
    std::vector<wstr> out;
    static wchar_t buf[32768];
    buf[0] = 0;
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = 32768;
    ofn.lpstrFilter = L"Audio Files\0*.mp3;*.wav;*.m4a;*.wma;*.aac;*.mpeg;*.mpg;*.mp4;*.flac\0All Files\0*.*\0";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&ofn)) return out;
    wstr first = buf;
    const wchar_t* p = buf + first.size() + 1;
    if (*p == 0) {
        out.push_back(first);
    } else {
        wstr dir = first;
        if (!dir.empty() && dir[dir.size() - 1] != L'\\') dir += L'\\';
        while (*p) { wstr name = p; out.push_back(dir + name); p += name.size() + 1; }
    }
    return out;
}

static void actAdd() {
    std::vector<wstr> files = pickFiles(hwndMain);
    for (size_t i = 0; i < files.size(); ++i) addFile(files[i], -1);
    if (!files.empty()) {
        tab = 0; rebuildView();
        if (sel < 0) sel = 0;
        savePlaylist();
        setStatus(N((long)files.size()) + L" song(s) added to the end of the playlist.");
    }
}

static void actInsert() {
    wchar_t t[16] = {0};
    GetWindowTextW(hPos, t, 15);
    int position = _wtoi(t);
    if (position < 1 || position > pl.size() + 1) {
        setStatus(L"Enter a valid position (1 to " + N(pl.size() + 1) + L") in the  Insert at #  box.");
        return;
    }
    std::vector<wstr> files = pickFiles(hwndMain);
    Song* firstAdded = NULL;
    for (size_t i = 0; i < files.size(); ++i) {
        Song* s = addFile(files[i], position - 1 + (int)i);
        if (!firstAdded) firstAdded = s;
    }
    if (!files.empty()) {
        tab = 0; SetWindowTextW(hSearch, L""); filterText = L"";
        rebuildView(); selectSong(firstAdded);
        savePlaylist();
        setStatus(L"Inserted at position " + N(position) + L".");
    }
}

static void actRemove() {
    if (sel < 0 || sel >= (int)view.size()) { setStatus(L"Select a song first."); return; }
    if (tab == 2) { upNext.removeNth(sel); rebuildView(); setStatus(L"Removed from queue."); return; }
    if (tab == 3) { setStatus(L"History is read-only (it is a stack)."); return; }
    Song* s = view[sel];
    wstr t = s->title;
    if (s == playing) { closeAudio(); playing = NULL; curPos = curLen = 0; }
    history.removeAll(s->id);
    upNext.removeAll(s->id);
    pl.remove(s);
    rebuildView();
    savePlaylist();
    setStatus(L"Removed:  " + t);
}

static void actMove(bool up) {
    if (tab != 0) { setStatus(L"Switch to the Playlist tab to re-order songs."); return; }
    if (sel < 0 || sel >= (int)view.size()) { setStatus(L"Select a song first."); return; }
    Song* s = view[sel];
    bool ok = up ? pl.moveUp(s) : pl.moveDown(s);
    if (!ok) { setStatus(up ? L"Already at the top." : L"Already at the bottom."); return; }
    rebuildView(); selectSong(s); savePlaylist();
}

static void actSort() {
    pl.sortByTitle();
    tab = 0; rebuildView(); savePlaylist();
    if (playing) selectSong(playing);
    setStatus(L"Playlist sorted A-Z using Merge Sort on the linked list.");
}

static void actReverse() {
    pl.reverse();
    tab = 0; rebuildView(); savePlaylist();
    setStatus(L"Playlist reversed (prev/next pointers swapped).");
}

static void toggleFav(Song* s) {
    if (!s) return;
    s->fav = !s->fav;
    Song* keep = (sel >= 0 && sel < (int)view.size()) ? view[sel] : NULL;
    rebuildView();
    if (keep) selectSong(keep);
    savePlaylist();
    setStatus(s->fav ? L"Added to Favorites:  " + s->title : L"Removed from Favorites:  " + s->title);
}

static void actFav() {
    if (sel < 0 || sel >= (int)view.size()) { setStatus(L"Select a song first."); return; }
    toggleFav(view[sel]);
}

static void actQueue() {
    if (sel < 0 || sel >= (int)view.size() || tab == 2) { setStatus(L"Select a song in Playlist/Favorites/History to queue it."); return; }
    upNext.enqueue(view[sel]->id);
    upNext.toVector(queueIds);
    setStatus(L"Queued as #" + N(upNext.size()) + L":  " + view[sel]->title);
}

static void actClear() {
    if (pl.size() == 0) return;
    if (MessageBoxW(hwndMain, L"Remove ALL songs from the playlist?", L"Clear Playlist",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    closeAudio();
    playing = NULL; curPos = curLen = 0;
    history.clear(); upNext.clear(); pl.clear();
    sel = -1; scrollTop = 0;
    rebuildView(); savePlaylist();
    setStatus(L"Playlist cleared.");
}

static void playRow(int idx, bool dblClick) {
    if (idx < 0 || idx >= (int)view.size()) return;
    Song* s = view[idx];
    if (tab == 2) { upNext.removeNth(idx); rebuildView(); }
    playSong(s, true);
    if (tab != 2) { sel = idx; } else { sel = -1; }
    (void)dblClick;
}

static void doAction(int id) {
    switch (id) {
    case B_SHUF: shuffleOn = !shuffleOn; setStatus(shuffleOn ? L"Shuffle ON" : L"Shuffle OFF"); break;
    case B_REP:
        repeatMode = (repeatMode + 1) % 3;
        setStatus(repeatMode == 0 ? L"Repeat OFF" : repeatMode == 1 ? L"Repeat ALL" : L"Repeat ONE");
        break;
    case B_PREV: prevSong(); rebuildView(); break;
    case B_NEXT: nextSong(false); rebuildView(); break;
    case B_PLAY: togglePlay(); rebuildView(); break;
    case B_TAB0: case B_TAB1: case B_TAB2: case B_TAB3:
        tab = id - B_TAB0; sel = -1; scrollTop = 0; rebuildView(); break;
    case B_ADD:     actAdd(); break;
    case B_INSERT:  actInsert(); break;
    case B_REMOVE:  actRemove(); break;
    case B_UP:      actMove(true); break;
    case B_DOWN:    actMove(false); break;
    case B_SORT:    actSort(); break;
    case B_REVERSE: actReverse(); break;
    case B_FAV:     actFav(); break;
    case B_QUEUE:   actQueue(); break;
    case B_CLEAR:   actClear(); break;
    }
}

// =====================================================================
//  DRAWING HELPERS (plain GDI, double-buffered)
// =====================================================================
static HFONT mkFont(int px, int weight, const wchar_t* face) {
    return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, face);
}
static void fillRR(HDC dc, int l, int t, int r, int b, int rad, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    HGDIOBJ ob = SelectObject(dc, br);
    HGDIOBJ op = SelectObject(dc, GetStockObject(NULL_PEN));
    RoundRect(dc, l, t, r + 1, b + 1, rad * 2, rad * 2);
    SelectObject(dc, op); SelectObject(dc, ob);
    DeleteObject(br);
}
static void fillCircle(HDC dc, int cx, int cy, int r, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    HGDIOBJ ob = SelectObject(dc, br);
    HGDIOBJ op = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, cx - r, cy - r, cx + r + 1, cy + r + 1);
    SelectObject(dc, op); SelectObject(dc, ob);
    DeleteObject(br);
}
static void ringCircle(HDC dc, int cx, int cy, int r, COLORREF c) {
    HPEN pen = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ op = SelectObject(dc, pen);
    HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, cx - r, cy - r, cx + r + 1, cy + r + 1);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(pen);
}
static void fillPoly(HDC dc, const POINT* p, int n, COLORREF c) {
    HBRUSH br = CreateSolidBrush(c);
    HGDIOBJ ob = SelectObject(dc, br);
    HGDIOBJ op = SelectObject(dc, GetStockObject(NULL_PEN));
    Polygon(dc, p, n);
    SelectObject(dc, op); SelectObject(dc, ob);
    DeleteObject(br);
}
static void fillRectC(HDC dc, int l, int t, int r, int b, COLORREF c) {
    RECT rc = { l, t, r, b };
    HBRUSH br = CreateSolidBrush(c);
    FillRect(dc, &rc, br);
    DeleteObject(br);
}
static void txt(HDC dc, HFONT f, COLORREF c, const wstr& s, int l, int t, int r, int b, UINT fl) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, c);
    HGDIOBJ o = SelectObject(dc, f);
    RECT rc = { l, t, r, b };
    DrawTextW(dc, s.c_str(), (int)s.size(), &rc, fl | DT_NOPREFIX);
    SelectObject(dc, o);
}
static COLORREF lerpC(COLORREF a, COLORREF b, float t) {
    if (t < 0) t = 0; if (t > 1) t = 1;
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
               (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
}
static COLORREF hueColor(unsigned h, float s, float v) {
    float hh = (float)(h % 360) / 60.0f;
    int i = (int)hh;
    float f = hh - i;
    float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    float r, g, b;
    switch (i) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    return RGB((int)(r * 255), (int)(g * 255), (int)(b * 255));
}
static unsigned hashStr(const wstr& s) {
    unsigned h = 5381;
    for (size_t i = 0; i < s.size(); ++i) h = h * 33 + (unsigned)s[i];
    return h;
}

static void layout() {
    // left panel controls
    btnR[B_SHUF] = { 30, 491, 100, 519 };
    btnR[B_PREV] = { 120, 485, 160, 525 };
    btnR[B_PLAY] = { 160, 475, 220, 535 };
    btnR[B_NEXT] = { 220, 485, 260, 525 };
    btnR[B_REP]  = { 280, 491, 350, 519 };
    // tabs
    for (int i = 0; i < 4; ++i) btnR[B_TAB0 + i] = { LIST_L + i * 106, 24, LIST_L + i * 106 + 98, 58 };
    // action buttons
    int ids1[5] = { B_ADD, B_INSERT, B_REMOVE, B_UP, B_DOWN };
    int ids2[5] = { B_SORT, B_REVERSE, B_FAV, B_QUEUE, B_CLEAR };
    for (int i = 0; i < 5; ++i) {
        btnR[ids1[i]] = { LIST_L + i * 124, 510, LIST_L + i * 124 + 114, 544 };
        btnR[ids2[i]] = { LIST_L + i * 124, 554, LIST_L + i * 124 + 114, 588 };
    }
}

static void drawPill(HDC dc, int id, const wstr& label, COLORREF base, COLORREF hover, COLORREF fg) {
    RECT& r = btnR[id];
    fillRR(dc, r.left, r.top, r.right, r.bottom, 10, hoverBtn == id ? hover : base);
    txt(dc, fNorm, fg, label, r.left, r.top, r.right, r.bottom, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void drawEqBars(HDC dc, int x, int y, COLORREF c, bool animate) {
    for (int i = 0; i < 3; ++i) {
        int h = animate ? 5 + (int)(bars[i * 5 + 2] * 0.3f) : 6;
        if (h > 18) h = 18;
        fillRectC(dc, x + i * 6, y + 18 - h, x + i * 6 + 4, y + 18, c);
    }
}

// =====================================================================
//  MAIN PAINT
// =====================================================================
static void paintAll(HDC dc, int W, int H) {
    fillRectC(dc, 0, 0, W, H, C_BG);

    // ---------------- LEFT PANEL (now playing) ----------------
    fillRR(dc, 20, 20, 360, 640, 18, C_PANEL);
    txt(dc, fTitle, C_TEXT, L"DSA Music Player", 40, 30, 340, 62, DT_LEFT | DT_SINGLELINE);
    txt(dc, fSmall, C_DIM, L"Doubly Linked List  |  Stack  |  Queue", 40, 60, 340, 80, DT_LEFT | DT_SINGLELINE);

    // vinyl record
    const int cx = 190, cy = 180, R = 92;
    wstr nowTitle = playing ? playing->title : L"No song selected";
    unsigned hs = playing ? hashStr(playing->title) : 220;
    COLORREF labelCol = hueColor(hs, 0.65f, 0.95f);
    fillCircle(dc, cx, cy, R + 6, devOpen && !isPaused ? lerpC(C_PANEL, labelCol, 0.35f) : C_PANEL2);
    fillCircle(dc, cx, cy, R, RGB(12, 12, 16));
    for (int g = 80; g > 40; g -= 8) ringCircle(dc, cx, cy, g, RGB(34, 34, 44));
    fillCircle(dc, cx, cy, 34, labelCol);
    fillCircle(dc, cx, cy, 6, C_PANEL);
    {
        float a1 = spin, a2 = spin + 3.14159f;
        for (int k = 0; k < 2; ++k) {
            float a = k ? a2 : a1;
            int dx = cx + (int)(cosf(a) * 66), dy = cy + (int)(sinf(a) * 66);
            fillCircle(dc, dx, dy, 3, RGB(70, 70, 90));
        }
    }
    txt(dc, fSymBig, RGB(255, 255, 255), L"\x266A", cx - 30, cy - 30, cx + 30, cy + 30, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // visualizer
    for (int i = 0; i < 28; ++i) {
        int h = (int)bars[i]; if (h < 3) h = 3; if (h > 46) h = 46;
        int x = 50 + i * 10;
        COLORREF c = lerpC(C_ACC, C_ACC2, (float)i / 27.0f);
        fillRR(dc, x, 346 - h, x + 6, 346, 2, c);
    }

    // title / info
    txt(dc, fBig, C_TEXT, nowTitle, 36, 360, 344, 392, DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_VCENTER);
    wstr sub;
    if (playing) {
        int idx = pl.indexOf(playing);
        sub = L"Track " + N(idx + 1) + L" of " + N(pl.size()) + (playing->fav ? L"   |   Favorite" : L"");
    } else sub = L"Playlist: " + N(pl.size()) + L" songs";
    txt(dc, fSmall, C_DIM, sub, 36, 392, 344, 414, DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // progress bar
    {
        int x0 = PROG_R.left, x1 = PROG_R.right, y = 438;
        fillRR(dc, x0, y - 3, x1, y + 3, 3, RGB(52, 52, 72));
        float ratio = (curLen > 0) ? (float)curPos / (float)curLen : 0.0f;
        if (ratio > 1) ratio = 1;
        int xf = x0 + (int)((x1 - x0) * ratio);
        if (xf > x0 + 2) fillRR(dc, x0, y - 3, xf, y + 3, 3, C_ACC);
        fillCircle(dc, xf, y, devOpen ? 7 : 5, devOpen ? C_TEXT : C_DIM);
        txt(dc, fSmall, C_DIM, fmtTime(curPos), x0, 450, x0 + 80, 470, DT_LEFT | DT_SINGLELINE);
        txt(dc, fSmall, C_DIM, fmtTime(curLen), x1 - 80, 450, x1, 470, DT_RIGHT | DT_SINGLELINE);
    }

    // transport buttons
    drawPill(dc, B_SHUF, L"Shuffle", shuffleOn ? C_ACC : C_PANEL2, shuffleOn ? lerpC(C_ACC, RGB(255,255,255), 0.2f) : RGB(54, 54, 76), shuffleOn ? RGB(255,255,255) : C_DIM);
    drawPill(dc, B_REP, repeatMode == 0 ? L"Repeat" : repeatMode == 1 ? L"Repeat All" : L"Repeat 1",
             repeatMode ? C_ACC : C_PANEL2, repeatMode ? lerpC(C_ACC, RGB(255,255,255), 0.2f) : RGB(54, 54, 76), repeatMode ? RGB(255,255,255) : C_DIM);
    {
        // prev
        RECT r = btnR[B_PREV]; int x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
        COLORREF c = hoverBtn == B_PREV ? RGB(255,255,255) : C_TEXT;
        fillRectC(dc, x - 10, y - 9, x - 7, y + 10, c);
        POINT p[3] = { { x + 10, y - 10 }, { x + 10, y + 10 }, { x - 6, y } };
        fillPoly(dc, p, 3, c);
        // next
        r = btnR[B_NEXT]; x = (r.left + r.right) / 2; y = (r.top + r.bottom) / 2;
        c = hoverBtn == B_NEXT ? RGB(255,255,255) : C_TEXT;
        fillRectC(dc, x + 8, y - 9, x + 11, y + 10, c);
        POINT q[3] = { { x - 10, y - 10 }, { x - 10, y + 10 }, { x + 6, y } };
        fillPoly(dc, q, 3, c);
        // play / pause
        r = btnR[B_PLAY]; x = (r.left + r.right) / 2; y = (r.top + r.bottom) / 2;
        fillCircle(dc, x, y, hoverBtn == B_PLAY ? 31 : 29, hoverBtn == B_PLAY ? lerpC(C_ACC, RGB(255,255,255), 0.18f) : C_ACC);
        if (devOpen && !isPaused) {
            fillRectC(dc, x - 9, y - 11, x - 3, y + 12, RGB(255,255,255));
            fillRectC(dc, x + 3, y - 11, x + 9, y + 12, RGB(255,255,255));
        } else {
            POINT t[3] = { { x - 7, y - 12 }, { x - 7, y + 12 }, { x + 13, y } };
            fillPoly(dc, t, 3, RGB(255,255,255));
        }
    }

    // volume
    {
        txt(dc, fSmall, muted ? C_PINK : C_DIM, muted ? L"Muted" : L"Volume", 36, 566, 82, 590, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        int x0 = VOL_R.left, x1 = VOL_R.right, y = 578;
        fillRR(dc, x0, y - 3, x1, y + 3, 3, RGB(52, 52, 72));
        int shown = muted ? 0 : volume;
        int xf = x0 + (int)((x1 - x0) * (shown / 1000.0f));
        if (xf > x0 + 2) fillRR(dc, x0, y - 3, xf, y + 3, 3, C_ACC2);
        fillCircle(dc, xf, y, 6, C_TEXT);
        txt(dc, fSmall, C_DIM, N(shown / 10) + L"%", x1 + 8, 566, x1 + 55, 590, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    txt(dc, fSmall, RGB(95, 95, 120), L"Space: Play/Pause   N/P: Next/Prev   F: Fav   Del: Remove",
        30, 606, 352, 628, DT_CENTER | DT_SINGLELINE);

    // ---------------- RIGHT PANEL ----------------
    fillRR(dc, 370, 12, 1008, 648, 18, C_PANEL);

    // tabs
    {
        wstr labels[4];
        labels[0] = L"Playlist (" + N(pl.size()) + L")";
        labels[1] = L"Favorites (" + N(favCount) + L")";
        labels[2] = L"Queue (" + N(upNext.size()) + L")";
        labels[3] = L"History (" + N(history.size()) + L")";
        for (int i = 0; i < 4; ++i) {
            int id = B_TAB0 + i;
            RECT& r = btnR[id];
            bool act = (tab == i);
            COLORREF bg = act ? C_ACC : (hoverBtn == id ? RGB(54, 54, 76) : C_PANEL2);
            fillRR(dc, r.left, r.top, r.right, r.bottom, 12, bg);
            txt(dc, fSmall, act ? RGB(255,255,255) : C_DIM, labels[i], r.left, r.top, r.right, r.bottom, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    // search box + insert position box (the real EDIT controls sit on top)
    fillRR(dc, 380, 70, 790, 104, 12, C_PANEL2);
    txt(dc, fSmall, C_DIM, L"Search", 394, 70, 450, 104, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    txt(dc, fSmall, C_DIM, L"Insert at #", 806, 70, 890, 104, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    fillRR(dc, 898, 70, 990, 104, 12, C_PANEL2);

    // list
    {
        HRGN clip = CreateRectRgn(LIST_L, LIST_T, LIST_R, LIST_B);
        SelectClipRgn(dc, clip);
        if (view.empty()) {
            wstr msg = (tab == 0) ? (filterText.empty() ? L"Your playlist is empty.\n\nClick  + Add Songs  or drag & drop\nmusic files / folders into this window."
                                                       : L"No song matches your search.")
                     : (tab == 1) ? L"No favorite songs yet.\nSelect a song and press  Favorite  (or the heart)."
                     : (tab == 2) ? L"The queue is empty.\nSelect a song and press  Play Next  (or right-click it)."
                                  : L"Nothing played yet.\nPlayed songs are pushed here (stack).";
            txt(dc, fNorm, C_DIM, msg, LIST_L, LIST_T + 40, LIST_R, LIST_B, DT_CENTER | DT_WORDBREAK);
        }
        for (int i = 0; i < VIS_ROWS; ++i) {
            int idx = scrollTop + i;
            if (idx >= (int)view.size()) break;
            Song* s = view[idx];
            int top = LIST_T + i * ROW_H;
            int l = LIST_L + 4, r = LIST_R - 16;
            bool isSel = (idx == sel), isHov = (idx == hoverRow), isPlay = (s == playing);
            if (isSel)      fillRR(dc, l, top + 2, r, top + ROW_H - 2, 10, RGB(52, 46, 100));
            else if (isHov) fillRR(dc, l, top + 2, r, top + ROW_H - 2, 10, RGB(36, 36, 52));

            if (isPlay && devOpen) drawEqBars(dc, l + 14, top + 12, C_ACC2, !isPaused);
            else txt(dc, fSmall, C_DIM, N(idx + 1), l + 8, top, l + 44, top + ROW_H, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // queue badge
            int qpos = -1;
            for (size_t q = 0; q < queueIds.size(); ++q) if (queueIds[q] == s->id) { qpos = (int)q + 1; break; }
            int titleR = r - 140;
            if (qpos > 0 && tab != 2) {
                txt(dc, fSmall, C_ACC2, L"NEXT #" + N(qpos), r - 195, top, r - 120, top + ROW_H, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                titleR = r - 200;
            }
            txt(dc, fNorm, isPlay ? C_ACC2 : C_TEXT, s->title, l + 54, top, titleR, top + ROW_H, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            txt(dc, fSmall, RGB(100, 100, 128), extOf(s->path), r - 112, top, r - 52, top + ROW_H, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            txt(dc, fSym, s->fav ? C_PINK : RGB(95, 95, 120), s->fav ? L"\x2665" : L"\x2661", r - 44, top, r - 6, top + ROW_H, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        // scrollbar
        if ((int)view.size() > VIS_ROWS) {
            int trackH = LIST_B - LIST_T;
            int thumbH = trackH * VIS_ROWS / (int)view.size(); if (thumbH < 24) thumbH = 24;
            int maxTop = (int)view.size() - VIS_ROWS;
            int ty = LIST_T + (trackH - thumbH) * scrollTop / maxTop;
            fillRR(dc, LIST_R - 8, ty, LIST_R - 3, ty + thumbH, 2, RGB(80, 80, 110));
        }
        SelectClipRgn(dc, NULL);
        DeleteObject(clip);
    }

    // action buttons
    drawPill(dc, B_ADD,     L"+ Add Songs", C_ACC, lerpC(C_ACC, RGB(255,255,255), 0.18f), RGB(255,255,255));
    drawPill(dc, B_INSERT,  L"Insert at #", C_PANEL2, RGB(54,54,76), C_TEXT);
    drawPill(dc, B_REMOVE,  L"Remove", RGB(110, 40, 62), RGB(150, 52, 80), C_TEXT);
    drawPill(dc, B_UP,      L"Move Up", C_PANEL2, RGB(54,54,76), C_TEXT);
    drawPill(dc, B_DOWN,    L"Move Down", C_PANEL2, RGB(54,54,76), C_TEXT);
    drawPill(dc, B_SORT,    L"Sort A-Z", C_PANEL2, RGB(54,54,76), C_TEXT);
    drawPill(dc, B_REVERSE, L"Reverse", C_PANEL2, RGB(54,54,76), C_TEXT);
    drawPill(dc, B_FAV,     L"Favorite", C_PANEL2, RGB(54,54,76), C_PINK);
    drawPill(dc, B_QUEUE,   L"Play Next", C_PANEL2, RGB(54,54,76), C_ACC2);
    drawPill(dc, B_CLEAR,   L"Clear All", RGB(70, 30, 44), RGB(110, 40, 62), C_TEXT);

    // status bar
    fillRR(dc, 380, 600, 990, 634, 10, RGB(18, 18, 26));
    txt(dc, fSmall, C_TEXT, statusMsg, 392, 600, 990 - 12, 634, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

// =====================================================================
//  MOUSE / KEYBOARD
// =====================================================================
static int rowFromPoint(int x, int y) {
    if (x < LIST_L || x >= LIST_R || y < LIST_T || y >= LIST_B) return -1;
    int idx = scrollTop + (y - LIST_T) / ROW_H;
    return (idx < (int)view.size()) ? idx : -1;
}
static int buttonFromPoint(int x, int y) {
    POINT p = { x, y };
    for (int i = 0; i < B_COUNT; ++i) if (PtInRect(&btnR[i], p)) return i;
    return -1;
}

static void seekFromX(int x) {
    float r = (float)(x - PROG_R.left) / (float)(PROG_R.right - PROG_R.left);
    if (r < 0) r = 0; if (r > 1) r = 1;
    if (devOpen && curLen > 0) seekTo((DWORD)(r * curLen));
}
static void volumeFromX(int x) {
    float r = (float)(x - VOL_R.left) / (float)(VOL_R.right - VOL_R.left);
    if (r < 0) r = 0; if (r > 1) r = 1;
    volume = (int)(r * 1000);
    muted = false;
    applyVolume();
}

static void onLButton(HWND hwnd, int x, int y, bool dbl) {
    SetFocus(hwnd);
    POINT p = { x, y };

    int b = buttonFromPoint(x, y);
    if (b >= 0) { doAction(b); return; }

    RECT pr = PROG_R;
    if (PtInRect(&pr, p)) { dragSeek = true; SetCapture(hwnd); seekFromX(x); return; }
    RECT vr = VOL_R;
    if (PtInRect(&vr, p)) { dragVol = true; SetCapture(hwnd); volumeFromX(x); return; }
    if (x >= 36 && x <= 80 && y >= 566 && y <= 590) {       // click "Volume" label = mute
        muted = !muted; applyVolume(); return;
    }

    int row = rowFromPoint(x, y);
    if (row >= 0) {
        if (x >= LIST_R - 60 && x < LIST_R - 14) { toggleFav(view[row]); return; }   // heart
        sel = row;
        if (dbl) playRow(row, true);
        return;
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        hwndMain = hwnd;
        fTitle  = mkFont(24, FW_BOLD, L"Segoe UI");
        fBig    = mkFont(20, FW_BOLD, L"Segoe UI");
        fNorm   = mkFont(15, FW_NORMAL, L"Segoe UI");
        fSmall  = mkFont(13, FW_NORMAL, L"Segoe UI");
        fSym    = mkFont(20, FW_NORMAL, L"Segoe UI Symbol");
        fSymBig = mkFont(44, FW_NORMAL, L"Segoe UI Symbol");
        editBrush = CreateSolidBrush(C_PANEL2);
        layout();

        hSearch = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                  452, 79, 330, 18, hwnd, (HMENU)ID_SEARCH, GetModuleHandle(NULL), NULL);
        hPos    = CreateWindowExW(0, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_NUMBER | ES_CENTER,
                                  912, 79, 64, 18, hwnd, (HMENU)ID_POS, GetModuleHandle(NULL), NULL);
        SendMessageW(hSearch, WM_SETFONT, (WPARAM)fNorm, TRUE);
        SendMessageW(hPos,    WM_SETFONT, (WPARAM)fNorm, TRUE);

        DragAcceptFiles(hwnd, TRUE);

        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(NULL, exe, MAX_PATH);
        wstr dir = exe;
        size_t sl = dir.find_last_of(L"\\/");
        dir = (sl == wstr::npos) ? L"" : dir.substr(0, sl + 1);
        dataFile = dir + L"playlist_data.txt";

        for (int i = 0; i < 28; ++i) bars[i] = 3;
        loadPlaylist();
        rebuildView();
        if (!view.empty()) sel = 0;
        if (pl.size() > 0) setStatus(L"Loaded " + N(pl.size()) + L" song(s) from your saved playlist.");
        SetTimer(hwnd, TIMER_ID, 60, NULL);
        SetFocus(hwnd);
        return 0;
    }

    case WM_TIMER: {
        if (devOpen) {
            wstr res;
            if (mci(wstr(L"status ") + ALIAS + L" position", &res)) curPos = (DWORD)_wtol(res.c_str());
            if (!isPaused) {
                wstr mode;
                mci(wstr(L"status ") + ALIAS + L" mode", &mode);
                if (mode == L"stopped" && curLen > 0 && curPos + 1000 >= curLen) {
                    if (repeatMode == 2 && playing) playSong(playing, false);
                    else nextSong(true);
                    rebuildView();
                }
            }
        }
        bool active = devOpen && !isPaused;
        if (active) spin += 0.07f;
        for (int i = 0; i < 28; ++i) {
            float target = 3.0f;
            if (active) {
                float shape = 0.55f + 0.45f * sinf((float)i * 0.45f + spin * 1.3f);
                target = 6.0f + (float)(rand() % 40) * shape;
            }
            bars[i] += (target - bars[i]) * 0.45f;
        }
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int W = rc.right, H = rc.bottom;
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bm = CreateCompatibleBitmap(dc, W, H);
        HGDIOBJ old = SelectObject(mem, bm);
        paintAll(mem, W, H);
        BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bm);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wp;
        SetTextColor(hdc, C_TEXT);
        SetBkColor(hdc, C_PANEL2);
        return (LRESULT)editBrush;
    }

    case WM_COMMAND:
        if (LOWORD(wp) == ID_SEARCH && HIWORD(wp) == EN_CHANGE) {
            wchar_t t[256] = {0};
            GetWindowTextW(hSearch, t, 255);
            filterText = t;
            sel = -1; scrollTop = 0;
            rebuildView();
            if (!view.empty()) sel = 0;
            if (!filterText.empty()) setStatus(N((long)view.size()) + L" result(s) for \"" + filterText + L"\"");
        }
        return 0;

    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (dragSeek) { seekFromX(x); return 0; }
        if (dragVol)  { volumeFromX(x); return 0; }
        hoverBtn = buttonFromPoint(x, y);
        hoverRow = rowFromPoint(x, y);
        return 0;
    }
    case WM_LBUTTONDOWN:   onLButton(hwnd, (short)LOWORD(lp), (short)HIWORD(lp), false); return 0;
    case WM_LBUTTONDBLCLK: onLButton(hwnd, (short)LOWORD(lp), (short)HIWORD(lp), true);  return 0;
    case WM_LBUTTONUP:
        if (dragSeek || dragVol) { dragSeek = dragVol = false; ReleaseCapture(); }
        return 0;
    case WM_RBUTTONDOWN: {
        int row = rowFromPoint((short)LOWORD(lp), (short)HIWORD(lp));
        if (row >= 0 && tab != 2) { sel = row; actQueue(); }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
        ScreenToClient(hwnd, &p);
        int delta = (short)HIWORD(wp) / WHEEL_DELTA;
        if (p.x >= LIST_L) { scrollTop -= delta * 2; clampScroll(); }
        else { volume += delta * 50; if (volume < 0) volume = 0; if (volume > 1000) volume = 1000; muted = false; applyVolume(); }
        return 0;
    }
    case WM_KEYDOWN: {
        switch (wp) {
        case VK_SPACE:  togglePlay(); rebuildView(); break;
        case VK_RETURN: if (sel >= 0) playRow(sel, true); break;
        case VK_UP:     if (sel > 0) { --sel; ensureVisible(); } break;
        case VK_DOWN:   if (sel < (int)view.size() - 1) { ++sel; ensureVisible(); } break;
        case VK_DELETE: actRemove(); break;
        case VK_LEFT:   if (devOpen) seekTo(curPos > 5000 ? curPos - 5000 : 0); break;
        case VK_RIGHT:  if (devOpen) seekTo(curPos + 5000); break;
        case 'N': nextSong(false); rebuildView(); break;
        case 'P': prevSong(); rebuildView(); break;
        case 'F': actFav(); break;
        case 'S': doAction(B_SHUF); break;
        case 'R': doAction(B_REP); break;
        case 'M': muted = !muted; applyVolume(); break;
        }
        return 0;
    }

    case WM_DROPFILES: {
        HDROP h = (HDROP)wp;
        UINT n = DragQueryFileW(h, 0xFFFFFFFF, NULL, 0);
        int added = 0;
        for (UINT i = 0; i < n; ++i) {
            wchar_t path[1024];
            DragQueryFileW(h, i, path, 1024);
            added += addPathRecursive(path, 0);
        }
        DragFinish(h);
        tab = 0;
        rebuildView();
        if (sel < 0 && !view.empty()) sel = 0;
        savePlaylist();
        setStatus(added > 0 ? N(added) + L" song(s) added by drag & drop." : L"No supported audio files found in what you dropped.");
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ID);
        closeAudio();
        savePlaylist();
        DeleteObject(fTitle); DeleteObject(fBig); DeleteObject(fNorm);
        DeleteObject(fSmall); DeleteObject(fSym); DeleteObject(fSymBig);
        DeleteObject(editBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    srand((unsigned)time(NULL));
    const wchar_t* CLS = L"DsaMusicPlayerWnd";

    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.lpszClassName = CLS;
    if (!RegisterClassW(&wc)) return 0;

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT wr = { 0, 0, WIN_W, WIN_H };
    AdjustWindowRect(&wr, style, FALSE);
    int w = wr.right - wr.left, h = wr.bottom - wr.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    if (x < 0) x = 0; if (y < 0) y = 0;

    HWND hwnd = CreateWindowExW(0, CLS, L"DSA Music Player", style, x, y, w, h, NULL, NULL, hInst, NULL);
    if (!hwnd) return 0;
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
}
