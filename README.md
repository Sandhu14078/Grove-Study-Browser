# Grove | DSA Study Browser

An offline C++17 and SFML desktop app for finding practice questions and exploring the data structures behind each result.

I worked on Grove as part of a three-person data structures course project. I maintain this public edition under [@Sandhu14078](https://github.com/Sandhu14078).

![Related topics for Binary search, ranked by shared tags](docs/topic-map.png)

## Short Description

Grove helps students find a short practice question even when they remember only part of a topic name.  
It searches 100 cards across 10 categories, suggests corrections and recommends related exercises using shared tags.

## Features

- F1 Search finds ranked matches, offers spelling help and reveals answers on demand.
- F2 Library filters cards by a range of study times.
- F3 Topic map shows up to four related exercises for a selected card.
- F4 Engine lab shows the latest operation and search history.
- F5 Live maps shows the indexes, history links and heap snapshots.

## DSA Concepts Used

- A doubly linked list supports Back and Forward within a session.
- A hash table connects each keyword to its matching cards. Chains handle collisions.
- A binary search tree orders titles for prefix lookup.
- An AVL tree keeps study times balanced for range queries.
- A max-heap returns high scores first. A min-heap prioritizes short tasks and small spelling distances.
- Fixed arrays store records and intermediate results. The catalog limit is 200 cards and 1,024 distinct words. Keep individual words within 63 characters and queries within 159 characters.

## Installation / How to Run

1. Clone this repository or extract its ZIP. Open PowerShell in the directory containing CMakeLists.txt.
2. Install CMake 3.16 or later, a C++17 compiler and SFML 2.5 or 2.6 with graphics, window and system. Use matching compiler and SFML builds. The Windows example uses 64-bit MinGW GCC 13.1 and SFML 2.6.2. Put the MinGW bin folder and CMake on PATH.
3. Adjust SFML_DIR to the folder containing SFMLConfig.cmake. Then run these commands.

~~~powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DSFML_DIR="C:/SFML-2.6.2/lib/cmake/SFML"
cmake --build build --config Release
.\build\search_dsa.exe
~~~

CMake copies data and the SFML DLLs beside the executable. Keep the compiler runtime on PATH. The included DejaVu fonts provide a fallback when Segoe UI is unavailable.

## Input Format

Type the following query in Search and press Enter.

~~~text
binary search
~~~

The default input file is data/catalog.csv. Each row contains ID, Title, Category, Tags, Minutes, Question and Answer. Use unique positive IDs, positive minutes and pipe-separated tags. Quote fields containing commas.

## Output Format

Expected search results, summarized in display order.

~~~text
21 matches
1. Binary search    20 points    3 min
2. Lower bound      10 points
~~~

Select Binary search and explore related topics. Lower bound shares four of six distinct tags, giving a similarity of 67%.

![Max-heap of search scores before extraction](docs/ranking-heap.png)

## Code Highlights

In modules/engine/SearchEngine.cpp, each matched term earns five points. An exact title adds ten.

~~~cpp
result.priority = hits[i] * 5;
Query title = normalized(cards[i].title);
if (strcmp(clean.text, title.text) == 0) result.priority += 10;
ranking.push(result);
~~~

Jaccard similarity divides the number of shared tags by the number of distinct tags across both cards.

~~~cpp
int distinct = a.tagCount + b.tagCount - shared;
if (distinct == 0) return 0;
return 1.0 * shared / distinct;
~~~

## Source files

Start at src/main.cpp. The five headers in modules/ds implement the structures. In modules/engine, Item.cpp parses fields, SearchEngine.cpp loads and searches cards and Maps.cpp prepares the views. In modules/ui, AppGUI.cpp handles events and screens and UIWidgets.h draws controls.

## Try it yourself

1. Type **binary serch** in F1. The known word returns 11 matches. Accept the correction to see all 21.
2. Open **Binary search**, reveal the answer and follow **Explore related topics** to see the tag overlap.
3. In F2, set the time range to **3–4 minutes**. Both limits count, giving 56 cards.
4. In F5, choose **Max-heap** and run **binary search** to see the scores before extraction.

## Future Improvements

- Let students save history across sessions.
- Add synonyms for common abbreviations such as BST.
- Compare search times on larger collections.

[Project documentation](docs/Project_Documentation.md) · [DejaVu font license](data/assets/DejaVu-LICENSE.txt)
