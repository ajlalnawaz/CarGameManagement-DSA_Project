# 2D Car Game Management System

A multi-user console application in C++ (Windows) built for the Data Structures & Algorithms
course. Players race on maze-shaped tracks, manage a garage and climb leaderboards; an admin
manages players, cars and tracks, runs tournaments and views reports.

## Build and run
Open `Project.cpp` in Visual Studio (all `.h` files in the same folder) and run.
Data files (`players.txt`, `cars.txt`, `tracks.txt`, `races.txt`, `admin.txt`) are created
automatically in the working folder.

## Logins
- **Admin:** *Admin Login*, default password `admin123` (can be changed in the Admin Panel)
- **Players:** *Create Account* on the welcome menu (each player starts with $1,000)

## Features
**Player:** race, garage and shop (buy, upgrade, repair, sell), car showroom, profile,
race history, track leaderboards, change password.
**Admin:** add/edit/delete/search/sort players, manage car catalogue and tracks, reports,
tournaments, undo the last delete, change admin password.

## Race rules
- Speed multiplies the final time by `12 / (6 + speed)`
- Fuel: 1 per move, a power-up gives +8
- Durability: each obstacle costs 15 HP, 0 HP = wrecked
- Obstacle +2 s, power-up -2 s
- Every track is a maze with a fixed seed, so times are comparable

## Data structures and algorithms
| Concept | Where |
|---|---|
| AVL tree | players / cars / tracks by ID (`AVLTree.h`); track ranking (`Tree.h`) |
| Hash map | username login, report counters (`HashMap.h`) |
| Singly linked list | race penalty events (`LinkedList.h`) |
| Doubly linked list | race history, newest to oldest (`DList.h`) |
| Circular linked list | car showroom (`LinkedList.h`) |
| Linked stack / queue | shortest-path route, BFS (`Stack.h`, `Queue.h`) |
| Array stack / queue | iterative DFS, recent-events log |
| Min-heap | tournament seeding (`Heap.h`) |
| Graph (BFS, recursive and iterative DFS) | tracks (`TrackGraph.h`) |
| Bubble / insertion / merge sort | player lists, leaderboards, reports (`Sorting.h`) |
| Linear and binary search | player search, "rank my time" |
| Recursion | merge sort, AVL, DFS, binary search |
| File handling | `Database.h` |
