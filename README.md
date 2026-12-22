# JSON Platform Loader for SimGrid

[![License: LGPL v2.1](https://img.shields.io/badge/License-LGPL_v2.1-blue.svg)](https://www.gnu.org/licenses/lgpl-2.1)
[![Build-Linux](https://github.com/frs69wq/NRTWsim-platform-generator/actions/workflows/build.yml/badge.svg)](https://github.com/frs69wq/NRTWsim-platform-generator/actions/workflows/build.yml)

A shared library that loads SimGrid platforms from JSON configuration files, enabling declarative platform definitions without recompilation.

## Overview

This project provides a `libplatform.so` shared library that implements the SimGrid `load_platform()` function. Instead of hard-coding platform topology in C++, you define your platform in a JSON configuration file. The library reads this configuration at runtime and constructs the corresponding SimGrid platform with zones, hosts, links, storage systems, and filesystems.

## Features

- **Declarative Configuration**: Define platforms in JSON without writing C++ code
- **Runtime Flexibility**: Change platform topology without recompilation
- **Full SimGrid Support**: Zones, hosts, links, routes, disks, and filesystems
- **FSMod Integration**: Built-in support for JBOD and OneDisk storage systems

## Building

### Prerequisites

- CMake 3.16+
- C++17 compiler
- SimGrid 4.x
- FSMod (SimGrid filesystem module)
- nlohmann/json

### Build Commands

```bash
mkdir build && cd build
cmake ..
make
```

### Running Tests

```bash
ctest
```

## Usage

### With a SimGrid Simulator

To use the JSON platform loader with your SimGrid simulator:

```bash
# Set the configuration file path
export PLATFORM_CONFIG=/path/to/your/platform_config.json

# Run your simulator with the platform library
./your_simulator --cfg=platf:/path/to/libplatform.so
```

Or use the platform library directly in code:

```cpp
#include <simgrid/s4u.hpp>

int main(int argc, char** argv) {
    simgrid::s4u::Engine e(&argc, argv);

    // Load platform from the shared library
    e.load_platform("/path/to/libplatform.so");

    // Your simulation code here...

    e.run();
    return 0;
}
```

### Configuration File Location

The library searches for the configuration file in this order:

1. `PLATFORM_CONFIG` environment variable
2. `platform_config.json` in the same directory as `libplatform.so`
3. `platform_config.json` in the current working directory

### Platform Summary Utility

A helper utility is provided to display a summary of any SimGrid platform:

```bash
./platform_summary <platform_file>
```

Supported formats:

- `.xml` : SimGrid XML platform file
- `.so` : Shared library with `load_platform()` function

Example:

```bash
./platform_summary libplatform.so
```

## JSON Configuration Format

### Top-Level Structure

The JSON configuration supports both single and multi-datacenter platforms:

```json
{
  "facilities": [...],
  "storage_systems": [...],
  "links": [...],
  "routes": [...],
  "filesystems": [...]
}
```

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `facilities` | array | Yes | One or more datacenter facilities |
| `storage_systems` | array | No | Shared storage systems accessible across facilities |
| `links` | array | No | Inter-facility network links |
| `routes` | array | No | Routes between facilities or to shared storage |
| `filesystems` | array | No | Filesystem mount points |

**Single Datacenter**: Use only `facilities` (with one entry) and `filesystems`.

**Multiple Datacenters**: Use multiple `facilities` entries, plus top-level `storage_systems`, `links`, and `routes` to connect them.

### Facilities

A facility represents a top-level network zone (e.g., a datacenter). Facilities always use Full routing.

```json
{
  "name": "datacenter",
  "storage_systems": [...],
  "clusters": [...],
  "links": [...],
  "routes": [...]
}
```

| Field | Type | Description |
|-------|------|-------------|
| `name` | string | Unique identifier for the facility |
| `storage_systems` | array | Storage system definitions |
| `clusters` | array | Compute cluster definitions |
| `links` | array | Inter-zone link definitions |
| `routes` | array | Route definitions between zones |
| `gateway_zone` | string | Optional zone holding the facility's gateway router (see [Gateway zones](#gateway-zones)) |

### Storage Systems

Storage systems define shared storage resources (e.g., parallel filesystems):

```json
{
  "name": "pfs",
  "server_speed": "1Gf",
  "type": "JBOD",
  "disk_count": 1,
  "read_bandwidth": "180MBps",
  "write_bandwidth": "160MBps"
}
```

| Field | Type | Description |
|-------|------|-------------|
| `name` | string | Storage system name (generates `{name}_server`, `{name}_storage`, `{name}_disk`) |
| `server_speed` | string | Compute speed of the storage server |
| `server_memory_gb` | integer | Memory of the storage server in GB (optional, see [Host memory](#host-memory)) |
| `type` | string | Storage type: `"JBOD"` or `"OneDisk"` |
| `disk_count` | integer | Number of disks in the storage system |
| `read_bandwidth` | string | Disk read bandwidth |
| `write_bandwidth` | string | Disk write bandwidth |

### Clusters

Clusters define groups of compute nodes with star topology:

```json
{
  "name": "compute_cluster",
  "prefix": "node-",
  "suffix": ".cluster",
  "count": 256,
  "node": {
    "speed": "11Gf",
    "cores": 96,
    "private_link": {
      "bandwidth": "1Gbps",
      "latency": "2ms",
      "sharing_policy": "SPLITDUPLEX"
    },
    "loopback": {
      "bandwidth": "1Gbps",
      "latency": "1.75ms"
    },
    "storage": {
      "name": "local_nvme",
      "read_bandwidth": "560MBps",
      "write_bandwidth": "510MBps"
    }
  },
  "backbone": {
    "bandwidth": "10Gbps",
    "latency": "1ms"
  }
}
```

Node-local storage is always of type `OneDisk`.

| Field | Type | Description |
|-------|------|-------------|
| `name` | string | Cluster zone name |
| `prefix` | string | Hostname prefix |
| `suffix` | string | Hostname suffix |
| `count` | integer | Number of nodes |
| `node` | object | Node configuration (see below) |
| `backbone.bandwidth` | string | Backbone link bandwidth |
| `backbone.latency` | string | Backbone link latency (optional, defaults to "0s") |
| `properties` | object | String key/value pairs set as properties of the cluster zone (optional) |

**Node Configuration:**

| Field | Type | Description |
|-------|------|-------------|
| `speed` | string | Compute speed per node |
| `cores` | integer | Number of cores per node |
| `memory_gb` | integer | Memory per node in GB (optional, see [Host memory](#host-memory)) |
| `private_link.bandwidth` | string | Node-to-backbone link bandwidth |
| `private_link.latency` | string | Node-to-backbone link latency (optional, defaults to "0s") |
| `private_link.sharing_policy` | string | Sharing policy (optional) |
| `loopback.bandwidth` | string | Loopback link bandwidth |
| `loopback.latency` | string | Loopback link latency (optional, defaults to "0s") |
| `storage` | object | Optional local storage per node |

Host names are generated as: `{prefix}{index}{suffix}` (e.g., `node-0.cluster`, `node-1.cluster`, ...)

### Host memory

`node.memory_gb` (cluster nodes) and `server_memory_gb` (storage servers) are optional positive integers. When
present, each host gets a `mem` property, e.g. `"256GB"`, which WRENCH reads as the host's RAM capacity. Hosts
without a value get no `mem` property.

### Cluster properties

`properties` is an optional object whose values must all be strings, e.g.
`{"memory_amount_in_gb": "256", "site": "ATLA"}`. Each pair is set as a property of the cluster zone, where a
simulator can read it with `NetZone::get_property()`.

### Links

Inter-zone links connect different zones within a facility:

```json
{
  "name": "inter-cluster",
  "bandwidth": "20Gbps",
  "latency": "1ms"
}
```

| Field | Type | Description |
|-------|------|-------------|
| `name` | string | Link name (used in route definitions) |
| `bandwidth` | string | Link bandwidth |
| `latency` | string | Link latency (optional, defaults to "0s") |

### Routes

Routes define the path between zones using links:

```json
{
  "src": "compute_cluster",
  "dst": "pfs",
  "links": ["cluster-to-pfs"]
}
```

## Multi-Datacenter Configuration

To create platforms spanning multiple datacenters with shared resources, use top-level `storage_systems`, `links`, and `routes`.

### Top-Level Storage Systems

Shared storage systems accessible from multiple facilities:

```json
"storage_systems": [
  {
    "name": "shared_pfs",
    "server_speed": "1Gf",
    "type": "JBOD",
    "disk_count": 1,
    "read_bandwidth": "180MBps",
    "write_bandwidth": "160MBps"
  }
]
```

These use the same format as facility-level storage systems but are created at the root network zone level.

### Top-Level Links

Inter-facility network links:

```json
"links": [
  {
    "name": "dc1-to-dc2",
    "bandwidth": "40Gbps",
    "latency": "10ms"
  }
]
```

### Top-Level Routes

Routes connecting facilities or linking facilities to shared storage:

```json
"routes": [
  {
    "src": "datacenter1",
    "dst": "datacenter2",
    "links": ["dc1-to-dc2"]
  },
  {
    "src": "datacenter1",
    "dst": "shared_pfs",
    "links": ["dc1-to-storage"]
  }
]
```

The `src` and `dst` fields reference facility names or storage system names. Each facility automatically gets a gateway router to enable inter-facility routing.

### Gateway zones

By default, the gateway router of a facility (`{facility}_router`) sits directly in the facility zone, so traffic
leaving the facility crosses no link of the facility. With `"gateway_zone": "<name>"`, the router is placed in a
child zone of that name, as `examples/platforms/g5k.xml` does in SimGrid. The facility's `routes` then reach this
zone like any other, and traffic leaving the facility crosses the links of those routes:

```json
{
  "name": "datacenter1",
  "gateway_zone": "datacenter1_gateway",
  "links": [{"name": "dc1-access", "bandwidth": "100Gbps", "latency": "10us"}],
  "routes": [
    {"src": "compute_cluster", "dst": "datacenter1_gateway", "links": ["dc1-access"]},
    {"src": "pfs", "dst": "datacenter1_gateway", "links": ["dc1-access"]}
  ]
}
```

Every other zone of the facility must have a route to the gateway zone. This needs SimGrid master (commit 17c1e51725 or later),
which resolves routes through a gateway placed in a child zone. With SimGrid 4.1.1, computing the first route between two
such facilities fails with the assertion `No default gateway has been defined for NetZone ...`.

### Name checks

Every zone, link, storage system, or cluster named in a route or a filesystem must be defined in the configuration.
Loading stops with an `std::invalid_argument` naming the unknown element (e.g. `Unknown link: 'dc1-to-dc3'`), as it
does for a non-integer `memory_gb` or a non-string property value.

### Filesystems

Filesystems define mount points backed by storage systems or cluster-local storage:

**Remote Filesystem (on a storage system):**

```json
{
  "name": "remote_fs",
  "storage_system": "pfs",
  "mount_point": "/pfs/",
  "size": "100TB"
}
```

**Local Filesystem (per-node in a cluster):**

```json
{
  "name": "local_fs",
  "cluster": "compute_cluster",
  "mount_point": "/{hostname}/scratch/",
  "size": "1TB"
}
```

The `{hostname}` placeholder is replaced with each node's hostname, creating per-node partitions.

## Complete Example

See [platform_config.json](platform_config.json) for a complete example configuration.

```json
{
  "facilities": [
    {
      "name": "datacenter",
      "storage_systems": [
        {
          "name": "pfs",
          "server_speed": "1Gf",
          "type": "JBOD",
          "disk_count": 1,
          "read_bandwidth": "180MBps",
          "write_bandwidth": "160MBps"
        }
      ],
      "clusters": [
        {
          "name": "pub_cluster",
          "prefix": "node-",
          "suffix": ".pub",
          "count": 256,
          "node": {
            "speed": "11Gf",
            "cores": 96,
            "private_link": {
              "bandwidth": "1Gbps",
              "latency": "2ms",
              "sharing_policy": "SPLITDUPLEX"
            },
            "loopback": {
              "bandwidth": "1Gbps",
              "latency": "1.75ms"
            },
            "storage": {
              "name": "local_nvme",
              "read_bandwidth": "560MBps",
              "write_bandwidth": "510MBps"
            }
          },
          "backbone": {
            "bandwidth": "10Gbps",
            "latency": "1ms"
          }
        }
      ],
      "links": [
        {
          "name": "pub-pfs",
          "bandwidth": "20Gbps",
          "latency": "1ms"
        }
      ],
      "routes": [
        {
          "src": "pub_cluster",
          "dst": "pfs",
          "links": ["pub-pfs"]
        }
      ]
    }
  ],
  "filesystems": [
    {
      "name": "remote_fs",
      "storage_system": "pfs",
      "mount_point": "/pfs/",
      "size": "100TB"
    },
    {
      "name": "local_fs",
      "cluster": "pub_cluster",
      "mount_point": "/{hostname}/scratch/",
      "size": "1TB"
    }
  ]
}
```

### Multi-Datacenter Example

For platforms with multiple datacenters, add top-level `storage_systems`, `links`, and `routes`:

```json
{
  "facilities": [
    {
      "name": "datacenter1",
      "clusters": [...]
    },
    {
      "name": "datacenter2",
      "clusters": [...]
    }
  ],
  "storage_systems": [
    {
      "name": "shared_storage",
      "server_speed": "1Gf",
      "type": "JBOD",
      "disk_count": 1,
      "read_bandwidth": "180MBps",
      "write_bandwidth": "160MBps"
    }
  ],
  "links": [
    {
      "name": "dc1-to-dc2",
      "bandwidth": "40Gbps",
      "latency": "10ms"
    },
    {
      "name": "dc1-to-storage",
      "bandwidth": "40Gbps",
      "latency": "5ms"
    },
    {
      "name": "dc2-to-storage",
      "bandwidth": "40Gbps",
      "latency": "5ms"
    }
  ],
  "routes": [
    {
      "src": "datacenter1",
      "dst": "datacenter2",
      "links": ["dc1-to-dc2"]
    },
    {
      "src": "datacenter1",
      "dst": "shared_storage",
      "links": ["dc1-to-storage"]
    },
    {
      "src": "datacenter2",
      "dst": "shared_storage",
      "links": ["dc2-to-storage"]
    }
  ],
  "filesystems": [...]
}
```

## Project Structure

```
.
├── CMakeLists.txt           # Build configuration
├── README.md                # This file
├── LICENSE                  # GNU LGPL v2.1
├── .clang-format            # Code formatting rules
├── .gitignore               # Git ignore patterns
├── json_platform_loader.cpp # Main library source
├── platform_config.json     # Default configuration file
├── platform_summary.cpp     # Platform display utility
├── cmake/                   # CMake find modules
│   ├── FindSimGrid.cmake
│   └── FindFSMod.cmake
├── tests/
│   ├── compare_cluster25.cpp   # Comparison test
│   ├── platform_cluster25.cpp  # Reference C++ platform
│   └── platform_cluster25.json # Matching JSON config
└── .github/
    └── workflows/
        └── build.yml        # CI workflow
```

## License

This project is licensed under the **GNU Lesser General Public License v2.1** (LGPL-2.1).

You are free to use, modify, and distribute this software under the terms of the LGPL-2.1 license. See the [LICENSE](LICENSE) file for details.

Copyright (c) 2026. The SWAT Team. All rights reserved.
