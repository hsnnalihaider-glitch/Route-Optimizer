#pragma once

// Drawing and mouse hit testing share the same visible rows.
struct OrderList {
    static constexpr int left = 934, right = 1386, top = 472;
    static constexpr int height = 42, stride = 46, visible = 8;
    int first = 0;

    void scroll(int delta, int count) {
        first += delta;
        if (first > count - visible) first = count - visible;
        if (first < 0) first = 0;
    }

    int indexAt(int x, int y, int count) const {
        if (x < left || x >= right || y < top) return -1;
        int row = (y - top) / stride;
        if (row >= visible || (y - top) % stride >= height || first + row >= count)
            return -1;
        return first + row;
    }
};
