#include "bfs.hpp"
#include "tree.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;
using namespace tree;
using Op = segtree<long long>::Op;
using Clock = chrono::steady_clock;

constexpr int SIDE = 500;
constexpr int N = 10'000'000;
constexpr int K = 500'000;
constexpr int LIMIT = 1880;

namespace
{
    struct Cube {
        int n;

        struct Adj {
            int a[6]{}, k = 0;
            [[nodiscard]] const int *begin() const { return a; }
            [[nodiscard]] const int *end() const { return a + k; }
        };

        [[nodiscard]] int size() const { return n * n * n; }

        Adj operator[](int v) const {
            int x = v % n, y = v / n % n;
            Adj res;
            if (x > 0) res.a[res.k++] = v - 1;
            if (x + 1 < n) res.a[res.k++] = v + 1;
            if (y > 0) res.a[res.k++] = v - n;
            if (y + 1 < n) res.a[res.k++] = v + n;
            if (v >= n * n) res.a[res.k++] = v - n * n;
            if (v + n * n < size()) res.a[res.k++] = v + n * n;
            return res;
        }
    };
}

template<typename F>
static void measure(F run) {
    auto start = Clock::now();
    run();
    const chrono::duration<double> elapsed = Clock::now() - start;
    cout << elapsed.count() << ' ';
}

static void check(bool ok, const char *what) {
    if (!ok) {
        cerr << "FAIL: " << what << '\n';
        exit(1);
    }
}

static long long check_tree(const segtree<long long> &tree, const vector<long long> &a, int v, int l, int r, long long add = 0) {
    const auto &node = tree.get_node(v);
    long long expected = a[l];
    if (r - l > 1) {
        int m = (l + r) / 2;
        expected = check_tree(tree, a, v + 1, l, m, add + node.add)
                 + check_tree(tree, a, v + 2 * (m - l), m, r, add + node.add);
    }
    check(node.val + add * (r - l) == expected, "tree update");
    return expected;
}

int main(int argc, char **argv) {
#ifdef PARLAY_SEQUENTIAL
    constexpr bool par = false;
#else
    constexpr bool par = true;
#endif
    if (argc != 2 || parlay::num_workers() != (par ? 4 : 1)) return 1;
    mt19937 rng(stoul(argv[1]));
    auto rnd = [&](int n) { return uniform_int_distribution(0, n - 1)(rng); };
    cout << fixed << setprecision(6);
    {
        Cube g{SIDE};
        int n = g.n, start = rnd(g.size());
        vector<int> d;
        measure([&] { d = par ? bfs::par(g, start) : bfs::seq(g, start); });
        for (int i = 0; i < g.size(); i++) {
            check(d[i] == abs(i % n - start % n) + abs(i / n % n - start / n % n)
                        + abs(i / (n * n) - start / (n * n)), "bfs");
        }
    }

    vector<long long> a(N);
    for (auto &x : a) x = rnd(2 * LIMIT + 1) - LIMIT;
    segtree t(a);
    vector<long long> expected = a, pref(N + 1), ans;
    vector<Op> sets(K), adds(K), sums(K);
    for (auto &q : sets) {
        int i = rnd(N);
        q = {i, i + 1, rnd(2 * LIMIT + 1) - LIMIT};
    }
    for (auto *ops : {&adds, &sums}) {
        for (auto &q : *ops) {
            int l = rnd(N), r = rnd(N);
            q = {min(l, r), max(l, r) + 1, rnd(2 * LIMIT + 1) - LIMIT};
        }
    }
    measure([&] { t.upd(sets, SET); });
    for (auto q : sets) expected[q.l] = q.x;
    check_tree(t, expected, 0, 0, N);

    measure([&] { t.upd(adds, ADD); });
    for (auto q : adds) {
        pref[q.l] += q.x;
        pref[q.r] -= q.x;
    }
    long long delta = 0;
    for (int i = 0; i < N; i++) {
        delta += pref[i];
        expected[i] += delta;
    }
    check_tree(t, expected, 0, 0, N);

    measure([&] { ans = t.get(sums); });
    pref[0] = 0;
    for (int i = 0; i < N; i++) pref[i + 1] = pref[i] + expected[i];
    for (int i = 0; i < K; i++) check(ans[i] == pref[sums[i].r] - pref[sums[i].l], "sum");
    cout << '\n';
}
