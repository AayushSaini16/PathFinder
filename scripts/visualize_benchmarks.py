from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd


BASE_DIR = Path(__file__).resolve().parents[1]

BENCHMARK_FILE = (
    BASE_DIR / "benchmarks" / "results.csv"
)

OUTPUT_DIR = BASE_DIR / "docs"

OUTPUT_DIR.mkdir(parents=True, exist_ok=True)


# Dashboard theme

BACKGROUND = "#0f172a"
CARD = "#1e293b"
TEXT = "#f8fafc"
MUTED = "#94a3b8"
GRID = "#334155"

COLORS = [
    "#f59e0b",
    "#3b82f6",
    "#10b981",
]

ALGORITHMS = [
    "BFS",
    "Dijkstra",
    "A*",
]

PREFIXES = [
    "bfs",
    "dijkstra",
    "astar",
]


def style_axis(ax, title):

    ax.set_facecolor(CARD)

    ax.set_title(
        title,
        color=TEXT,
        fontsize=14,
        fontweight="bold",
        pad=16,
    )

    ax.tick_params(
        colors=MUTED,
        labelsize=10,
    )

    ax.set_axisbelow(True)

    ax.grid(
        axis="y",
        color=GRID,
        alpha=0.6,
        linestyle="--",
    )

    for spine in ax.spines.values():

        spine.set_visible(False)


def draw_bar(ax, values, title, unit, decimals):

    style_axis(ax, title)

    bars = ax.bar(
        ALGORITHMS,
        values,
        color=COLORS,
        width=0.55,
    )

    ax.set_ylim(0, max(values) * 1.28)

    for bar, value in zip(bars, values):

        ax.text(
            bar.get_x() + bar.get_width() / 2,
            bar.get_height() + max(values) * 0.035,
            f"{value:,.{decimals}f} {unit}",
            ha="center",
            color=TEXT,
            fontsize=11,
            fontweight="bold",
        )


def main():

    print("Loading benchmark results...")

    data = pd.read_csv(BENCHMARK_FILE)

    reachable = data[
        data["reachable"] == 1
    ].copy()

    if reachable.empty:

        raise ValueError(
            "No reachable routes found."
        )

    print(f"Total queries: {len(data)}")

    print(f"Reachable routes: {len(reachable)}")

    average_times = [
        reachable[f"{name}_time"].mean()
        for name in PREFIXES
    ]

    average_nodes = [
        reachable[f"{name}_nodes"].mean()
        for name in PREFIXES
    ]

    average_distances = [
        reachable[f"{name}_distance"].mean() / 1000
        for name in PREFIXES
    ]

    # Match C++ nearest-rank percentile calculation

    p95_times = [
        np.percentile(
            reachable[f"{name}_time"],
            95,
            method="inverted_cdf",
        )
        for name in PREFIXES
    ]

    node_reduction = (
        1 - average_nodes[2] / average_nodes[1]
    ) * 100

    speedup = (
        average_times[1] / average_times[2]
    )

    time_reduction = (
        1 - average_times[2] / average_times[1]
    ) * 100

    agreement = np.isclose(
        reachable["dijkstra_distance"],
        reachable["astar_distance"],
        atol=1e-6,
        rtol=0,
    ).mean() * 100

    # Create dashboard

    fig, axes = plt.subplots(
        2,
        2,
        figsize=(16, 11),
    )

    fig.patch.set_facecolor(BACKGROUND)

    fig.subplots_adjust(
        top=0.76,
        bottom=0.10,
        left=0.08,
        right=0.96,
        hspace=0.42,
        wspace=0.20,
    )

    fig.text(
        0.5,
        0.95,
        "PathFinder",
        fontsize=30,
        fontweight="bold",
        color=TEXT,
        ha="center",
    )

    fig.text(
        0.5,
        0.905,
        "Routing Algorithm Performance Benchmark",
        fontsize=17,
        color=MUTED,
        ha="center",
    )

    fig.text(
        0.5,
        0.862,
        f"Dwarka, Delhi  |  "
        f"{len(data)} queries  |  "
        f"{len(reachable)} reachable routes",
        fontsize=12,
        color=MUTED,
        ha="center",
    )

    fig.text(
        0.5,
        0.81,
        f"A* vs Dijkstra     "
        f"{speedup:.2f}x speedup     |     "
        f"{node_reduction:.2f}% fewer nodes     |     "
        f"{agreement:.2f}% distance agreement",
        fontsize=14,
        color="#34d399",
        fontweight="bold",
        ha="center",
    )

    draw_bar(
        axes[0, 0],
        average_times,
        "Average Execution Time",
        "ms",
        3,
    )

    draw_bar(
        axes[0, 1],
        average_nodes,
        "Average Nodes Explored",
        "",
        0,
    )

    draw_bar(
        axes[1, 0],
        average_distances,
        "Average Route Distance",
        "km",
        2,
    )

    draw_bar(
        axes[1, 1],
        p95_times,
        "P95 Execution Latency",
        "ms",
        3,
    )

    fig.text(
        0.5,
        0.035,
        "C++17 | Release Build | Local Benchmark | "
        "Road data © OpenStreetMap contributors",
        ha="center",
        color=MUTED,
        fontsize=10,
    )

    output_path = (
        OUTPUT_DIR / "benchmark_dashboard.png"
    )

    fig.savefig(
        output_path,
        dpi=180,
        facecolor=BACKGROUND,
    )

    print("\n===== PERFORMANCE SUMMARY =====")

    print(f"Speedup: {speedup:.2f}x")

    print(
        f"Execution time reduction: "
        f"{time_reduction:.2f}%"
    )

    print(
        f"Node exploration reduction: "
        f"{node_reduction:.2f}%"
    )

    print(
        f"Distance agreement: "
        f"{agreement:.2f}%"
    )

    print(f"\nDashboard saved to: {output_path}")

    plt.show()


if __name__ == "__main__":
    main()