// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

//needed for benchmarks
#include <random>
#include <algorithm>
#include <chrono>
#include <iostream>

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================
// =========================================================================
// Heap — 2 Tests (9-10)
// =========================================================================

// Heap Test 1: calling top() and pop() on an empty heap should throw an
// exception
TEST(heap_empty_top_pop_throws) {
    //create an empty min heap of integers
    MinHeap<int> h;
    //check that calling top() and pop() on the empty heap throws an exception
    CHECK_THROWS(h.top(), std::out_of_range);
    CHECK_THROWS(h.pop(), std::out_of_range);
}

// Heap Test 2: tests k=0, k>n, compares random data against a full sort and
// prints for 100,000 numbers
TEST(heap_top_k_random_timing) {
    //k == 0 should give empty
    CHECK(top_k(std::vector<int>{3, 2, 1}, 0).empty());
    CHECK(top_k(std::vector<int>{}, 5).empty());
    //k > n should give everything with the largest first
    CHECK_EQ(top_k(std::vector<int>{1, 3, 2}, 5), (std::vector<int>{3, 2, 1}));
    
    //100,000 "random" numbers (random in order fixed in generation)
    std::mt19937 rng(309);
    std::uniform_int_distribution<int> dist(0, 1000000);
    //assemble the rng vector
    std::vector<int> numbers;
    for (int i = 0; i < 100000; i++){
        numbers.push_back(dist(rng));
    }
    //make a copy and sort it to get the expected result
    std::vector<int> expected = numbers;
    std::sort(expected.begin(), expected.end(), std::greater<int>());

    //get the 10 largest numbers using top_k
    std::vector<int> top = top_k(numbers, 10);
    expected.resize(10);
    //vectors should match
    CHECK_EQ(top, expected);

    //time how long top_k takes to find the 10 largest numbers
    auto start = std::chrono::steady_clock::now();
    top_k(numbers, 10);
    auto end = std::chrono::steady_clock::now();
    double top_k_time = std::chrono::duration<double, std::milli>(end - start).count();
    //time how long std::sort takes to sort all 100,000 numbers
    std::vector<int> sorted = numbers;
    start = std::chrono::steady_clock::now();
    std::sort(sorted.begin(), sorted.end(), std::greater<int>());
    end = std::chrono::steady_clock::now();
    double sort_time = std::chrono::duration<double, std::milli>(end - start).count();
    
    //display the timing results
    std::cout << "\nHeap timing comparison:\n";
    std::cout << "top_k (k=10): " << top_k_time << " ms\n";
    std::cout << "std::sort:    " << sort_time << " ms\n";
}

// =========================================================================
// LRU — 2 Tests (11-12)
// =========================================================================

// LRU Test 1: Verfies updating existing keys, capacity 0, capacity 1, and
// hit/miss/eviction statistics.
TEST(lru_update_capacity_stats) {
    //create a cache
    LruCache<std::string, int> cache(2);

    cache.put("one", 1);
    cache.put("two", 2);
    //update should not cause eviction
    cache.put("one", 10);
    REQUIRE(cache.get("one") != nullptr);
    CHECK_EQ(*cache.get("one"), 10);
    CHECK_EQ(cache.size(), std::size_t{2});
    CHECK_EQ(cache.stats().evictions, std::size_t{0});
    
    //caapcity 0 should never store anything
    LruCache<std::string, int> zero(0);
    zero.put("blobfish", 5);
    CHECK(!zero.contains("blobfish"));
    CHECK(zero.get("blobfish") == nullptr);
    CHECK_EQ(zero.size(), std::size_t{0});

    //capacity 1 must evict its old entry
    LruCache<std::string, int> one(1);
    one.put("hello", 1);
    one.put("goodbye", 2);

    CHECK(!one.contains("hello"));
    CHECK(one.contains("goodbye"));
    CHECK_EQ(one.size(), std::size_t{1});
    CHECK_EQ(one.stats().evictions, std::size_t{1});

    //verify hit, miss, and eviction statistics.
    one.get("goodbye");
    one.get("missing");
    CHECK_EQ(one.stats().hits, std::size_t{1});
    CHECK_EQ(one.stats().misses, std::size_t{1});
    CHECK_EQ(one.stats().evictions, std::size_t{1});
}

// LRU Test 2: Verfies erasing the head, middle, and tail, checking
// keys_mru_to_lru() and stats after each operation.
TEST(lru_erase_head_middle_tail) {
    //create cache
    LruCache<std::string, int> c(5);
    c.put("a", 1);
    c.put("b", 2);
    c.put("c", 3);
    c.put("d", 4);
    //initail order should be d, c, b, a
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"d", "c", "b", "a"}));
    //erase the head
    CHECK(c.erase("d"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "b", "a"}));
    //erase a middle node
    CHECK(c.erase("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    //erase the tail
    CHECK(c.erase("a"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c"}));
    //erasing a key that doesn't exist should fail
    CHECK(!c.erase("missing"));
    CHECK_EQ(c.size(), std::size_t{1});
    CHECK_EQ(c.stats().evictions, std::size_t{0});
}


// =========================================================================
// BST — 2 Tests (13-14)
// =========================================================================

// BST Test 1: Verifies removing a leaf, a node with one child, and the
// root. Also checks duplicate insertion rejection.
TEST(bst_remove_leaf_one_child_root) {
    MemoryIndex t;

    //build a tree with a leaf, a one-child node, and a root.
    REQUIRE(t.insert({50, "root"}));
    REQUIRE(t.insert({30, "left"}));
    REQUIRE(t.insert({70, "right"}));
    REQUIRE(t.insert({20, "leaf"}));
    REQUIRE(t.insert({60, "one child"}));
    REQUIRE(t.insert({65, "child"}));

    //a duplicate insertion should be rejected.
    CHECK(!t.insert({50, "duplicate"}));
    CHECK_EQ(t.size(), std::size_t{6});

    //remove a leaf.
    CHECK(t.remove(20));
    CHECK(t.find(20) == nullptr);

    //remove a node with one child.
    CHECK(t.remove(60));
    CHECK(t.find(60) == nullptr);
    REQUIRE(t.find(65) != nullptr);

    //remove the root, which has two children.
    CHECK(t.remove(50));
    CHECK(t.find(50) == nullptr);

    //verify remaining IDs are sorted.
    std::vector<std::uint64_t> ids;
    t.for_each_in_order(
        [&](const MemoryRecord& r) { ids.push_back(r.id); });

    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 65, 70}));
    CHECK_EQ(t.size(), std::size_t{3});

    //removing a nonexistent ID should fail.
    CHECK(!t.remove(100));
}

// BST Test 2: Verifies in-order sorting, a manually contrcuted tree's
// height, and printed heights for for sequential versus shiffed insertions
// of IDs 1-1000.
TEST(bst_order_height_measurements) {
    //test a manually constructed balanced tree.
    MemoryIndex balanced;
    for (std::uint64_t id : {4, 2, 6, 1, 3, 5, 7}) {
        REQUIRE(balanced.insert({id, "record"}));
    }
    CHECK_EQ(balanced.height(), std::size_t{3});
    std::vector<std::uint64_t> ids;
    balanced.for_each_in_order(
        [&](const MemoryRecord& r) { ids.push_back(r.id); });

    CHECK_EQ(ids, (std::vector<std::uint64_t>{1, 2, 3, 4, 5, 6, 7}));
    //insert IDs 1 through 1000 sequentially.
    MemoryIndex sequential;
    for (std::uint64_t id = 1; id <= 1000; ++id) {
        REQUIRE(sequential.insert({id, "record"}));
    }
    //insert the same IDs in shuffled order.
    std::vector<std::uint64_t> shuffled_ids;
    for (std::uint64_t id = 1; id <= 1000; ++id) {
        shuffled_ids.push_back(id);
    }
    std::mt19937 rng(309);
    std::shuffle(shuffled_ids.begin(), shuffled_ids.end(), rng);
    MemoryIndex shuffled;
    for (std::uint64_t id : shuffled_ids) {
        REQUIRE(shuffled.insert({id, "record"}));
    }
    std::cout << "\nBST height measurements:\n";
    std::cout << "Sequential insertion: " << sequential.height() << '\n';
    std::cout << "Shuffled insertion:   " << shuffled.height() << '\n';
    CHECK_EQ(sequential.height(), std::size_t{1000});
    CHECK(shuffled.height() < sequential.height());
}


// =========================================================================
// Context — 1 Test (15)
// =========================================================================

// Context Test 1: Verifies system messages, pinned messages, recent
// messages, tool-first dropping, oldest-first tie-breaking, and over_budget
TEST(ctx_protection_priority_budget){

}


// =========================================================================
// Policy — 2 Tests (16-17)
// =========================================================================

// Policy Test 1: Verifies Allowlist, ArgumentPattern, Confirm, and
// RateLimit behavior.
TEST(pol_individual_policy_cases){

}

// Policy Test 2: Verifies a chain containing another chain, including 
// propogation of the orignal leaf policy's decision.
TEST(pol_nested_chain){
    
}


// =========================================================================
// Graph — 2 Tests (18-19)
// =========================================================================

// Graph Test 1: Verifies chain ordering, self-loop, three-node cycle, and
// missing requirement with exact error messages.
TEST(graph_chain_cycles_and_missing){

}

// Graph Test 2: Verifies BFS distance ordering, alphabetical ordering
// witihin the same distance, and cycle handling.
TEST(graph_dependents_bfs_order) {
    //create a graph
    DepGraph g;
    for (const char* name : {"a", "b", "c", "d", "e", "f"}) {
        g.add_node(name);
    }
    //a and b require x 
    //c requires a 
    //d requires b
    //e and f require c
    g.add_edge("a", "x");
    g.add_edge("b", "x");
    g.add_edge("c", "a");
    g.add_edge("d", "b");
    g.add_edge("e", "c");
    g.add_edge("f", "c");

    CHECK_EQ(g.dependents("x"), (std::vector<std::string>{"a", "b", "c", "d", "e", "f"}));

    //add a cycle to make sure BFS does not repeat nodes
    g.add_edge("a", "e");
    CHECK_EQ(g.dependents("x"), (std::vector<std::string>{"a", "b", "c", "d", "e", "f"}));

    //a node with no dependents should return an empty vector
    CHECK(g.dependents("f").empty());
}


// =========================================================================
// Index — 1 Test (20)
// =========================================================================

// Index Test 1: Verifies posting-list uniqueness, multiple documents, and 
// average search times versus linear_search() at 100, 1000, and 5000 
// documents
TEST(index_postings_and_timing) {
    //first, verify posting-list uniqueness.
    SkillIndex unique;
    unique.add(0, "alpha alpha beta");
    unique.add(1, "alpha gamma");
    unique.add(2, "beta beta gamma");
    REQUIRE(unique.postings("alpha") != nullptr);
    CHECK_EQ(*unique.postings("alpha"), (std::vector<std::size_t>{0, 1}));
    
    REQUIRE(unique.postings("beta") != nullptr);
    CHECK_EQ(*unique.postings("beta"), (std::vector<std::size_t>{0, 2}));
    
    REQUIRE(unique.postings("gamma") != nullptr);
    CHECK_EQ(*unique.postings("gamma"), (std::vector<std::size_t>{1, 2}));
    
    CHECK(unique.postings("missing") == nullptr);
    CHECK_EQ(unique.search("alpha beta", 10),(std::vector<std::size_t>{0, 1, 2}));
    //generate documents for the timing comparison.
    const std::vector<std::size_t> sizes{100, 1000, 5000};
    const std::string query = "alpha beta gamma";
    const int repetitions = 50;
    std::cout << "\nSkillIndex timing (average milliseconds/query):\n";
    std::cout << "Documents | Indexed search | Linear search\n";
    for (std::size_t count : sizes) {
        std::vector<std::string> docs;
        SkillIndex index;
        for (std::size_t i = 0; i < count; ++i) {
            std::string doc = "document " + std::to_string(i);
            if (i % 2 == 0) doc += " alpha";
            if (i % 3 == 0) doc += " beta";
            if (i % 5 == 0) doc += " gamma";
            docs.push_back(doc);
            index.add(i, doc);
        }
        //confirm both implementations return the same results.
        CHECK_EQ(index.search(query, 10),
                 linear_search(docs, query, 10));
        //time indexed search.
        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < repetitions; ++i) {
            index.search(query, 10);
        }
        auto finish = std::chrono::steady_clock::now();
        double indexed_ms =
            std::chrono::duration<double, std::milli>(
                finish - start).count() / repetitions;
        //time linear search.
        start = std::chrono::steady_clock::now();
        for (int i = 0; i < repetitions; ++i) {
            linear_search(docs, query, 10);
        }
        finish = std::chrono::steady_clock::now();
        double linear_ms =
            std::chrono::duration<double, std::milli>(
                finish - start).count() / repetitions;
        std::cout << count << " | "
                  << indexed_ms << " ms | "
                  << linear_ms << " ms\n";
    }
}

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
