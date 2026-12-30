#include "bfs.hpp"
#include "tree.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

using namespace std;
using namespace tree;
using Op = segtree<long long>::Op;

void check(bool ok, const char *what) {
    if (!ok) {
        cerr << "FAIL: " << what << '\n';
        exit(1);
    }
}

using Graph = vector<vector<int>>;

void check_bfs(const Graph &g, int s, const vector<int> &expected) {
    check(bfs::seq(g, s) == expected, "bfs seq");
    check(bfs::par(g, s) == expected, "bfs par");
}

void test_bfs(mt19937 &rng) {
    check_bfs({{}}, 0, {0});
    Graph g = {{0, 1, 1, 2}, {3}, {3, 0}, {4}, {1}, {0}};
    check_bfs(g, 0, {0, 1, 1, 2, 3, -1});
    check_bfs(g, 4, {-1, 1, -1, 2, 0, -1});

    Graph path(65);
    vector<int> dist(path.size());
    for (int i = 1; i < int(path.size()); i++) {
        path[i - 1].push_back(i);
        dist[i] = i;
    }
    check_bfs(path, 0, dist);

    for (int n : {31, 32, 33, 119, 1024}) {
        Graph a(n);
        for (int i = 1; i < n - 1; i++) {
            a[0].push_back(i);
            a[i].push_back(n - 1);
        }
        vector<int> d(n, 1);
        d[0] = 0;
        d.back() = 2;
        check_bfs(a, 0, d);

        for (auto &v : a) {
            v.clear();
            int k = rng() % 13;
            while (k--) v.push_back(rng() % n);
        }
        for (int i = 0; i < 11; i++) {
            int s = rng() % n;
            check(bfs::seq(a, s) == bfs::par(a, s), "random bfs");
        }
    }
}

void check_tree(int n, int k, mt19937 &rng) {
    vector<long long> a(n);
    for (auto &x : a) x = int(rng() % 123) - 61;
    auto ref = a;
    segtree seq(a), batch(a);
    vector<Op> queries{{0, n, 0}};
    for (int i = 0; i < n; i++) queries.push_back({i, i + 1, 0});
    for (int i = 0; i < k; i++) {
        int l = rng() % n, r = rng() % n;
        queries.push_back({min(l, r), max(l, r) + 1, 0});
    }
    auto test = [&](const vector<Op> &ops, tree::Update type) {
        batch.upd(ops, type);
        for (auto q : ops) {
            if (type == SET) seq.upd(q.l, q.x);
            else seq.upd(q.l, q.r, q.x);
            for (int i = q.l; i < q.r; i++) ref[i] = type == SET ? q.x : ref[i] + q.x;
        }
        vector<long long> pref(n + 1), expected;
        for (int i = 0; i < n; i++) pref[i + 1] = pref[i] + ref[i];
        for (auto q : queries) expected.push_back(pref[q.r] - pref[q.l]);
        check(seq.get(queries) == expected, "tree seq");
        check(batch.get(queries) == expected, "tree batch");
    };
    test({}, SET);
    test({}, ADD);
    test({{0, n, 3'116'663'996LL}, {0, n, -31}}, ADD);
    test({{0, 1, 58}, {n - 1, n, 53}, {0, 1, -81}}, SET);
    if (n > 1) test({{0, 1, 74}, {1, n, -82}, {0, n, 56}}, ADD);
    if (k > tree::EVENTS_PER_TASK) {
        vector<Op> same(k, {n - 1, n, 91});
        same.back().x = -63;
        test(same, SET);
        test(same, ADD);
    }
    for (int j = 0; j < 10; j++) {
        auto type = j % 2 ? SET : ADD;
        vector<Op> ops(k);
        for (auto &q : ops) {
            int l = rng() % n, r = type == SET ? l : int(rng() % n);
            q = {min(l, r), max(l, r) + 1, int(rng() % 2381) - 1190};
        }
        test(ops, type);
    }
}

int main() {
    mt19937 rng(32845402);
    test_bfs(rng);

    segtree<long long> a({0, 0});
    segtree<int> b({-2, 0});
    auto lo = numeric_limits<long long>::min();
    auto hi = numeric_limits<int>::max();
    a.upd({{.l = 0, .r = 1, .x = lo}}, ADD);
    b.upd({{.l = 0, .r = 1, .x = hi}, {.l = 1, .r = 2, .x = 2}}, ADD);
    check(a.get({{.l = 0, .r = 1, .x = 0}, {.l = 1, .r = 2, .x = 0}}) == vector<long long>{lo, 0}, "min delta");
    check(b.get({{.l = 0, .r = 2, .x = 0}, {.l = 1, .r = 2, .x = 0}}) == vector<int>{hi, 2}, "adjacent");

    for (int n : {1, 2, 3, 23, 64}) check_tree(n, 79, rng);
    check_tree(4097, 8193, rng);
    cout << "OK\n";
}
