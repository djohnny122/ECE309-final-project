// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"
#include <unordered_set>    // for BFS
#include <algorithm>

bool DepGraph::add_node(const std::string& name) {
    // TODO

    //Complete
    //check if node already exists
    if (requires_.find(name) != requires_.end()) {
        return false;
    }
    //otherwise, add node to requires_ and required_by_
    requires_[name] = {};
    //node may or may not already exist in required_by_
    if (required_by_.find(name) == required_by_.end()) {
    required_by_[name] = {};
    }
    return true;
}

bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    // TODO

    //Complete
    //check if from node exists
    if (requires_.find(from) == requires_.end()) {
        return false;
    }
    //check if to node already exists in the requirements of from node
    if (std::find(requires_[from].begin(), requires_[from].end(), to) != requires_[from].end()) {
        return false;
    }
    //otherwise, update requires_[from] and required_by_[to]
    requires_[from].push_back(to);
    required_by_[to].push_back(from);
    return true;
}

bool DepGraph::has_node(const std::string& name) const {
    // TODO

    //Complete
    //search for node in requires_
    if (requires_.find(name) != requires_.end()) {
        return true;
    }
    return false;
}

std::size_t DepGraph::node_count() const noexcept {
    // TODO

    //Complete
    //number of nodes
    return requires_.size();
}

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    // TODO: return the stored list; for an unknown name return a reference
    // to an empty vector that outlives the call (e.g. a function-local
    // static const).

    //Complete
    //check if node exists in requires_
    if (requires_.find(name) != requires_.end()) {
        return requires_.at(name);
    }
    static const std::vector<std::string> kNone;
    return kNone;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // TODO: DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).

    //Complete
    //check if root exists in requires_
    if (requires_.find(root) == requires_.end()) {
        *error = "unknown: " + root;
        return false;
    }
    //clear out and initialize the color map
    out->clear();
    std::unordered_map<std::string, int> color;
    for (const auto& pair : requires_) {
        color[pair.first] = 0; //white
    }
    std::vector<std::string> path;
    //call the dfs helper function
    if (!dfs(root, color, path, out, error)) {
        return false;
    }
    return true;
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // TODO: BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at a time.

    //Complete
    //create a vector to store the result
    std::vector<std::string> result;
    //create a visited set that already contains name
    std::unordered_set<std::string> visited = {name};
    //create a vector for the current level that contains name
    std::vector<std::string> curr_level = {name};
    //while there are nodes in the current level
    while (!curr_level.empty()) {
        //create a vector for the next level
        std::vector<std::string> next_level;
        //iterate through each node in the current level as well as its dependents
        for (const auto& node : curr_level) {
            for (const auto& dep : required_by_.at(node)) {
                //check if the dependent has not been visited
                if (visited.find(dep) == visited.end()) {
                    //mark it as visited and add it to the next level
                    visited.insert(dep);
                    next_level.push_back(dep);
                }
            }
        }
        //sort the next level alphabetically
        std::sort(next_level.begin(), next_level.end());
        //append the next level to the result
        result.insert(result.end(), next_level.begin(), next_level.end());
        //go to the next level
        curr_level = std::move(next_level);
    }
    return result;
}

// helper function definition
bool DepGraph::dfs(const std::string& node, std::unordered_map<std::string, int>& color,
                   std::vector<std::string>& path, std::vector<std::string>* out,
                   std::string* error) const {
    //mark the current node gray and add to path
    color[node] = 1;
    path.push_back(node);
    //iterate through the requirements of the current node
    for (const auto& req : requires_.at(node)) {
        //check if the requirement node exists
        if (requires_.find(req) == requires_.end()) {
            *error = "missing: " + req + " (required by " + node + ")";
            return false;
        }
        //check if the requirement node is gray (cycle)
        if (color[req] == 1) {
            *error = "cycle: ";
            //find the starting index of the requirement node in the path
            auto idx = std::find(path.begin(), path.end(), req);
            for (auto i = idx; i != path.end(); ++i) {
                *error += *i + " -> ";
            }
            //close the cycle and return false
            *error += req;
            return false;
        }
        //check if the quirement node is white (not visited)
        if (color[req] == 0) {
            if (!dfs(req, color, path, out, error)) {
                return false;
            }
        } //if the requirement node is black (already visited), do nothing
    }
    //mark the current node black, remove from path, and add to out
    color[node] = 2;
    path.pop_back();
    out->push_back(node);
    return true;
}
