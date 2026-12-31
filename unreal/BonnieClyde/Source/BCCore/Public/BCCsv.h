#pragma once

#include "ProfilingDebugging/CsvProfiler.h"

/**
 * What our own work of a frame costs, as columns "BC/<name>" of the engine's csv recordings. In a function:  CSV_SCOPED_TIMING_STAT(BC, Foliage);
 * Costs nothing while nobody records, and is not in a Shipping build. Scripts/tour.sh and Scripts/perf_passes.sh print the medians.
 */
CSV_DECLARE_CATEGORY_MODULE_EXTERN(BCCORE_API, BC);
