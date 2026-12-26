#ifndef DISJOINT_SET_HPP
#define DISJOINT_SET_HPP

#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

/** @brief Disjoint sets over 1..n, with path compression and union by size. */
class DisjointSet
{
public:
    /**
     * @brief Construct n singleton sets; n == 0 is allowed.
     * @throws std::invalid_argument If n is negative.
     * Construction takes O(n) time and space. Copies own independent state.
     */
    explicit DisjointSet(int n) : components(n)
    {
        if (n < 0)
        {
            throw std::invalid_argument("Negative element count");
        }
        std::size_t size = static_cast<std::size_t>(n) + 1;
        fa.resize(size);
        sz.assign(size, 1);
        sz[0] = 0;
        std::iota(fa.begin(), fa.end(), 0);
    }

    /**
     * @brief Return a set representative, compressing the path.
     * @throws std::out_of_range If x is outside 1..n.
     * Set operations take amortized O(alpha(n)) time; representatives may change.
     */
    int find(int x)
    {
        if (x < 1 || static_cast<std::size_t>(x) >= fa.size())
        {
            throw std::out_of_range("Invalid disjoint-set element");
        }
        int root = x;
        while (fa[root] != root)
        {
            root = fa[root];
        }
        while (x != root)
        {
            int next = fa[x];
            fa[x] = root;
            x = next;
        }
        return root;
    }

    /** @brief Merge two sets; return false if already joined. Invalid ids throw out_of_range. */
    bool unite(int x, int y)
    {
        int fx = find(x);
        int fy = find(y);
        if (fx == fy)
        {
            return false;
        }
        if (sz[fx] < sz[fy])
        {
            std::swap(fx, fy);
        }
        fa[fy] = fx;
        sz[fx] += sz[fy];
        components--;
        return true;
    }

    /** @brief Test set membership equality; invalid ids throw out_of_range. */
    bool connected(int x, int y)
    {
        return find(x) == find(y);
    }

    /** @brief Return the size of x's set; invalid ids throw out_of_range. */
    int component_size(int x)
    {
        return sz[find(x)];
    }

    /** @brief Return the number of sets in O(1) time. */
    int component_count() const
    {
        return components;
    }

private:
    std::vector<int> fa, sz;
    int components;
};

#endif
