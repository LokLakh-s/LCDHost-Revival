lh_add_plugin(LH_Graph DATACOLLECTION
    SOURCES
        LH_QtPlugin_Graph.cpp LH_QtPlugin_Graph.h LH_Graph.cpp LH_Graph.h
        LH_GraphCPUAverage.cpp LH_GraphCPUHistogram.cpp LH_GraphMemPhysical.cpp
        LH_GraphMemVirtual.cpp LH_GraphNetIn.cpp LH_GraphNetOut.cpp
    DEFINES LH_GRAPH_LIBRARY VERSION=2.00)
