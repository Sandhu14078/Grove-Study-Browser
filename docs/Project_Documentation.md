# Project Title

**Grove | DSA Study Browser**

## Overview

Students often have a few minutes to revise and only a rough idea of a topic name.  
Grove searches a local collection of 100 practice cards and helps students recover from spelling errors.  
After a student checks an answer, Grove uses the card's tags to recommend the next exercise.  
The recommendations use content similarity and work offline without a trained model.

## Tech Stack

- Language and tools — C++17, CMake, SFML 2.x and CSV input.
- Handwritten structures — doubly linked list, hash table, title BST, AVL time index, max-heap, min-heap and supporting dynamic array.
- Source layout — src/main.cpp starts the application. The modules directory contains ds, engine and ui. The data directory holds the catalog and fonts.

## Key Features

- Search titles, categories and tags, then reveal a practice answer.
- Try a suggested spelling or filter by available study time.
- Explore related topics and inspect the structures used to produce results.

## DSA Concepts Applied

| Student action | How Grove handles it |
| --- | --- |
| Type a prefix | The title BST locates titles beginning with the prefix. |
| Submit a query | A chained hash table retrieves matching card lists. A max-heap ranks cards by term matches and an exact-title bonus. |
| Misspell a word | Levenshtein distance counts edits. A min-heap prioritizes close corrections. |
| Choose a time range | The AVL tree skips branches outside the inclusive range. |
| Select a card | Jaccard similarity ranks other cards by shared tags. The max-heap returns up to four positive matches. |
| Go back or forward | The history cursor follows a link in a doubly linked list. |

## How It Works (Flow Summary)

1. **Input** — Grove reads data/catalog.csv at startup. Enter binary search in the search box.
2. **Processing** — Grove normalizes the words and looks up each distinct term. The matching title receives 5 + 5 + 10 points.
3. **Output** — The highest score appears first. Select the card to check the answer or compare related exercises.

## Sample Output

~~~text
Search       binary search
Matches      21
Top result   Binary search (20 points, 3 minutes)
Related      Lower bound (4 shared tags out of 6, 67% similarity)
~~~

Try the [topic map](topic-map.png) after selecting Binary search. Open F5 to inspect the [ranking heap](ranking-heap.png) before extraction.

## Performance Notes

- A hash lookup takes expected O(1) time before visiting the matching list. Ranking m candidates takes O(m log m) time in the worst case.
- An AVL range query takes O(log n + k) for n cards and k results. A prefix lookup takes O(h + k) for title tree height h.
- In the sorted-key test, 100 inserts produced a title tree of height 100 and an AVL tree of height 7.
- History navigation takes O(1) per step. The catalog stays on disk. Search history lasts for the current session.
