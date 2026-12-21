const API_BASE = "/api/v1";

const CENTER = [28.5921, 77.0460];

const INITIAL_ZOOM = 13;


// Initialize map

const map = L.map("map").setView(
    CENTER,
    INITIAL_ZOOM
);


// OpenStreetMap tiles

L.tileLayer(
    "https://tile.openstreetmap.org/{z}/{x}/{y}.png",
    {
        maxZoom: 19,

        attribution:
            '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors'
    }
).addTo(map);


// Application state

let source = null;

let destination = null;

let sourceMarker = null;

let destinationMarker = null;

let selectedAlgorithm = "astar";

let isLoading = false;


// DOM elements

const sourceText =
    document.getElementById("source-text");

const destinationText =
    document.getElementById("destination-text");

const statusBox =
    document.getElementById("status");

const resultsBox =
    document.getElementById("results");

const routeButton =
    document.getElementById("route-btn");

const compareButton =
    document.getElementById("compare-btn");


// Update application status

function setStatus(message, type = "") {

    statusBox.textContent = message;

    statusBox.className = type;
}


// Reusable API request function

async function apiRequest(url, options = {}) {

    const response = await fetch(url, options);

    const data = await response.json();

    if (!response.ok) {

        throw new Error(
            data.error || "Request failed"
        );
    }

    return data;
}


// Load backend statistics

async function loadNetworkStats() {

    const connectionDot =
        document.getElementById("connection-dot");

    const connectionText =
        document.getElementById("connection-text");

    const networkStats =
        document.getElementById("network-stats");

    try {

        const data = await apiRequest(
            `${API_BASE}/stats`
        );

        networkStats.textContent =
            `${data.total_nodes.toLocaleString()} nodes · ` +
            `${data.total_directed_edges.toLocaleString()} directed edges`;

        connectionDot.style.background = "#10b981";

        connectionText.textContent =
            "Routing engine online";

    } catch (error) {

        networkStats.textContent =
            "Network unavailable";

        connectionDot.style.background = "#f43f5e";

        connectionText.textContent =
            "Server unavailable";

        setStatus(error.message, "error");
    }
}


// Create coloured markers

function createMarker(location, color, label) {

    return L.circleMarker(
        [location.latitude, location.longitude],
        {
            radius: 10,
            color: "#ffffff",
            weight: 3,
            fillColor: color,
            fillOpacity: 1
        }
    )
    .addTo(map)
    .bindTooltip(label);
}


// Display coordinates

function formatLocation(location) {

    return (
        `${location.latitude.toFixed(5)}, ` +
        `${location.longitude.toFixed(5)}`
    );
}


// Find nearest road junction

async function findNearestNode(lat, lon) {

    return apiRequest(
        `${API_BASE}/nearest?lat=${lat}&lon=${lon}`
    );
}


// Refresh markers and labels

function refreshLocations() {

        clearRoutes();

    updateControls();

    if (sourceMarker) {

        map.removeLayer(sourceMarker);

        sourceMarker = null;
    }

    if (destinationMarker) {

        map.removeLayer(destinationMarker);

        destinationMarker = null;
    }

    if (source) {

        sourceMarker = createMarker(
            source,
            "#10b981",
            "Source"
        );

        sourceText.textContent =
            formatLocation(source);

    } else {

        sourceText.textContent =
            "Click on the map";
    }

    if (destination) {

        destinationMarker = createMarker(
            destination,
            "#f43f5e",
            "Destination"
        );

        destinationText.textContent =
            formatLocation(destination);

    } else {

        destinationText.textContent =
            "Click on the map";
    }
}


// Handle map clicks

map.on("click", async (event) => {

    if (isLoading) {
        return;
    }

    const { lat, lng } = event.latlng;

    isLoading = true;

updateControls();

setStatus("Finding nearest road junction...");

    try {

        const location =
            await findNearestNode(lat, lng);

        // Avoid selecting distant locations

        if (location.distance_metres > 500) {

            setStatus(
                "Please select a point closer to the Dwarka road network.",
                "error"
            );

            return;
        }

        if (!source || destination) {

            source = location;

            destination = null;

            setStatus(
                "Source selected. Choose your destination.",
                "success"
            );

        } else {

            if (location.node_id === source.node_id) {

                setStatus(
                    "Please choose a different destination.",
                    "error"
                );

                return;
            }

            destination = location;

            setStatus(
                "Both locations selected successfully.",
                "success"
            );
        }

        refreshLocations();

    } catch (error) {

        setStatus(error.message, "error");

    } finally {

    isLoading = false;

    updateControls();
}
});


// Algorithm descriptions

const descriptions = {

    astar:
        "Heuristic-based shortest path using geographical distance.",

    dijkstra:
        "Finds the minimum-distance route using a priority queue.",

    bfs:
        "Finds a route with the fewest road segments."
};


// Algorithm selection

document.querySelectorAll(".algorithm")
    .forEach((button) => {

        button.addEventListener("click", () => {

            document.querySelectorAll(".algorithm")
                .forEach((item) => {

                    item.classList.remove("active");
                });

            button.classList.add("active");

            selectedAlgorithm =
                button.dataset.algorithm;

            clearRoutes();

if (source && destination) {

    setStatus(
        "Algorithm selected. Click Find Route."
    );
}

            document.getElementById(
                "algorithm-description"
            ).textContent =
                descriptions[selectedAlgorithm];
        });
    });


// Swap locations

document.getElementById("swap-btn")
    .addEventListener("click", () => {

        if (isLoading) {
            return;
        }

        if (!source || !destination) {

            setStatus(
                "Select both locations first.",
                "error"
            );

            return;
        }

        [source, destination] =
            [destination, source];

        refreshLocations();

        setStatus(
            "Locations swapped.",
            "success"
        );
    });


// Reset map

document.getElementById("reset-btn")
    .addEventListener("click", () => {

        if (isLoading) {
            return;
        }

        source = null;

        destination = null;

        refreshLocations();

        resultsBox.hidden = true;

        resultsBox.replaceChildren();

        map.setView(CENTER, INITIAL_ZOOM);

        setStatus(
            "Select a starting location on the map."
        );
    });


// Route visualization configuration

const ROUTE_COLORS = {

    astar: "#059669",

    dijkstra: "#2563eb",

    bfs: "#ea580c"
};


// Store currently displayed routes

const routeLayers = {};


// Remove previous routes

function clearRoutes() {

    Object.values(routeLayers).forEach((layer) => {

        map.removeLayer(layer);
    });

    for (const key of Object.keys(routeLayers)) {

        delete routeLayers[key];
    }

    resultsBox.replaceChildren();

    resultsBox.hidden = true;
}


// Enable or disable controls

function updateControls() {

    const ready = Boolean(source && destination);

    routeButton.disabled = isLoading || !ready;

    compareButton.disabled = isLoading || !ready;

    document.getElementById("swap-btn").disabled =
        isLoading || !ready;

    document.getElementById("reset-btn").disabled =
        isLoading;

    document.querySelectorAll(".algorithm")
        .forEach((button) => {

            button.disabled = isLoading;
        });
}

// Draw actual road geometry

function drawRoute(
    result,
    algorithm,
    comparisonMode = false
) {

    if (!result.found ||
        !result.coordinates ||
        result.coordinates.length < 2) {

        return;
    }

    const color = ROUTE_COLORS[algorithm];

    const weight = comparisonMode
        ? {
            bfs: 9,
            dijkstra: 7,
            astar: 4
        }[algorithm]
        : 6;

    const route = L.polyline(
        result.coordinates,
        {
            color: color,

            weight: weight,

            opacity: 0.9,

            lineCap: "round",

            lineJoin: "round",

            dashArray:
                comparisonMode &&
                algorithm === "bfs"
                    ? "12 8"
                    : null,

            interactive: false
        }
    ).addTo(map);

    routeLayers[algorithm] = route;

    // Keep location markers above routes

    if (sourceMarker) {
        sourceMarker.bringToFront();
    }

    if (destinationMarker) {
        destinationMarker.bringToFront();
    }
}


// Adjust map zoom to display complete routes

function fitRoutes() {

    const layers = Object.values(routeLayers)
        .filter((layer) => map.hasLayer(layer));

    if (layers.length === 0) {
        return;
    }

    const group = L.featureGroup(layers);

    map.fitBounds(
        group.getBounds(),
        {
            padding: [50, 50],
            maxZoom: 17
        }
    );
}

// Generate individual metric rows

function createMetric(label, value) {

    const row = document.createElement("div");

    row.className = "metric";

    const name = document.createElement("span");

    name.textContent = label;

    const number = document.createElement("strong");

    number.textContent = value;

    row.append(name, number);

    return row;
}


// Generate algorithm result cards

function displayResult(
    result,
    algorithm,
    comparisonMode = false
) {

    const card = document.createElement("div");

    card.className = "result-card";

    card.style.borderLeft =
        `4px solid ${ROUTE_COLORS[algorithm]}`;

    const heading = document.createElement("h3");

    heading.textContent = result.algorithm;

    heading.style.color = ROUTE_COLORS[algorithm];

    card.appendChild(heading);

    card.appendChild(
        createMetric(
            "Distance",
            `${result.distance_km.toFixed(3)} km`
        )
    );

    card.appendChild(
        createMetric(
            "Execution time",
            `${result.execution_time_ms.toFixed(4)} ms`
        )
    );

    card.appendChild(
        createMetric(
            "Nodes explored",
            result.nodes_explored.toLocaleString()
        )
    );

    card.appendChild(
        createMetric(
            "Road segments",
            result.road_segments.toLocaleString()
        )
    );

    card.appendChild(
        createMetric(
            "Geometry points",
            result.geometry_points.toLocaleString()
        )
    );

    // Visibility controls during comparison

    if (comparisonMode && routeLayers[algorithm]) {

        const toggle = document.createElement("button");

        toggle.className = "visibility-button";

        toggle.type = "button";

        toggle.textContent = "Hide route";

        toggle.addEventListener("click", () => {

            const layer = routeLayers[algorithm];

            if (!layer) {
                return;
            }

            if (map.hasLayer(layer)) {

                map.removeLayer(layer);

                toggle.textContent = "Show route";

            } else {

                layer.addTo(map);

                toggle.textContent = "Hide route";

                sourceMarker?.bringToFront();

                destinationMarker?.bringToFront();
            }
        });

        card.appendChild(toggle);
    }

    resultsBox.appendChild(card);

    resultsBox.hidden = false;
}

// Calculate a single route

async function findRoute() {

    if (isLoading) {
        return;
    }

    if (!source || !destination) {

        setStatus(
            "Select both locations first.",
            "error"
        );

        return;
    }

    isLoading = true;

    updateControls();

    clearRoutes();

    routeButton.textContent = "Calculating...";

    setStatus("Calculating route...");

    try {

        const result = await apiRequest(
            `${API_BASE}/route`,
            {
                method: "POST",

                headers: {
                    "Content-Type": "application/json"
                },

                body: JSON.stringify({

                    source: source.node_id,

                    destination: destination.node_id,

                    algorithm: selectedAlgorithm
                })
            }
        );

        drawRoute(
            result,
            selectedAlgorithm
        );

        displayResult(
            result,
            selectedAlgorithm
        );

        fitRoutes();

        setStatus(
            `${result.algorithm} route calculated successfully.`,
            "success"
        );

        resultsBox.scrollIntoView({
            behavior: "smooth",
            block: "nearest"
        });

    } catch (error) {

        clearRoutes();

        setStatus(
            error.message,
            "error"
        );

    } finally {

        isLoading = false;

        routeButton.textContent = "Find Route";

        updateControls();
    }
}

// Display performance differences

function displayComparison(comparison) {

    const card = document.createElement("div");

    card.className = "result-card comparison-card";

    const title = document.createElement("h3");

    title.textContent = "A* vs Dijkstra";

    card.appendChild(title);

    if (comparison.speedup != null) {

        card.appendChild(
            createMetric(
                "Speedup",
                `${comparison.speedup.toFixed(2)}×`
            )
        );
    }

    if (comparison.node_reduction_percent != null) {

        card.appendChild(
            createMetric(
                "Node reduction",
                `${comparison.node_reduction_percent.toFixed(2)}%`
            )
        );
    }

    if (comparison.time_reduction_percent != null) {

        card.appendChild(
            createMetric(
                "Time reduction",
                `${comparison.time_reduction_percent.toFixed(2)}%`
            )
        );
    }

    card.appendChild(
        createMetric(
            "Distance agreement",
            comparison.distance_agreement
                ? "Yes"
                : "No"
        )
    );

    card.appendChild(
        createMetric(
            "Saved vs BFS",
            `${(
                comparison.distance_saved_metres / 1000
            ).toFixed(3)} km`
        )
    );

    card.appendChild(
        createMetric(
            "Direct distance",
            `${(
                comparison.direct_distance_metres / 1000
            ).toFixed(3)} km`
        )
    );

    resultsBox.appendChild(card);

    resultsBox.hidden = false;
}


// Compare all routing algorithms

async function compareAlgorithms() {

    if (isLoading) {
        return;
    }

    if (!source || !destination) {

        setStatus(
            "Select both locations first.",
            "error"
        );

        return;
    }

    isLoading = true;

    updateControls();

    clearRoutes();

    compareButton.textContent = "Comparing...";

    setStatus("Running all three algorithms...");

    try {

        const data = await apiRequest(
            `${API_BASE}/compare`,
            {
                method: "POST",

                headers: {
                    "Content-Type": "application/json"
                },

                body: JSON.stringify({

                    source: source.node_id,

                    destination: destination.node_id
                })
            }
        );

        // Draw widest route first

        drawRoute(data.results.bfs, "bfs", true);

        drawRoute(
            data.results.dijkstra,
            "dijkstra",
            true
        );

        drawRoute(
            data.results.astar,
            "astar",
            true
        );

        fitRoutes();

        // Display comparison summary

        displayComparison(data.comparison);

        // Display individual algorithm cards

        displayResult(
            data.results.astar,
            "astar",
            true
        );

        displayResult(
            data.results.dijkstra,
            "dijkstra",
            true
        );

        displayResult(
            data.results.bfs,
            "bfs",
            true
        );

        setStatus(
            "Algorithm comparison completed.",
            "success"
        );

        resultsBox.scrollIntoView({
            behavior: "smooth",
            block: "start"
        });

    } catch (error) {

        clearRoutes();

        setStatus(error.message, "error");

    } finally {

        isLoading = false;

        compareButton.textContent =
            "Compare Algorithms";

        updateControls();
    }
}


// Register button events

routeButton.addEventListener(
    "click",
    findRoute
);

compareButton.addEventListener(
    "click",
    compareAlgorithms
);


// Initialize application

loadNetworkStats();

updateControls();