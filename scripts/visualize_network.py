from pathlib import Path

import matplotlib.pyplot as plt
import osmnx as ox


BASE_DIR = Path(__file__).resolve().parents[1]

DATA_DIR = BASE_DIR / "data"

DOCS_DIR = BASE_DIR / "docs"

DOCS_DIR.mkdir(parents=True, exist_ok=True)


def main():

    print("Loading road network...")

    graph = ox.load_graphml(
        DATA_DIR / "dwarka.graphml"
    )

    print("Generating visualization...")

    fig, ax = ox.plot_graph(
        graph,
        figsize=(14, 14),
        bgcolor="#0f172a",
        node_color="#38bdf8",
        node_size=2,
        edge_color="#64748b",
        edge_linewidth=0.6,
        edge_alpha=0.8,
        show=False,
        close=False,
    )

    ax.set_title(
        "PathFinder | Dwarka Road Network\n"
        f"{graph.number_of_nodes():,} Nodes | "
        f"{graph.number_of_edges():,} Directed Edges",
        color="white",
        fontsize=18,
        pad=20,
    )

    fig.text(
        0.5,
        0.02,
        "© OpenStreetMap contributors",
        ha="center",
        color="#94a3b8",
        fontsize=10,
    )

    output_path = DOCS_DIR / "road_network.png"

    fig.savefig(
        output_path,
        dpi=200,
        bbox_inches="tight",
        facecolor="#0f172a",
    )

    print(f"Visualization saved to: {output_path}")

    plt.show()


if __name__ == "__main__":
    main()