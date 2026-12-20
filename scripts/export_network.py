from pathlib import Path

import csv
import math

import osmnx as ox


BASE_DIR = Path(__file__).resolve().parents[1]

DATA_DIR = BASE_DIR / "data"

EARTH_RADIUS = 6371000.0


def haversine(lat1, lon1, lat2, lon2):

    lat1 = math.radians(lat1)
    lat2 = math.radians(lat2)

    delta_lat = lat2 - lat1

    delta_lon = math.radians(lon2 - lon1)

    a = (
        math.sin(delta_lat / 2) ** 2
        + math.cos(lat1)
        * math.cos(lat2)
        * math.sin(delta_lon / 2) ** 2
    )

    a = min(1.0, max(0.0, a))

    return (
        2
        * EARTH_RADIUS
        * math.atan2(
            math.sqrt(a),
            math.sqrt(1 - a),
        )
    )


def export_nodes(graph):

    output_path = DATA_DIR / "nodes.csv"

    with output_path.open(
        "w",
        newline="",
        encoding="utf-8",
    ) as file:

        writer = csv.writer(file)

        writer.writerow([
            "id",
            "latitude",
            "longitude",
        ])

        for node_id, data in graph.nodes(data=True):

            writer.writerow([
                node_id,
                data["y"],
                data["x"],
            ])

    print("Nodes exported successfully.")


def export_edges(graph):

    edges_path = DATA_DIR / "edges.csv"

    geometry_path = DATA_DIR / "geometry.csv"

    edge_count = 0

    geometry_count = 0

    adjusted_edges = 0

    skipped_edges = 0

    with (
        edges_path.open(
            "w",
            newline="",
            encoding="utf-8",
        ) as edges_file,

        geometry_path.open(
            "w",
            newline="",
            encoding="utf-8",
        ) as geometry_file,
    ):

        edge_writer = csv.writer(edges_file)

        geometry_writer = csv.writer(geometry_file)

        edge_writer.writerow([
            "edge_id",
            "source",
            "destination",
            "distance",
        ])

        geometry_writer.writerow([
            "edge_id",
            "sequence",
            "latitude",
            "longitude",
        ])

        for source, destination, key, data in (
            graph.edges(keys=True, data=True)
        ):

            distance = float(data["length"])

            if not math.isfinite(distance) or distance <= 0:

                skipped_edges += 1

                continue

            source_node = graph.nodes[source]

            destination_node = graph.nodes[destination]

            direct_distance = haversine(
                source_node["y"],
                source_node["x"],
                destination_node["y"],
                destination_node["x"],
            )

            # Ensure compatibility with A* heuristic

            if distance < direct_distance:

                distance = direct_distance

                adjusted_edges += 1

            edge_count += 1

            edge_id = edge_count

            edge_writer.writerow([
                edge_id,
                source,
                destination,
                distance,
            ])

            # Preserve road geometry

            if "geometry" in data:

                coordinates = list(
                    data["geometry"].coords
                )

                # Ensure geometry follows travel direction

                first = coordinates[0]

                last = coordinates[-1]

                first_distance = haversine(
                    source_node["y"],
                    source_node["x"],
                    first[1],
                    first[0],
                )

                last_distance = haversine(
                    source_node["y"],
                    source_node["x"],
                    last[1],
                    last[0],
                )

                if last_distance < first_distance:

                    coordinates.reverse()

            else:

                coordinates = [
                    (
                        source_node["x"],
                        source_node["y"],
                    ),
                    (
                        destination_node["x"],
                        destination_node["y"],
                    ),
                ]

            for sequence, coordinate in enumerate(
                coordinates
            ):

                longitude = coordinate[0]

                latitude = coordinate[1]

                geometry_writer.writerow([
                    edge_id,
                    sequence,
                    latitude,
                    longitude,
                ])

                geometry_count += 1

    print("Edges exported successfully.")

    print("Road geometry exported successfully.")

    print("\n===== EXPORT STATISTICS =====")

    print(f"Exported edges: {edge_count:,}")

    print(f"Geometry points: {geometry_count:,}")

    print(f"Adjusted edge lengths: {adjusted_edges:,}")

    print(f"Skipped edges: {skipped_edges:,}")

    return edge_count


def main():

    print("Loading GraphML dataset...")

    graph = ox.load_graphml(
        DATA_DIR / "dwarka.graphml"
    )

    print(f"Total nodes: {graph.number_of_nodes():,}")

    print(
        f"Total directed edges: "
        f"{graph.number_of_edges():,}"
    )

    export_nodes(graph)

    export_edges(graph)

    print("\n===== EXPORTED FILES =====")

    for filename in [
        "nodes.csv",
        "edges.csv",
        "geometry.csv",
    ]:

        path = DATA_DIR / filename

        size = path.stat().st_size / (1024 * 1024)

        print(f"{filename}: {size:.3f} MiB")

    print("\nNetwork export completed successfully.")


if __name__ == "__main__":
    main()