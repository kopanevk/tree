#include "Console.h"
#include "tree/AVLTree.h"
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>

void WriteTreeDiagram(std::ostream& output, const AVLTree<int, int>& tree) {
    if (tree.GetCount() == 0) {
        output << "Пустое дерево\n";
        return;
    }
    if (tree.GetCount() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("Слишком много узлов для вывода схемы");

    struct Row {
        std::string label;
        std::string line;
        int depth = 0;
        int left = -1;
        int right = -1;
    };
    struct Frame {
        int row = -1;
        int right = -1;
    };

    int height = tree.GetHeight();
    DynamicArray<Row> rows(static_cast<int>(tree.GetCount()));
    DynamicArray<Frame> path(height + 1);
    DynamicArray<std::size_t> widths(height);
    int depth = 0;
    int nextRow = 0;

    // ПКЛ размещает правую ветвь выше родителя, а левую — ниже.
    tree.Visit(TraversalOrder::PKL, [&](const KeyValue<int, int>& entry) {
        Row& row = rows[nextRow];
        row.label = std::to_string(entry.key) + '=' + std::to_string(entry.value);
        row.depth = depth;
        row.right = path[depth].right;
        path[depth].row = nextRow++;
        if (widths[depth] < row.label.size())
            widths[depth] = row.label.size();
    }, [&](TreePart part) {
        if (part != TreePart::Root)
            path[++depth] = Frame{};
    }, [&](TreePart part) {
        if (part == TreePart::Root)
            return;
        int child = path[depth--].row;
        if (part == TreePart::Right)
            path[depth].right = child;
        else
            rows[path[depth].row].left = child;
    });

    DynamicArray<std::size_t> columns(height);
    for (int i = 1; i < height; ++i)
        columns[i] = columns[i - 1] + widths[i - 1] + 7;

    for (int i = 0; i < rows.GetSize(); ++i) {
        Row& row = rows[i];
        row.line.assign(columns[row.depth], ' ');
        row.line += row.label;
    }

    auto draw = [&](int i, std::size_t column, char symbol) {
        std::string& line = rows[i].line;
        if (line.size() <= column)
            line.resize(column + 1, ' ');
        line[column] = symbol;
    };
    auto connect = [&](int parent, int child, std::size_t column) {
        if (child == -1)
            return;
        int first = child < parent ? child : parent;
        int last = child < parent ? parent : child;
        for (int i = first + 1; i < last; ++i)
            draw(i, column, '|');
        draw(child, column, '+');
        draw(child, column + 1, '-');
        draw(child, column + 2, '-');
    };

    for (int i = 0; i < rows.GetSize(); ++i) {
        const Row& row = rows[i];
        if (row.left == -1 && row.right == -1)
            continue;
        std::size_t branch = columns[row.depth + 1] - 4;
        for (std::size_t column = columns[row.depth] + row.label.size() + 1;
             column < branch; ++column)
            draw(i, column, '-');
        draw(i, branch, '+');
        connect(i, row.left, branch);
        connect(i, row.right, branch);
    }

    for (int i = 0; i < rows.GetSize(); ++i)
        output << rows[i].line << '\n';
}
