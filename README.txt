DSA MUSIC PLAYER  (C++ / Win32, no external libraries)

RUN:      double-click MusicPlayer.exe
COMPILE:  build.bat  (MinGW / Dev-C++ g++)  or in Dev-C++ add linker flags:
          -lwinmm -lcomdlg32 -lgdi32 -lshell32 -luser32   and use C++11

DATA STRUCTURES (exhibition explanation)
 1. Doubly Linked List : playlist (add, insert at position, remove, move up/down, reverse)
 2. Merge Sort         : "Sort A-Z" on the linked list, O(n log n)
 3. Stack              : History tab, "Previous" pops the last played song
 4. Queue (FIFO)       : "Play Next" queue, has priority over normal Next
 5. Linear search      : live search box filters while you type
 6. Random pick        : Shuffle

FEATURES
 Play/Pause, Next, Previous, seek bar (click/drag), volume (click/drag/mouse wheel/mute),
 Shuffle, Repeat (off/all/one), auto-play next song, Favorites tab, Queue tab, History tab,
 drag & drop files or folders, multi-select Add, Insert at position, playlist auto-saved
 (playlist_data.txt next to the exe), animated vinyl + visualizer.

SHORTCUTS
 Space play/pause | N next | P previous | F favorite | S shuffle | R repeat | M mute
 Left/Right = seek 5s | Up/Down select | Enter play | Del remove | Right-click song = Play Next
