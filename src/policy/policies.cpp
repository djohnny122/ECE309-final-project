// src/policy/policies.cpp — YOU IMPLEMENT. Spec §5.2.

#include "policy/policies.h"

#include <utility>

AllowlistPolicy::AllowlistPolicy(const std::vector<std::string>& programs) {
    // TODO: copy the names into programs_ (an std::unordered_set).
    // Clue: sets use insert(x), not push_back(x). One-liner: in the member
    // initializer list,  programs_(programs.begin(), programs.end()).

    //Complete
    //create an unordered_set of programs
    programs_ = std::unordered_set<std::string>(programs.begin(), programs.end());    
}

Decision AllowlistPolicy::evaluate(const CommandRequest& req) {
    // TODO
    // Clue: test membership with  programs_.count(x) > 0  or
    // programs_.find(x) != programs_.end().  (contains() is C++20; this
    // project is C++17.)  Build results with Decision::allow(reason, name())
    // and Decision::deny(reason, name()). Any non-empty reason is fine;
    // naming the program ("'rm' is not on the allowlist") helps the user.

    //Complete
    //check if req.program is in the allowlist
    if (programs_.count(req.program) > 0) {
        return Decision::allow("'" + req.program + "' is on the allowlist", name());
    } else {
        return Decision::deny("'" + req.program + "' is not on the allowlist", name());
    }
}

ArgumentPatternPolicy::ArgumentPatternPolicy(std::vector<std::string> patterns)
    : patterns_(std::move(patterns)) {}

Decision ArgumentPatternPolicy::evaluate(const CommandRequest& req) {
    // TODO: search req.command_line() for each pattern.
    // Clue: std::string::find returns std::string::npos when it finds
    // nothing, NOT 0 or false. "if (line.find(p))" is true for almost
    // everything. Compare with npos.
    // Clue: skip empty patterns: every string "contains" the empty string.

    //Complete
    //get the full command line
    std::string command_line = req.command_line();
    //check each pattern
    for (const auto& pattern : patterns_) {
        //skip empty patterns
        if (pattern.empty()) {
            continue;
        }
        //check if the pattern is in the command line
        if (command_line.find(pattern) != std::string::npos) {
            return Decision::deny("'" + pattern + "' is in the command line", name());
        }
    }
    return Decision::allow("'" + command_line + "' does not contain any restricted patterns", name());
}

ConfirmPolicy::ConfirmPolicy(const std::vector<std::string>& programs) {
    // TODO

    //Complete
    //create an unordered_set of programs
    programs_ = std::unordered_set<std::string>(programs.begin(), programs.end());
}

Decision ConfirmPolicy::evaluate(const CommandRequest& req) {
    // TODO: Decision::ask(...) for listed programs, Decision::allow(...) otherwise.

    //Complete
    //check if req.program is in the list
    if (programs_.count(req.program) > 0) {
        return Decision::ask("'" + req.program + "' requires confirmation", name());
    } else {
        return Decision::allow("'" + req.program + "' does not require confirmation", name());
    }
}

RateLimitPolicy::RateLimitPolicy(std::size_t max_commands, double window_seconds, const Clock& clock)
    : max_(max_commands), window_(window_seconds), clock_(clock) {}

Decision RateLimitPolicy::evaluate(const CommandRequest& req) {
    // TODO: drop timestamps that left the window, then decide.
    // Clues, in order:
    //  1. now = clock_.now_seconds().
    //  2. While the queue is NOT empty and its front timestamp has left the
    //     window, pop it. A timestamp s is still INSIDE when now - s < window_,
    //     so it has left when now - s >= window_ (exactly window_ seconds old
    //     counts as gone). Calling front() on an empty queue is undefined
    //     behavior (UBSan says "misaligned address"): check empty() first.
    //  3. If the queue already holds max_ timestamps: Deny, and do NOT push.
    //  4. Otherwise push(now) and Allow. Only allowed requests are recorded.

    //Complete
    //get the current time
    double now = clock_.now_seconds();
    //remove timestamps that have left the window
    while (!times_.empty() && now - times_.front() >= window_) {
        times_.pop();
    }
    //check if the queue already holds max_ timestamps
    if (times_.size() >= max_) {
        return Decision::deny("rate limit exceeded", name());
    }
    //otherwise push(now) and allow
    times_.push(now);
    return Decision::allow("request allowed", name());
}

std::size_t RateLimitPolicy::tracked() const noexcept { return times_.size(); }
