import argparse
import csv
import math
from pathlib import Path


STRUCTURES = {
    "AVL": ("AVL-дерево", "#25658a", "o"),
    "hash": ("Хеш-таблица", "#b25323", "s"),
}
ORDERS = {
    "sorted": "Прямой порядок",
    "reverse": "Обратный порядок",
    "random": "Случайный порядок",
}
PHASES = {
    "build_ms": "Построение",
    "search_ms": "Поиск",
    "sort_ms": "Алфавитная выдача",
}


def read_series(csv_path):
    series = {}
    with csv_path.open(encoding="utf-8", newline="") as file:
        for row in csv.DictReader(file):
            size = int(row["n"])
            key = row["order"], row["structure"]
            if size < 1 or key[0] not in ORDERS or key[1] not in STRUCTURES:
                raise ValueError(f"Некорректная серия в {csv_path}: {key}, N={size}")

            timings = {phase: float(row[phase]) for phase in PHASES}
            if any(not math.isfinite(value) or value <= 0 for value in timings.values()):
                raise ValueError(f"Время должно быть положительным числом: {key}, N={size}")
            points = series.setdefault(key, {})
            if size in points:
                raise ValueError(f"Повторный замер в CSV: {key}, N={size}")
            points[size] = timings

    sizes = {size for points in series.values() for size in points}
    for order in ORDERS:
        for structure in STRUCTURES:
            if not sizes or set(series.get((order, structure), {})) != sizes:
                raise ValueError(f"Неполная серия {order}/{structure} в {csv_path}")
    return series


def plot(series, output):
    try:
        import matplotlib
    except ModuleNotFoundError as error:
        raise SystemExit("Для графика установите зависимости из scripts/requirements.txt") from error

    matplotlib.use("Agg")
    from matplotlib import pyplot as plt

    fig, axes = plt.subplots(len(PHASES), len(ORDERS), figsize=(12, 9), sharex=True, sharey="row")
    for row, (phase, phase_name) in enumerate(PHASES.items()):
        for column, (order, order_name) in enumerate(ORDERS.items()):
            ax = axes[row][column]
            for structure, (label, color, marker) in STRUCTURES.items():
                points = series[order, structure]
                sizes = sorted(points)
                ax.plot(sizes, [points[size][phase] for size in sizes],
                        label=label, color=color, marker=marker, markersize=4)
            ax.set_title(f"{phase_name} · {order_name}", fontsize=10)
            ax.set_xscale("log")
            ax.set_yscale("log")
            ax.grid(alpha=0.25)
            if column == 0:
                ax.set_ylabel("Время, мс")
            if row == len(PHASES) - 1:
                ax.set_xlabel("Число слов")

    handles, labels = axes[0][0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="upper center", ncol=2, frameon=False)
    fig.tight_layout(rect=(0, 0, 1, 0.96))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=140)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="График замеров AVL-дерева и хеш-таблицы")
    parser.add_argument("csv", type=Path, nargs="?", default=Path("results/results.csv"))
    parser.add_argument("output", type=Path, nargs="?", default=Path("results/time.png"))
    args = parser.parse_args()
    try:
        plot(read_series(args.csv), args.output)
    except (OSError, KeyError, ValueError) as error:
        parser.exit(1, f"Ошибка: {error}\n")
    print(f"График сохранён в {args.output}")


if __name__ == "__main__":
    main()
