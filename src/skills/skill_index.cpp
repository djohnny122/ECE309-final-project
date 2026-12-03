// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    // TODO
    // Clue: use unique_tokens(text), not tokenize(text): a word that appears
    // twice in one document must post its doc_id only once.

    //Complete
    //get the unique tokens from the text
    auto tokens = unique_tokens(text);
    //iterate through tokens and add the doc_id to the postings list
    for (const auto& token : tokens) {
        postings_[token].push_back(doc_id);
    }
}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    // TODO
    // Clue: the map's keys are std::string, so find(word) with a
    // string_view does not compile in C++17: use find(std::string(word)).
    // Return the address of the vector inside the map (&it->second).

    //Complete
    //check if the word exists in the postings map
    auto it = postings_.find(std::string(word));
    if (it != postings_.end()) {
        return &(it->second);
    }
    return nullptr;
}

std::size_t SkillIndex::word_count() const noexcept {
    // TODO

    //Complete
    //number of distinct words indexed is the size of the postings map
    return postings_.size();
}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    // TODO: score documents using only the posting lists of the query's
    // words, then rank with top_k().
    // Clues:
    //  * Count with  std::unordered_map<std::size_t, std::size_t> score;
    //    walking the posting list of each word of unique_tokens(query)
    //    (a repeated query word counts once).
    //  * Put (score, doc_id) pairs in a vector and call top_k with a
    //    comparator meaning "a is WORSE than b": lower score is worse; with
    //    equal scores the LARGER doc_id is worse.
    //  * Don't copy the lambda in skill_index_linear.cpp: that one is a
    //    std::sort order ("a comes first"), the opposite direction.

    //Complete
    //create a score map
    std::unordered_map<std::size_t, std::size_t> score;
    //get the unique tokens from the query
    auto tokens = unique_tokens(query);
    //iterate through the tokens and update the score map
    for (const auto& token : tokens) {
        auto it = postings_.find(token);
        if (it != postings_.end()) {
            for (const auto& doc_id : it->second) {
                score[doc_id]++;
            }
        }
    }
    //create a vector of pairs to hold the score and doc_id and convert the score map
    std::vector<std::pair<std::size_t, std::size_t>> scored_docs;
    for (const auto& pair : score) {
        scored_docs.push_back({pair.second, pair.first});
    }
    //rank the scored_docs using top_k
    auto ranked_docs = top_k(scored_docs, k, [](const auto& a, const auto& b) {
        //return true if a is worse than b, first by score (lower=worse), then by doc_id (larger=worse)
        return a.first < b.first || (a.first == b.first && a.second > b.second);
    });
    //extract the doc_ids from ranked docs
    std::vector<std::size_t> result;
    for (const auto& pair : ranked_docs) {
        result.push_back(pair.second);
    }
    return result;
}
