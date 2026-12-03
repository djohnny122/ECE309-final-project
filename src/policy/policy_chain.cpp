// src/policy/policy_chain.cpp — YOU IMPLEMENT. Spec §5.3.

#include "policy/policy_chain.h"

#include <utility>

bool PolicyChain::add(std::unique_ptr<Policy> child) {
    // TODO
    // Clue: a unique_ptr cannot be copied. Check for nullptr first, then
    // children_.push_back(std::move(child)). Plain push_back(child) gives a
    // long error mentioning "use of deleted function unique_ptr(const unique_ptr&)".
    (void)child;

    //Complete
    //check if child is nullptr
    if (child == nullptr) {
        return false;
    }
    //otherwsie add child to children_ vector
    children_.push_back(std::move(child));
    return true;

}

std::size_t PolicyChain::size() const noexcept { return children_.size(); }

Decision PolicyChain::evaluate(const CommandRequest& req) {
    // TODO
    // Clues:
    //  * Handle the empty chain before the loop (Deny, policy "chain").
    //  * Loop with  for (const auto& child : children_)  (the & matters:
    //    unique_ptr can't be copied) and call child->evaluate(req).
    //  * Don't keep a "most restrictive so far" maximum: that returns the
    //    LAST Ask. Instead: return a Deny the moment you see one; remember
    //    only the FIRST Ask; after the loop return that Ask if there was one.
    //  * The enum is nested: write Decision::Kind::Deny, not Deny or
    //    Decision::Deny.

    //Complete
    //check if the chain is empty
    if (children_.empty()) {
        return Decision::deny("chain is empty", name());
    }
    //initialize a variable to keep track of the first Ask decision
    Decision first_ask_decision;
    bool found_ask = false;
    //loop through the children
    for (const auto& child : children_) {
        //evaluate the child and store the decision
        Decision decision = child->evaluate(req);
        if (decision.kind == Decision::Kind::Deny) {
            //return the Deny decision immediately
            return decision;
        } else if (decision.kind == Decision::Kind::Ask && !found_ask) {
            //store only the first Ask decision
            first_ask_decision = decision;
            found_ask = true;
        } //if the decision is Allow, do nothing and continue to the next child
    }
    //check if an Ask decesion was saved
    if (found_ask) {
        return first_ask_decision;
    }
    //otherwise return an Allow
    return Decision::allow("no ask or deny decisions found", name());
}
