# DSA Music Player – Project Documentation

## 1. Introduction
DSA Music Player is a Windows desktop music player developed using C++ and the Windows Win32 API. The project demonstrates the practical implementation of Data Structures and Algorithms in a music player application.

## 2. Project Objectives
- Understand and implement data structures in C++.
- Develop a desktop-based music player.
- Manage songs using linked lists.
- Implement searching and sorting techniques.
- Understand stack and queue operations through music playback.

## 3. Technologies Used
- Programming Language: C++
- GUI: Windows Win32 API
- Audio Playback: Windows Multimedia API
- Compiler: MinGW G++
- Programming Standard: C++11

## 4. Main Features

1. Play and Pause music.
2. Next and Previous song controls.
3. Add and remove songs.
4. Insert songs at a specific position.
5. Shuffle and Repeat modes.
6. Favorites management.
7. Playback history.
8. Play Next queue.
9. Live song searching.
10. Volume control and seeking.
11. Drag and drop music files and folders.
12. Automatic playlist saving.
13. Animated vinyl and music visualizer.

## 5. Data Structures and Algorithms

### 5.1 Doubly Linked List
The playlist uses a Doubly Linked List. Each node maintains links to the previous and next song. It supports adding, inserting, deleting, moving and reversing songs.

### 5.2 Merge Sort
Merge Sort is used to arrange songs alphabetically using the Sort A-Z feature. Its time complexity is O(n log n).

### 5.3 Stack
A Stack is used to maintain playback history. The Previous feature uses the history to return to previously played songs.

### 5.4 Queue
A Queue follows the FIFO (First In, First Out) principle. It manages songs added through the Play Next feature.

### 5.5 Linear Search
Linear Search is used to find and filter songs by title through the search box.

### 5.6 Random Selection
Random selection is used to implement Shuffle functionality.

## 6. Audio Playback
The application uses Windows multimedia functionality to control music playback. It provides Play, Pause, Next, Previous, Volume and Seek controls.

## 7. Playlist Storage
The application automatically saves playlist information in `playlist_data.txt` next to the executable. The original music files should remain available at their saved locations.

## 8. Conclusion
The DSA Music Player demonstrates the practical use of data structures and algorithms in software development. It combines music playback and playlist management with linked lists, stacks, queues, searching and sorting.

## 9. Future Improvements
- Support for additional audio formats.
- Improved playlist backup and portability.
- More music library management options.
- Additional user interface customization.
