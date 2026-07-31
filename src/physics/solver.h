/**
 * SPACESIM!
 * N-body physics solver
 *
 * @author The glitched engineers
 */

#ifndef ORBITAL_SOLVER_H_
#define ORBITAL_SOLVER_H_

#include <cstdint>

/**
 * @brief Structure representing a celestial body in the simulation
 */
struct Body {
  float mass;         // Mass in kilograms
  float mean_radius;  // Mean radius in meters (for visualization)

  float position[3];  // Position in meters (x, y, z)
  float velocity[3];  // Velocity in meters per second (vx, vy, vz)
};

/**
 * @brief Indices of the named bodies within OrbitalSim::bodies
 *
 * Bodies keep the row order of the ephemerides CSV, and every file uses the
 * same order, so these indices identify the same body in the simulation and in
 * any reference ephemerides you load to compare against. Note that the Moon
 * comes after the eight planets, at index 10, not next to the Earth.
 *
 * Prefer these names over bare numbers: `sim->bodies[kMoon]` says what it means
 * and `sim->bodies[10]` does not.
 */
enum BodyIndex : uint32_t {
  kStarship = 0,
  kSun = 1,
  kMercury = 2,
  kVenus = 3,
  kEarth = 4,
  kMars = 5,
  kJupiter = 6,
  kSaturn = 7,
  kUranus = 8,
  kNeptune = 9,
  kMoon = 10,

  kNamedBodyCount = 11,  // Everything from here on is an asteroid
};

/**
 * @brief Structure representing the state of the N-body simulation
 *
 * Body ordering contract: bodies keep the row order of the ephemerides CSV,
 * as listed in BodyIndex above, followed by the asteroids at indices
 * kNamedBodyCount and up.
 *
 * The renderer relies on this ordering and on the field names of Body and
 * OrbitalSim, so keep both stable. You may change the field types (for
 * example, the floating point precision of the state vectors) and you may
 * widen the time_step parameters below, but do not rename or reorder fields
 * and do not remove any of the functions declared in this header.
 */
struct OrbitalSim {
  uint32_t num_bodies;  // Number of bodies in the simulation
  Body* bodies;         // Dynamically allocated array of bodies

  double time;  // Current simulation time in seconds (UNIX epoch)
};

/**
 * @brief Initializes the OrbitalSim structure with the specified number of
 *        bodies
 *
 * @param num_bodies The number of bodies to allocate in the simulation
 * @param initial_time The initial simulation time in seconds (UNIX epoch)
 *
 * @return Pointer to the initialized OrbitalSim structure
 */
OrbitalSim* CreateOrbitalSim(uint32_t num_bodies, double initial_time);

/**
 * @brief Initializes the OrbitalSim structure by loading body data from a CSV
 *        file
 *
 * The simulation epoch is taken from the file name, which must follow the
 * format YYYY-MM-DD_HH-MM-SS.csv and is interpreted as UTC.
 *
 * Expected CSV format (header required, values are parsed by column position):
 * name,mass_kg,mean_radius_km,position_x_km,position_y_km,position_z_km,velocity_x_km_s,velocity_y_km_s,velocity_z_km_s
 *
 * Example:
 * Sun,1.98841e+30,6.965000e+05,0.0,0.0,0.0,0.0,0.0,0.0
 * Earth,5.97219e+24,6.371000e+03,149600000.0,0.0,0.0,0.0,29.78,0.0
 *
 * @param filename Path to the file containing body data
 *
 * @return Pointer to the initialized OrbitalSim structure, or nullptr if the
 *         file cannot be opened or contains no valid body rows
 */
OrbitalSim* CreateOrbitalSimFromFile(const char* filename);

/**
 * @brief Frees the resources allocated for the OrbitalSim structure
 *
 * @param sim Pointer to the OrbitalSim structure to destroy
 */
void DestroyOrbitalSim(OrbitalSim* sim);

/**
 * @brief Simulates a single time step of the N-body physics simulation
 *
 * @param sim Pointer to the OrbitalSim structure containing the bodies and
 *            their properties
 * @param time_step The time step to simulate, in seconds
 */
void SimulateOrbitalSimStep(OrbitalSim* sim, double time_step);

#endif  // ORBITAL_SOLVER_H_
