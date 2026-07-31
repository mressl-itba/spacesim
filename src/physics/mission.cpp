/**
 * SPACESIM!
 * Mission management for space simulation
 *
 * This module is the pilot and the instruments: it decides how far the solver
 * advances on every step, fires the engine, measures whatever you need to
 * measure, and decides when the simulation is over. It does not integrate
 * anything -- that is physics/solver's job.
 *
 * As shipped it does the simplest useful thing: coast for eighteen days with a
 * fixed time step and no manoeuvres, which is exactly the run the validation
 * stage of the README asks for. Everything else is yours to write.
 *
 * @author The glitched engineers
 */

#include "mission.h"

// Seconds to advance on every solver step.
//
// This value is an arbitrary starting point, not a recommendation: choosing it
// (and justifying the choice with measurements) is part of the assignment. It
// does not have to stay constant either -- PerformMissionStep is called before
// every step, so it can return a different number each time.
static const double kTimeStep = 60.0;

// How long the mission runs, in seconds.
//
// Eighteen days takes the simulation from the epoch of the ephemerides to just
// past the total solar eclipse of 2027-08-02, which is what the validation
// stage compares against. A mission that manoeuvres will want its own ending
// condition instead.
static const double kMissionDuration = 18.0 * 86400.0;

// Simulation time at which the mission started, in seconds (UNIX epoch)
static double mission_start_time = 0.0;

void LoadMission(OrbitalSim* sim) {
  // sim->time already holds the epoch of the ephemerides file, so this is the
  // place to remember when the mission started. Everything else the mission
  // needs to keep between steps -- accumulated delta-v, whether a burn has
  // already happened, the closest approach seen so far -- can live alongside
  // mission_start_time above.
  mission_start_time = sim->time;
}

void UnloadMission(OrbitalSim* sim) {
  // Release anything LoadMission allocated, and print the mission summary:
  // this is the last chance to report what the run measured.
}

MissionStep PerformMissionStep(OrbitalSim* sim) {
  MissionStep step;

  // Elapsed mission time, in seconds. Compare against this (and not against
  // sim->time, which counts from 1970) to schedule anything.
  double elapsed = sim->time - mission_start_time;

  // ---------------------------------------------------------------------
  // 1. Manoeuvres.
  //
  // A burn is an instantaneous change of velocity: add a vector to
  // sim->bodies[kStarship].velocity, leaving the position untouched. The hard
  // part is not the code, it is deciding *when* to burn and in which
  // direction -- see the mission section of the README.
  //
  // 2. Measurements.
  //
  // Whatever the verification and validation stages need: the Sun-Moon angle
  // seen from the Earth, the distance to the Moon, how far the answer moves
  // when the time step is halved. Anything measured here can be printed from
  // UnloadMission.
  // ---------------------------------------------------------------------

  // How far the solver advances next. Returning a smaller step near the Earth
  // and the Moon and a larger one during the cruise buys accuracy where it
  // matters without paying for it along the whole trajectory.
  step.time_step = kTimeStep;

  // Whether the mission is over. sim_headless stops as soon as this is true;
  // sim_visualizer ignores it and keeps flying, so keep returning a positive
  // time_step either way.
  step.mission_ended = elapsed >= kMissionDuration;

  return step;
}
