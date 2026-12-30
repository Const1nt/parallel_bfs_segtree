#pragma once

#include <algorithm>
#include <type_traits>
#include <utility>
#include <vector>

#include <parlay/primitives.h>

namespace tree {

using namespace std;

constexpr int EVENTS_PER_TASK = 1 << 10;

enum Update { SET, ADD };

template<typename T>
class segtree {
public:
    struct Op {
        int l, r;
        T x;
    };

    struct Node {
        T val = 0, add = 0;

        Node operator+(const Node &other) const {
            return {.val = val + other.val};
        }
    };

    explicit segtree(const vector<T> &a) : n(a.size()), tree(2 * n - 1) {
        _build(0, 0, n, a);
    }

    const Node &get_node(int v) const { return tree[v]; }
    T get(int l, int r) const { return _get(l, r, 0, 0, n); }
    void upd(int i, T x) { _upd({i, i + 1, x}, SET, 0, 0, n); }
    void upd(int l, int r, T x) { _upd({l, r, x}, ADD, 0, 0, n); }

    vector<T> get(const vector<Op> &ops) const {
        vector<T> ans(ops.size());
        parlay::parallel_for(0, ops.size(), [&](std::size_t i) {
            ans[i] = get(ops[i].l, ops[i].r);
        });
        return ans;
    }

    void upd(const vector<Op> &ops, Update type) {
        if (ops.empty()) return;
        vector<pair<int, T>> e(ops.size() * (type == SET ? 1 : 2));
        parlay::parallel_for(0, ops.size(), [&](std::size_t i) {
            auto [l, r, x] = ops[i];
            e[i] = {l, x};
            if (type == ADD) e[i + ops.size()] = {r, T(-make_unsigned_t<T>(x))};
        });
        parlay::stable_integer_sort_inplace(e, [](const auto &a) { return static_cast<unsigned>(a.first); });
        if (type == ADD) {
            auto pref = parlay::scan_inclusive(parlay::delayed_tabulate(e.size(),
                [&](std::size_t i) { return make_unsigned_t<T>(e[i].second); }));
            parlay::parallel_for(0, e.size(), [&](std::size_t i) { e[i].second = pref[i]; });
        }
        int end = std::ranges::lower_bound(e, n, {}, &pair<int, T>::first) - e.begin();
        _batch(e.data(), 0, end, type, 0, 0, n);
    }

private:
    int n;
    vector<Node> tree;

    void _build(int v, int tl, int tr, const vector<T> &a) {
        if (tr - tl == 1) {
            tree[v].val = a[tl];
            return;
        }
        int m = (tl + tr) / 2, u = v + 2 * (m - tl);
        _build(v + 1, tl, m, a);
        _build(u, m, tr, a);
        tree[v] = tree[v + 1] + tree[u];
    }

    void _apply(int v, int len, T x) {
        tree[v].val += x * len;
        tree[v].add += x;
    }

    void _push(int v, int tl, int m, int tr) {
        if (!tree[v].add) return;
        _apply(v + 1, m - tl, tree[v].add);
        _apply(v + 2 * (m - tl), tr - m, tree[v].add);
        tree[v].add = 0;
    }

    T _get(int l, int r, int v, int tl, int tr) const {
        if (l == tl && r == tr) return tree[v].val;
        int m = (tl + tr) / 2;
        T ans = tree[v].add * (r - l);
        if (l < m) ans += _get(l, std::min(r, m), v + 1, tl, m);
        if (r > m) ans += _get(std::max(l, m), r, v + 2 * (m - tl), m, tr);
        return ans;
    }

    void _upd(const Op &q, Update type, int v, int tl, int tr) {
        if (q.l <= tl && tr <= q.r) {
            if (type == SET) tree[v] = {q.x};
            else _apply(v, tr - tl, q.x);
            return;
        }
        int m = (tl + tr) / 2, u = v + 2 * (m - tl);
        _push(v, tl, m, tr);
        if (q.l < m) _upd(q, type, v + 1, tl, m);
        if (q.r > m) _upd(q, type, u, m, tr);
        tree[v] = tree[v + 1] + tree[u];
    }

    void _batch(const pair<int, T> *e, int i, int j, Update type, int v, int tl, int tr) {
        if (i == j) {
            if (type == ADD && i) _apply(v, tr - tl, e[i - 1].second);
            return;
        }
        if (tr - tl == 1) {
            T x = e[j - 1].second;
            if (type == SET) tree[v] = {x};
            else _apply(v, 1, x);
            return;
        }
        int m = (tl + tr) / 2, u = v + 2 * (m - tl);
        int k = std::ranges::lower_bound(e + i, e + j, m, {}, &pair<int, T>::first) - e;
        _push(v, tl, m, tr);
        auto left = [&] { _batch(e, i, k, type, v + 1, tl, m); };
        auto right = [&] { _batch(e, k, j, type, u, m, tr); };
        if (j - i > EVENTS_PER_TASK && i < k && k < j) {
            parlay::par_do(left, right);
        } else {
            left();
            right();
        }
        tree[v] = tree[v + 1] + tree[u];
    }
};

}
