/* Copyright (c) 2026. The SWAT Team. All rights reserved.          */

/* This program is free software; you can redistribute it and/or modify it
 * under the terms of the license (GNU LGPL) which comes with this package. */

// Checks what the JSON loader builds, and the errors it raises on invalid configurations.
//   loader_test metadata          loads PLATFORM_CONFIG and checks the metadata of tests/metadata/valid.json
//   loader_test gateway           loads PLATFORM_CONFIG and checks the routes of tests/gateway/valid.json
//   loader_test error <substring> expects loading PLATFORM_CONFIG to fail with a message containing <substring>

#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <simgrid/kernel/routing/NetPoint.hpp>
#include <simgrid/s4u.hpp>

namespace sg4 = simgrid::s4u;

extern "C" void load_platform(const sg4::Engine& e);

static int failures = 0;

static void expect_property(const std::string& what, const char* actual, const char* expected)
{
  const bool ok = (actual == nullptr || expected == nullptr) ? actual == expected : std::strcmp(actual, expected) == 0;
  if (!ok) {
    std::cerr << "FAIL: " << what << " is " << (actual ? actual : "<unset>") << ", expected "
              << (expected ? expected : "<unset>") << "\n";
    failures++;
  }
}

static void expect_route(const sg4::Engine& e, const std::string& src, const std::string& dst,
                         const std::vector<std::string>& expected_links, double expected_latency)
{
  std::vector<sg4::Link*> links;
  double latency = 0;
  e.host_by_name(src)->route_to(e.host_by_name(dst), links, &latency);
  std::vector<std::string> names;
  for (const auto* link : links)
    names.push_back(link->get_name());
  if (names != expected_links || std::abs(latency - expected_latency) > 1e-9) {
    std::cerr << "FAIL: route " << src << " -> " << dst << " (" << latency << " s):";
    for (const auto& name : names)
      std::cerr << " " << name;
    std::cerr << "\n";
    failures++;
  }
}

static int check_gateway(const sg4::Engine& e)
{
  // Leaving a facility crosses the links of the route to its gateway zone, in both directions
  expect_route(e, "a-0", "b-1",
               {"a-0_LinkUP", "A_compute_backbone", "A_compute_pfs", "A_wan_access", "A_B", "B_wan_access",
                "B_compute_pfs", "B_compute_backbone", "b-1_LinkDOWN"},
               0.046);
  expect_route(e, "b-1", "a-0",
               {"b-1_LinkUP", "B_compute_backbone", "B_compute_pfs", "B_wan_access", "A_B", "A_wan_access",
                "A_compute_pfs", "A_compute_backbone", "a-0_LinkDOWN"},
               0.046);
  expect_route(e, "A_pfs_server", "B_pfs_server", {"A_wan_access", "A_B", "B_wan_access"}, 0.032);
  // Routes within a facility do not go through the gateway zone
  expect_route(e, "a-0", "A_pfs_server", {"a-0_LinkUP", "A_compute_backbone", "A_compute_pfs"}, 0.007);
  if (e.netzone_by_name_or_null("A")->get_gateway()->get_name() != "A_router") {
    std::cerr << "FAIL: the gateway of A is not A_router\n";
    failures++;
  }

  if (failures == 0)
    std::cout << "Routes between facilities cross the links to their gateway zones\n";
  return failures == 0 ? 0 : 1;
}

static int check_metadata(const sg4::Engine& e)
{
  for (const auto* name : {"big-0", "big-1"})
    expect_property(std::string(name) + " mem", e.host_by_name(name)->get_property("mem"), "256GB");
  expect_property("plain-0 mem", e.host_by_name("plain-0")->get_property("mem"), nullptr);
  expect_property("pfs_server mem", e.host_by_name("pfs_server")->get_property("mem"), "64GB");

  const auto* big = e.netzone_by_name_or_null("big");
  expect_property("big memory_amount_in_gb", big->get_property("memory_amount_in_gb"), "256");
  expect_property("big site", big->get_property("site"), "site");
  expect_property("plain site", e.netzone_by_name_or_null("plain")->get_property("site"), nullptr);

  if (failures == 0)
    std::cout << "Host memory and cluster properties are set as configured\n";
  return failures == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
  sg4::Engine e(&argc, argv);
  const std::string mode = argc > 1 ? argv[1] : "";

  if (mode == "metadata") {
    load_platform(e);
    return check_metadata(e);
  }

  if (mode == "gateway") {
    load_platform(e);
    return check_gateway(e);
  }

  if (mode == "error" && argc > 2) {
    try {
      load_platform(e);
    } catch (const std::exception& ex) {
      if (std::string(ex.what()).find(argv[2]) != std::string::npos) {
        std::cout << "Rejected as expected: " << ex.what() << "\n";
        return 0;
      }
      std::cerr << "FAIL: unexpected error: " << ex.what() << "\n";
      return 1;
    }
    std::cerr << "FAIL: the platform was accepted\n";
    return 1;
  }

  std::cerr << "Usage: " << argv[0] << " metadata | gateway | error <expected message substring>\n";
  return 2;
}
