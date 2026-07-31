/**
 * SPACESIM!
 * Interactive orbital mechanics simulator
 * Main module
 *
 * @details Real-time visualization of orbital mechanics using ephemeris data,
 *          with an interactive HUD overlay
 * @author The glitched engineers
 */

#include <algorithm>
#include <iostream>

#include "physics/mission.h"
#include "physics/solver.h"
#include "renderer/renderer.h"

// Simulation parameters
constexpr const char* kStartEphemerides =
    "resources/ephemerides/2027-07-16_00-00-00.csv";

/**
 * @brief Update function called each frame to advance the simulation
 *
 * @param sim Pointer to the OrbitalSim structure representing the current
 *            state of the simulation
 * @param dt Time elapsed since the last frame (in seconds)
 */
static void OnScreenFrame(OrbitalSim* sim, double dt) {
  // Update simulation state. Unlike the headless simulator, this one ignores
  // the end of the mission and keeps simulating, so that the trajectory can
  // still be explored afterwards.
  double t = 0.0;
  while (t < dt) {
    MissionStep step = PerformMissionStep(sim);

    // A mission that stops asking for time would stall this loop
    if (step.time_step <= 0.0) break;

    double time_step = std::min(step.time_step, dt - t);
    SimulateOrbitalSimStep(sim, time_step);

    t += time_step;
  }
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

  // Start rendering loop with the simulation state and frame update callback
  RenderOrbitalSim(sim, OnScreenFrame);

  // Clean up simulation resources after mission completion
  UnloadMission(sim);

  DestroyOrbitalSim(sim);

  return 0;
}
