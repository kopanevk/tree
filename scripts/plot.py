import argparse
import csv
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import LogFormatterMathtext, LogLocator, NullFormatter


SERIES = (
    ("insert_ms", "Вставка", "#1260a3", "o"),
    ("search_ms", "Поиск", "#087f66", "s"),
    ("remove_ms", "Удаление", "#c74d24", "^"),
)


def read_rows(path):
    with path.open(encoding="utf-8", newline="") as stream:
        rows = sorted(csv.DictReader(stream), key=lambda row: int(row["n"]))
    if not rows:
        raise ValueError("CSV не содержит замеров")

    counts = [int(row["n"]) for row in rows]
    if counts[0] < 1 or len(counts) != len(set(counts)):
        raise ValueError("Размеры должны быть положительными и уникальными")
    for row in rows:
        for column, _, _, _ in SERIES:
            value = float(row[column])
            if not math.isfinite(value) or value <= 0:
                raise ValueError(f"Недопустимое время в столбце {column}")
    return rows, counts


def plot(rows, counts, path):
    figure, axes = plt.subplots(figsize=(9.5, 5.3), layout="constrained")
    axes.set_title("Время операций AVL-дерева", loc="left", fontsize=17, pad=14)
    axes.set_xlabel("Число элементов N", labelpad=8)
    axes.set_ylabel("Время на N операций, мс", labelpad=8)
    axes.set_xscale("log")
    axes.set_yscale("log")

    for column, label, color, marker in SERIES:
        axes.plot(
            counts,
            [float(row[column]) for row in rows],
            label=label,
            color=color,
            marker=marker,
            linewidth=1.8,
            markersize=5,
        )

    for axis in (axes.xaxis, axes.yaxis):
        axis.set_major_locator(LogLocator(base=10, numticks=10))
        axis.set_major_formatter(LogFormatterMathtext(base=10))
        axis.set_minor_formatter(NullFormatter())
    axes.spines[["top", "right"]].set_visible(False)
    axes.grid(which="major", color="#d8dfe7", linewidth=0.8)
    axes.set_axisbelow(True)
    axes.legend(loc="upper left", frameon=False)
    axes.margins(x=0.04, y=0.10)

    path.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(path, dpi=160)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description="График времени операций из CSV")
    parser.add_argument("csv", type=Path)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    try:
        rows, counts = read_rows(args.csv)
        plot(rows, counts, args.image)
    except (OSError, KeyError, ValueError) as error:
        parser.exit(1, f"Ошибка построения графика: {error}\n")


if __name__ == "__main__":
    main()
