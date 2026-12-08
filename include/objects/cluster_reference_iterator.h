#ifndef OBJECTS_CLUSTER_REFERENCE_ITERATOR_H
#define OBJECTS_CLUSTER_REFERENCE_ITERATOR_H

#include "objects/cluster_reference.h"

struct cluster_partition;

struct s_cluster_reference_iterator
{
    const cluster_partition *partition;
    long reference_index;
    s_cluster_reference active_cluster;
};

#endif
