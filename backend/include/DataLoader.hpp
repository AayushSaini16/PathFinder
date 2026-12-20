#pragma once

#include "Graph.hpp"

#include <string>

namespace DataLoader {

    Graph loadGraph(
        const std::string& nodesFile,
        const std::string& edgesFile
    );

}