/**
 * SPACESIM!
 * Mission management for space simulation
 *
 * @author The glitched engineers
 */

#ifndef MISSION_H_
#define MISSION_H_

#include "solver.h"

/**
 * @brief Initializes the mission state for the given orbital simulation.
 *
 * Called once, after the simulation has been loaded and before the first
 * mission step. The simulation clock (sim->time) already holds the epoch of
 * the ephemerides file, so this is the place to record the mission start time.
 *
 * @param sim Pointer to the OrbitalSim instance for which to initialize the
 *            mission.
 */
void LoadMission(OrbitalSim* sim);

/**
 * @brief Unloads any resources associated with the mission state for the given
 *        orbital simulation.
 *
 * @param sim Pointer to the OrbitalSim instance for which to unload the
 *            mission.
 */
void UnloadMission(OrbitalSim* sim);

/**
 * @brief Outcome of a single mission step
 *
 * The two fields answer independent questions and both are always valid: how
 * far the solver should advance next, and whether the mission has already met
 * its objectives. A finished mission still has to report a usable time step,
 * because the interactive simulator keeps flying afterwards.
 */
struct MissionStep {
  double time_step;    // Seconds to advance on the next solver step
  bool mission_ended;  // Whether the mission has already finished
};

/**
 * @brief Performs a single step of the mission, updating the state of the
 *        orbital simulation accordingly.
 *
 * This is where the mission is driven from: apply manoeuvres, log telemetry,
 * compare against reference ephemerides, and choose how far the solver should
 * advance next. Returning a smaller time step near the Earth and the Moon and
 * a larger one during the cruise phase is the intended way to control accuracy
 * without paying for it during the whole trajectory.
 *
 * The two simulators treat a finished mission differently: sim_headless stops
 * and reports, while sim_visualizer ignores it and keeps simulating so the
 * trajectory can still be explored. Keep returning a positive time_step either
 * way.
 *
 * @param sim Pointer to the OrbitalSim instance for which to perform the
 *            mission step.
 *
 * @return The time step for the next simulation update and whether the mission
 *         is already over. This return value — and not a constant in the main
 *         modules — is what decides how long the simulation runs.
 */
MissionStep PerformMissionStep(OrbitalSim* sim);

#endif  // MISSION_H_
