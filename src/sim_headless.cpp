/**
 * SPACESIM!
 * Headless orbital mechanics simulator
 * Main module
 *
 * @details Command-line simulation of orbital mechanics without visualization
 * @author The glitched engineers
 */

#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>

#include "physics/mission.h"
#include "physics/solver.h"

// Simulation parameters
constexpr const char* kStartEphemerides =
    "resources/ephemerides/2027-07-16_00-00-00.csv";

// Display names of the named bodies, indexed by BodyIndex
constexpr const char* kBodyNames[kNamedBodyCount] = {
    "the Starship", "the Sun", "Mercury", "Venus",   "the Earth", "Mars",
    "Jupiter",      "Saturn",  "Uranus",  "Neptune", "the Moon"};

/**
 * @brief Checks whether the ship (body 0) is in contact with any other named
 * body.
 *
 * The check samples the current state only: with a large time step the ship
 * can cross a body between two steps without ever being inside it at a
 * sampled instant, and no contact is detected.
 *
 * @param sim Pointer to the OrbitalSim structure containing the simulation
 * data.
 *
 * @return The BodyIndex of the contacted body, or -1 if there is no contact.
 */
static int DetectShipCollision(const OrbitalSim* sim) {
  uint32_t last = sim->num_bodies < kNamedBodyCount ? sim->num_bodies
                                                    : (uint32_t)kNamedBodyCount;
  for (uint32_t i = 1; i < last; i++) {
    double dx = (double)sim->bodies[kStarship].position[0] -
                (double)sim->bodies[i].position[0];
    double dy = (double)sim->bodies[kStarship].position[1] -
                (double)sim->bodies[i].position[1];
    double dz = (double)sim->bodies[kStarship].position[2] -
                (double)sim->bodies[i].position[2];
    double radius = sim->bodies[i].mean_radius;
    if (dx * dx + dy * dy + dz * dz < radius * radius) return (int)i;
  }
  return -1;
}

/**
 * @brief Main entry point of the application
 */
int main(int argc, char* argv[]) {
  // Initialize mission state
  OrbitalSim* sim = CreateOrbitalSimFromFile(kStartEphemerides);
  if (!sim) {
    std::cerr << "error: Failed to load solar system ephemeris data file: "
              << kStartEphemerides << std::endl;

    exit(1);
  }

  LoadMission(sim);

  // Update simulation state until the mission reports completion
  auto wall_clock_start = std::chrono::steady_clock::now();
  double start_time = sim->time;
  uint64_t steps = 0;

  while (true) {
    MissionStep step = PerformMissionStep(sim);

    // Contact between the ship and a body ends the simulation, whatever the
    // mission logic says: there is no flying away from this one
    int collided_body = DetectShipCollision(sim);
    if (collided_body >= 0) {
      time_t sim_time = (time_t)sim->time;
      char stamp[32];
      std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S",
                    std::gmtime(&sim_time));
      std::cout << "MISSION FINISHED: the Starship collided with "
                << kBodyNames[collided_body] << ", " << stamp << " UTC"
                << std::endl;
      break;
    }

    if (step.mission_ended) break;

    SimulateOrbitalSimStep(sim, step.time_step);

    steps++;
  }

  std::chrono::duration<double> wall_clock_elapsed =
      std::chrono::steady_clock::now() - wall_clock_start;

  std::cout << "Simulated " << (sim->time - start_time) / 86400.0 << " days in "
            << steps << " steps over " << sim->num_bodies << " bodies, in "
            << wall_clock_elapsed.count() << " s of wall clock time"
            << std::endl;

  // Clean up simulation resources after mission completion
  UnloadMission(sim);

  DestroyOrbitalSim(sim);

  return 0;
}
