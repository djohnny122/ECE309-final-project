# Final Project Design Log
**Author:** <Johnathan Doran> · **P2 code used:** <instructor reference> · **P3 code used:** <instructor reference>
**Tools used:** <ChatGPT / Used for operating the terminal (for github commits and running code aginst the tests) as well as learning how to implement timers for the tests and the necessary libraries. Primarily used for organizing and guiding my workflow, and debugging my implementions.>


## 1. LRU cache: why get and put are O(1)

My LRU cache uses an std::unordered_map with a doubly linked list to keep track of the usage stored entries. The map allows a key to an entry to be located in a fixed amount of time. The head pointing to the most recently used entry, while the tail points to the least used entry.

A get() hit on a middle node causes the following pointer changes to occur:
     1. node->prev->next = node->next
     2. node->next->prev = node->prev
     3. node->prev = nullptr
     4. node->next = head
     5. head->prev = node
     6. head = node

A put() that evicts causes the following pointer changes to occur:
     1. tail->prev->next = nullptr
     2. tail = tail->prev
        *old tail gets deleted
     3. node->prev = nullptr
     4. node->next = head
     5. head->prev = node
     6. head = node

Both operation maintain the expected O(1) because they use a hash map and a fixed number of pointer updates, neither needing to search through the linked list.

## 2. Heap and top_k

My top_k function uses a min-heap containing at most k elements, specifically the k largest elements encountered so far. The smallest currently in the heap is always at the top. First, elements are inserted until the heap contains k elements. For each remaining element, the function compares it with the top of the heap. If the new element is larger, the smallest element is removed and replaced with the new one. Otherwise, the element is skipped. After processing all the elements, the heap is emptied into a vector and the vector is reversed so that the result is largest first.

This approach takes O(n log k) time because the heap never contains more than k elements. Inserting or removing an element therefore takes O(log k), and processing all n elements takes O(n log k) in the worst case. It also uses O(k) extra space. Sorting the entire collection would take O(n log n), which does more work when k is much smaller than n because it orders every element instead of keeping only the k largest.

Measured on 100,000 random integers with k=10: top_k took 11. 3386ms and std::sort took 95.3933ms, much slower by comparison, around 8.4 times slower. The gap being expected to widen as n grows with k fixed.

## 3. BST height

Printed heights for ids 1...1000: sequential = 1000, shuffled = 25.

Sequential ids degenerate because every new id is larger every new id than everything already stored. Meaning insert() goes right at every node and the new node becomes the right child of the previous one, making the tree essentially a linked list. find() then has to traverse n nodes, so it is O(n) instead of O(log n). A self-balancing tree like and AVL would fix this issue since it would rotate after insert and remove to maintain it's best runtime.

## 4. Three colors in DFS

Grayy and black must be different because simply using "visited" and "not visited" in a DFS loses the disnction between a node that is still being processed, and a node that has already been compeletly processed.

For example a diamond shaped graph of a->b, a->c, b->d, c->d. The DFS does a, b, d, finishes d, and returns to a. When it later explores c, it sees edge c->d. A "visited/not visisted" DFS finds d already visited and reports a cycle when in truth it's not.

## 5. Inverted index vs. linear scan

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|                  |                   |
100 |       |  0.180334 ms     |    1.33404 ms     |
1000|       |  1.03298 ms      |   13.9807 ms      |
5000|       |  4.92636 ms      |   74.6078 ms      |

The linear scan grows higher in proportion to the number of documents(), because it re-tokenizes every document on every query. The index only reads the posting and so its cost follows the number of matching documents. The index is about 7.4 times faster at 100 documents, 13.5 times at 1000 documents, and 15.1 times at 5000. The gap can be assumed to widen further following this trend.

## 6. Threat model

The default policy chain defends against accidental or unauthorized execution of commands to an allowlist through external networks. These may include remote access attempts to sensitive information, malware delivery, or other external network-based threats. But it is not fullproof as python3 being on the allowlist doesn't make it safe. Python3's access can be exploited making any malicious acitivty involving it otherwise permitted by the defaullt policy chain.

## 7. What I would design differently

I noticed I code in several places, so if I were to redesign this I would implement more helper functions. I would also make MemoryIndex an AVL tree from the beginning since the ids arrive in increasing order. Finally, I'd go back implement my previous projects. I defaulted to instructor reference to be absolutely sure this section of the project was correct.