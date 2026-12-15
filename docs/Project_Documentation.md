# Project Title

**Grove | DSA Study Browser**

## Overview

Students often have a few minutes to revise and only a rough idea of a topic name.  
Grove searches a local collection of 100 practice cards and helps students recover from spelling errors.  
After a student checks an answer, Grove uses the card's tags to recommend the next exercise.  
The recommendations use content similarity and work offline without a trained model.

## Tech Stack

- Language and tools — C++17, CMake, SFML 2.x and CSV input.
- Handwritten structures — doubly linked list, hash table, title BST, AVL time index, max-heap, min-heap and fixed arrays for storage.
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

See the [topic map](topic-map.png) for Binary search and the [ranking heap](ranking-heap.png) before extraction.


## Performance Notes

The hash table uses 257 buckets and linked collision chains. For bounded words, a lookup takes expected constant time under good distribution and linear time if every word shares a bucket. Loading checks previous IDs one by one, so this step takes O(n²) time for n cards. Each unique word has room for 200 card positions.

For q query words, p matching positions and m results, a normal search takes expected O(q² + p + n + m log(m + 1)) time. Repeated words are checked by a loop. Grove scans n hit counts before ranking. Each unfamiliar word requires a vocabulary scan and a dynamic programming comparison per candidate. The edit table reserves 64 × 64 integers. A min-heap ranks candidates within two edits.

The title search visits O(h + k) nodes for tree height h and k returned cards. The time filter visits O(log n + k) nodes. Recursion uses a stack proportional to tree height. For t tags per card, recommendations take O(n t² + r log(r + 1)) time for r positive matches. The heap holds r entries before extracting up to four.

## Verification

The engine passed 382 checks, including all 100 titles and invalid input. Eight GUI scenarios exercised the SFML input and click handlers. F5 shows the array, captured heaps, hash chains, history and both trees. The history display shows up to 1,024 entries. Closing the application clears the session.

## Limits

The supplied file contains 100 cards. The fixed upper bounds are 200 cards and 1,024 unique indexed words. Use ASCII, one record per line, up to 24 tags per card and at most 63 characters per word. Titles allow 127 characters, categories 47, questions and answers 111 each. The application reads the CSV without writing to it.

## Where to look in the code

| Question | File and function |
| --- | --- |
| How does a CSV row become a card? | [Item.cpp](../modules/engine/Item.cpp) · parseItem |
| How does the search avoid counting a term twice? | [SearchEngine.cpp](../modules/engine/SearchEngine.cpp) · smart |
| Why does a smaller ID win a tie? | [Heaps.h](../modules/ds/Heaps.h) · ahead |
| How are the tree links drawn? | [Maps.cpp](../modules/engine/Maps.cpp) · copyBranch |
| Where does a click start a search? | [AppGUI.cpp](../modules/ui/AppGUI.cpp) · click |
