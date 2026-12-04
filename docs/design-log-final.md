# Final Project Design Log
**Author:** <Johnathan Doran> · **P2 code used:** <my own | instructor reference> · **P3 code used:** <my own | instructor reference>
**Tools used:** <ChatGPT / operating the terminal for github commits and running code aginst tests, organizing workflow, and debugging implementions.>

<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). -->

My LRU cache uses an std::unordered_map with a doubly linked list to keep track of stored entires. The map allows a key to an entry to be located in a fixed amount of time. The head pointing to the most recently used entry, while the tail points to the least used entry.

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
<!-- Why is top_k O(n log k)? One measurement against a full sort. -->

The top_k function uses a min-heap containing at most k elements, specifically the k largest elements encountered so far. The smallest currently in the heap is always at the top. First, elements are inserted until the heap contains k elements. For each remaining element, the function compares it with the top of the heap. If the new element is larger, the smallest element is removed and replaced with the new one. Otherwise, the element is skipped. After processing all the elements, the heap is emptied into a vector and the vector is reversed so that the result is largest first.

This approach takes O(n log k) time because the heap never contains more than k elements. Inserting or removing an element therefore takes O(log k), and processing all n elements takes O(n log k) in the worst case. It also uses O(k) extra space. Sorting the entire collection would take O(n log n), which does more work when k is much smaller than n because it orders every element instead of keeping only the k largest.

## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? -->

## 4. Three colors in DFS
<!-- Why gray and black must be different. Give a small graph where a
     visited/not-visited DFS would report a cycle that is not there. -->
Grayy and black must be different because simply using "visited" and "not visited" in a DFS loses the disnction between a node that is still being processed, and a node that has already been compeletly processed.

## 5. Inverted index vs. linear scan
<!-- Your timing table at 100 / 1,000 / 5,000 documents, and what the trend
     shows. -->

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | | |
| 1,000 | | |
| 5,000 | | |

## 6. Threat model

The default policy chain defends against accidental or unauthorized execution of commands to an allowlist through external networks. These may include remote access attempts to sensitive information, malware delivery, or other external network-based threats. But it is not fullproof as python3 being on the allowlist doesn't make it safe. Python3's access can be exploited making any malicious acitivty involving it otherwise permitted by the defaullt policy chain.

## 7. What I would design differently

I noticed I code in several places, so if I were to redesign this I would implement more helper functions.