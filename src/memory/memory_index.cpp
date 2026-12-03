// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

MemoryIndex::~MemoryIndex() {
    // TODO: free every node (post-order: both children before the node).
    
    //Complete
    destroy(root_);
}

bool MemoryIndex::insert(MemoryRecord rec) {
    // TODO: walk down from root_ (smaller ids left, larger right). Equal id:
    // return false and change nothing. Otherwise attach a new Node where the
    // walk fell off the tree, ++count_, return true.
    // Clue: memory ids arrive as 1, 2, 3, ..., so the tree is one long right
    // spine. A loop handles 5,000 nodes easily; so does recursion.

    //Complete
    //check if root_ is nullptr
    if (root_ == nullptr) {
        //create a new node and set it as root_
        root_ = new Node{rec, nullptr, nullptr};
        count_++;
        return true;
    }
    //walk down from root_
    Node* curr = root_;
    while (true) {
        if (rec.id == curr->rec.id) {
            //do nothing and return false
            return false;
        }
        if (rec.id < curr->rec.id) {
            if (curr->left == nullptr) {
                //create a new node and attach it to the left
                curr->left = new Node{rec, nullptr, nullptr};
                count_++;
                return true;
            }
            curr = curr->left;
        }
        else {
            if (curr->right == nullptr) {
                //create a new node and attach it to the right
                curr->right = new Node{rec, nullptr, nullptr};
                count_++;
                return true;
            }
            curr = curr->right;
        }
    }
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    // TODO

    //Complete
    //set current node to root_
    const Node* curr = root_;
    //loop through the tree until curr is nullptr
    while (curr != nullptr) {
        if (id == curr->rec.id) {
            return &(curr->rec);
        }
        if (id < curr->rec.id) {
            curr = curr->left;
        }
        else {
            curr = curr->right;
        }
    }
    //no node with the given id was found
    return nullptr;
}

bool MemoryIndex::remove(std::uint64_t id) {
    // TODO: leaf, one child, two children (use the in-order successor or
    // predecessor). Spec Appendix C draws all three.
    // Clue: the successor (leftmost node of the right subtree) has no left
    // child but MAY have a right child: that child takes its place.
    // Clue: --count_ exactly once per successful remove. Counting inside
    // the helper AND here double-counts the two-children case.
    // Clue: when the removed node is the root, root_ itself must change.

    //Complete
    //set removed to false
    bool removed = false;
    //call remove_node on whole tree and update root_
    root_ = remove_node(root_, id, &removed);
    //if removed is true, decrement count_
    if (removed) {
        count_--;
        return true;
    }
    return false;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height() const {
    // TODO: empty tree = 0, one node = 1, otherwise 1 + the taller child.
    
    //Complete
    return height_of(root_);
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    // TODO: left subtree, then fn(node->rec), then right subtree.
    
    //Complete
    in_order(root_, fn);
}

void MemoryIndex::clear() {
    // TODO
    // Clue: after freeing the nodes, set root_ = nullptr and count_ = 0, or
    // the destructor frees them a second time.

    //Complete
    destroy(root_);
    root_ = nullptr;
    count_ = 0;
}

//helper function definitions
//post-order delete
void MemoryIndex::destroy(Node* n) {
    //check if n is nullptr
    if (n == nullptr) {
        return;
    }
    //recursively call destroy on left and right children
    destroy(n->left);
    destroy(n->right);
    //delete the current node
    delete n;
}

//height of subtree rooted at n
std::size_t MemoryIndex::height_of(const Node* n) {
    //check if n is nullptr
    if (n == nullptr) {
        return 0;
    }
    //recursively call height_of on left and right children
    std::size_t left_height = height_of(n->left);
    std::size_t right_height = height_of(n->right);
    //return the maximum height of the two children plus 1 for the current node
    return 1 + std::max(left_height, right_height);
}

//in-order traversal of subtree rooted at n and call fn on each node's record
void MemoryIndex::in_order(const Node* n, const std::function<void(const MemoryRecord&)>& fn) {
    //check if n is nullptr
    if (n == nullptr) {
        return;
    }
    //recursively call in_order on left child
    in_order(n->left, fn);
    //call fn on the current node's record
    fn(n->rec);
    //recursively call in_order on right child
    in_order(n->right, fn);
}

//find and remove the id node from the subtree rooted at n, return the new root of this subtree
MemoryIndex::Node* MemoryIndex::remove_node(Node* n, std::uint64_t id, bool* removed) {
    //check if n is nullptr
    if (n == nullptr) {
        return nullptr;
    }
    //if id is less than n's id, recursively call remove_node on left child
    if (id < n->rec.id) {
        n->left = remove_node(n->left, id, removed);
        return n;
    }
    //if id is greater than n's id, recursively call remove_node on right child
    if (id > n->rec.id) {
        n->right = remove_node(n->right, id, removed);
        return n;
    }
    //past this point, n is the node to be removed; three cases
    //case 1: n has no children
    if (n->left == nullptr && n->right == nullptr) {
        delete n;
        *removed = true;
        return nullptr;
    }
    //case 2: n has one child
    if (n->left == nullptr && n->right != nullptr) {
        Node* temp = n->right;
        delete n;
        *removed = true;
        return temp;
    }
    if (n->left != nullptr && n->right == nullptr) {
        Node* temp = n->left;
        delete n;
        *removed = true;
        return temp;
    }
    //case 3: n has two children (find the in-order successor)
    Node* successor = n->right;
    while (successor->left != nullptr) {
        successor = successor->left;
    }
    //copy the successor's record to n
    n->rec = successor->rec;
    //recursively call remove_node on the right child to remove the successor from its original location
    n->right = remove_node(n->right, successor->rec.id, removed);
    return n;
}