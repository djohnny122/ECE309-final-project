// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    // TODO: total the tokens; if they fit, keep everything. Otherwise push
    // every unprotected item onto a MinHeap keyed on (drop_rank(role), index)
    // and pop/drop until the total fits or the heap is empty.
    //
    // Clues:
    //  * Heap entries:  MinHeap<std::pair<int, std::size_t>> heap;
    //    std::pair compares .first, then .second, which is exactly
    //    "lowest rank first, then oldest first".
    //  * "The last keep_recent items" start at index items.size() - keep_recent,
    //    but these are unsigned: if keep_recent > items.size() that
    //    subtraction wraps around to a huge number. Handle that case first.
    //  * A vector<bool> keep(items.size(), true) makes the final pass easy:
    //    collect the indices still marked true, in ascending order.
    //  * total_tokens is the sum of the KEPT items; over_budget is
    //    total_tokens > budget.
    (void)items;//remove these
    (void)budget;
    (void)keep_recent;

    //
    //create an empty ContextPlan object
    ContextPlan plan;
    //total the tokens
    std::size_t total_tokens = 0;
    for (const auto& item : items) {
        total_tokens += item.tokens;
    }
    //if they fit, keep everything
    if (total_tokens <= budget) {
        plan.total_tokens = total_tokens;
        plan.over_budget = false;
        for (std::size_t i = 0; i < items.size(); ++i) {
            plan.keep.push_back(i);
        }
        return plan;
    }
    //otherwise push every unproctected item onto a MinHeap keyed on (drop_rank(role), index)
    //initialize keep_recent_start
    std::size_t keep_recent_start = 0;
    if (keep_recent < items.size()) {
        keep_recent_start = items.size() - keep_recent;
    }
    //create heap
    MinHeap<std::pair<int, std::size_t>> heap;
    std::vector<bool> keep(items.size(), true);
    //determine if an item is protected
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        if (item.role == Role::System || item.pinned || i >= keep_recent_start) {
            continue; //protected item
        }
        //push unprotected items onto the heap
        heap.push(std::make_pair(drop_rank(item.role), i));
    }
    //pop/drop items until the total fits or the heap is empty
    while (total_tokens > budget && !heap.empty()) {
        auto entry = heap.top();
        heap.pop();
        std::size_t index = entry.second;
        keep[index] = false; //mark item as dropped
        total_tokens -= items[index].tokens;
    }
    //collect the indices still marked true, in ascending order
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (keep[i]) {
            plan.keep.push_back(i);
        }
    }
    plan.total_tokens = total_tokens;
    plan.over_budget = total_tokens > budget;
    return plan;
}
