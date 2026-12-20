from pathlib import Path

import osmnx as ox


# Project directories

BASE_DIR = Path(__file__).resolve().parents[1]

DATA_DIR = BASE_DIR / "data"

DATA_DIR.mkdir(parents=True, exist_ok=True)


# Network configuration

CENTER_POINT = (28.5921, 77.0460)

DISTANCE = 5000


def download_network():

    print("Downloading Dwarka road network...")

    graph = ox.graph_from_point(
        CENTER_POINT,
        dist=DISTANCE,
        network_type="drive",
        simplify=True,
        retain_all=False,
    )

    return graph


def main():

    graph = download_network()

    print("\n===== NETWORK STATISTICS =====")

    print(f"Total nodes: {graph.number_of_nodes():,}")

    print(f"Total directed edges: {graph.number_of_edges():,}")

    total_length = sum(
        data["length"]
        for _, _, data in graph.edges(data=True)
    )

    print(
        f"Total directed road length: "
        f"{total_length / 1000:,.2f} km"
    )

    output_path = DATA_DIR / "dwarka.graphml"

    ox.save_graphml(
        graph,
        filepath=output_path,
    )

    print(f"\nNetwork saved to: {output_path}")

    print("\n===== SAMPLE NODES =====")

    for node_id, data in list(
        graph.nodes(data=True)
    )[:5]:

        print(
            f"ID: {node_id}, "
            f"Latitude: {data['y']:.6f}, "
            f"Longitude: {data['x']:.6f}"
        )

    print("\n===== SAMPLE ROADS =====")

    for source, destination, data in list(
        graph.edges(data=True)
    )[:5]:

        print(
            f"{source} -> {destination} | "
            f"{data['length']:.2f} metres"
        )


if __name__ == "__main__":
    main()