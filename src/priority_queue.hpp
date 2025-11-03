#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
		T val;
		Node *l, *r;
		size_t dist; // null-path length for leftist heap
		Node(const T &v) : val(v), l(nullptr), r(nullptr), dist(0) {}
	};

	Node *root = nullptr;
	size_t cnt = 0;
	Compare comp;

	static inline size_t npl(Node *x) { return x ? x->dist : 0; }

	// merge two heaps, strong exception safety assuming Compare may throw
	Node *merge_nodes(Node *a, Node *b) {
		if (!a) return b;
		if (!b) return a;
		// Decide root by comparison; do not mutate before this comparison completes
		bool a_less_b;
		a_less_b = comp(a->val, b->val); // may throw
		if (a_less_b) {
			Node *tmp = a; a = b; b = tmp; // keep larger (max-heap) at 'a'
		}
		// Recurse before mutating current node to keep strong exception guarantee
		Node *merged_right = merge_nodes(a->r, b); // may throw; no mutation yet at this frame
		a->r = merged_right;
		if (npl(a->l) < npl(a->r)) { Node *tmp = a->l; a->l = a->r; a->r = tmp; }
		a->dist = npl(a->r) + 1;
		return a;
	}

	static void clear_nodes(Node *x) {
		if (!x) return;
		clear_nodes(x->l);
		clear_nodes(x->r);
		delete x;
	}

	Node *clone_nodes(Node *x) {
		if (!x) return nullptr;
		Node *p = new Node(x->val);
		try {
			p->l = clone_nodes(x->l);
			p->r = clone_nodes(x->r);
			p->dist = x->dist;
			return p;
		} catch (...) {
			clear_nodes(p);
			throw;
		}
	}

	void swap_with(priority_queue &other) {
		Node *tr = root; root = other.root; other.root = tr;
		size_t tc = cnt; cnt = other.cnt; other.cnt = tc;
		Compare tcmp = comp; comp = other.comp; other.comp = tcmp;
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() = default;

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), cnt(other.cnt), comp(other.comp) {
		try { root = clone_nodes(other.root); }
		catch (...) { cnt = 0; root = nullptr; throw; }
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() { clear_nodes(root); root = nullptr; cnt = 0; }

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		priority_queue tmp(other);
		swap_with(tmp);
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (cnt == 0 || root == nullptr) throw container_is_empty();
		return root->val;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		Node *nn = new Node(e);
		try {
			Node *newroot = merge_nodes(root, nn);
			root = newroot;
			++cnt;
		} catch (...) {
			delete nn; // rollback allocated node
			throw runtime_error();
		}
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (cnt == 0 || root == nullptr) throw container_is_empty();
		Node *old = root;
		Node *L = old->l, *R = old->r;
		try {
			Node *newroot = merge_nodes(L, R);
			root = newroot;
			--cnt;
			delete old;
		} catch (...) {
			// no state changed so far; keep structure and rethrow required runtime_error
			throw runtime_error();
		}
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const { return cnt; }

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const { return cnt == 0; }

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other || other.root == nullptr) return;
		try {
			Node *newroot = merge_nodes(root, other.root);
			root = newroot;
			cnt += other.cnt;
			other.root = nullptr; other.cnt = 0;
		} catch (...) {
			throw runtime_error();
		}
	}
};

}

#endif