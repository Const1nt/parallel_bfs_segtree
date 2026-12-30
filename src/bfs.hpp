#pragma once

#include <queue>
#include <vector>

#include <parlay/parallel.h>

namespace bfs {

using namespace std;

template<typename Graph>
vector<int> seq(const Graph &g, int s) {
    vector<int> d(g.size(), -1);
    queue<int> q;
    d[s] = 0;
    q.push(s);

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        for (auto to : g[v]) {
            if (d[to] != -1) continue;
            d[to] = d[v] + 1;
            q.push(to);
        }
    }
    return d;
}

template<typename F>
int run(int l, int r, const F &f) {
    if (r - l == 1) return f(l);
    int a, b;
    int m = (l + r) / 2;
    parlay::par_do([&] { a = run(l, m, f); }, [&] { b = run(m, r, f); });
    return a + b;
}

constexpr int BLOCKS = 32;

template<typename Graph>
vector<int> par(const Graph &g, int s) {
    int n = g.size();
    int k = (n - 1) / BLOCKS + 1;
    int m = (n - 1) / k + 1;
    using Block = vector<vector<int>>;
    vector<Block> cur(m, Block(m)), next = cur;
    vector d(n, -1);
    cur[s / k][s / k].push_back(s);
    d[s] = 0;

    for (int level = 0;; ++level) {
        int cnt = run(0, m, [&](int i) {
            auto &q = cur[i][i];
            for (int j = 0; j < m; j++) {
                next[i][j].clear();
                if (i == j) continue;
                for (int v : cur[j][i]) {
                    if (d[v] != -1) continue;
                    d[v] = level;
                    q.push_back(v);
                }
            }

            for (int v : q) {
                for (auto to : g[v]) {
                    int j = to / k;
                    if (i == j) {
                        if (d[to] != -1) continue;
                        d[to] = level + 1;
                    }
                    next[i][j].push_back(to);
                }
            }
            return q.size();
        });
        if (!cnt) break;
        cur.swap(next);
    }
    return d;
}

}
