/**
 * SPACESIM!
 * N-body physics solver
 *
 * This module implements the N-body physics solver for simulating
 * gravitational interactions between bodies in space.
 *
 * @author The glitched engineers
 */

#include "solver.h"

#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

// Gravitational constant, in m^3 kg^-1 s^-2
constexpr double kG = 6.67430e-11;

OrbitalSim* CreateOrbitalSim(uint32_t num_bodies, double initial_time) {
  OrbitalSim* sim = new OrbitalSim;

  sim->num_bodies = num_bodies;
  sim->bodies = new Body[num_bodies];

  sim->time = initial_time;

  return sim;
}

/**
 * @brief Extracts the ephemeris time from a CSV filename
 *
 * Parses the filename (last path component) in the format
 * YYYY-MM-DD_HH-MM-SS.csv to extract the simulation epoch time.
 *
 * @param filepath Path to the file (may contain relative or absolute path
 *                 components)
 *
 * @return Unix epoch timestamp in seconds for the parsed time, or 0.0 if
 *         parsing fails
 */
static double ExtractEphemerisTimeFromFilepath(const char* filepath) {
  // Extract only the last path component (filename)
  std::string filepath_str(filepath);
  size_t last_sep = filepath_str.find_last_of("/\\");
  std::string filename = (last_sep != std::string::npos)
                             ? filepath_str.substr(last_sep + 1)
                             : filepath_str;

  // Parse the time from the filename (expected format: YYYY-MM-DD_HH-MM-SS.csv)
  std::tm tm_info = {};
  std::istringstream ss(filename);
  ss >> std::get_time(&tm_info, "%Y-%m-%d_%H-%M-%S");

  if (ss.fail()) return 0.0;  // Default to epoch if parsing fails

  // Ephemeris timestamps are UTC, so convert without applying the local
  // timezone
#if defined(_WIN32)
  time_t time = _mkgmtime(&tm_info);
#else
  time_t time = timegm(&tm_info);
#endif

  return static_cast<double>(time);
}

OrbitalSim* CreateOrbitalSimFromFile(const char* filepath) {
  // Open CSV file
  std::ifstream file(filepath);
  if (!file.is_open()) return nullptr;

  // Load CSV file
  std::vector<Body> bodies;
  std::string line;
  bool is_header_line = true;

  while (std::getline(file, line)) {
    // Skip empty lines
    if (line.empty() || line.find_first_not_of(" \t\r\n") == std::string::npos)
      continue;

    // Skip header line
    if (is_header_line) {
      is_header_line = false;
      continue;
    }

    std::stringstream ss(line);
    std::string token;
    std::vector<std::string> fields;  // C++ vector to hold the split fields

    // Split by comma
    while (std::getline(ss, token, ',')) {
      // Remove leading/trailing whitespace
      token.erase(0, token.find_first_not_of(" \t"));
      token.erase(token.find_last_not_of(" \t\r\n") + 1);
      fields.push_back(token);
    }

    // We expect at least 9 fields (name + mass + mean radius + 3 position +
    // 3 velocity)
    if (fields.size() < 9) continue;

    Body body;
    try {
      // Name
      // fields[0] ignored for simulation

      // Mass (kg)
      body.mass = std::stod(fields[1]);

      // Mean radius (convert from km to m)
      body.mean_radius = 1000 * std::stod(fields[2]);

      // Position (convert from km to m)
      body.position[0] = 1000 * std::stod(fields[3]);
      body.position[1] = 1000 * std::stod(fields[4]);
      body.position[2] = 1000 * std::stod(fields[5]);

      // Velocity (convert from km/s to m/s)
      body.velocity[0] = 1000 * std::stod(fields[6]);
      body.velocity[1] = 1000 * std::stod(fields[7]);
      body.velocity[2] = 1000 * std::stod(fields[8]);

      bodies.push_back(body);
    } catch (const std::exception& e) {
      continue;
    }
  }

  file.close();

  // Fail if no valid body rows were parsed
  if (bodies.empty()) return nullptr;

  // Extract initial time from file path
  double initial_time = ExtractEphemerisTimeFromFilepath(filepath);

  // Create and populate simulation structure
  OrbitalSim* sim = CreateOrbitalSim(bodies.size(), initial_time);

  for (uint32_t i = 0; i < bodies.size(); ++i) sim->bodies[i] = bodies[i];

  return sim;
}

void DestroyOrbitalSim(OrbitalSim* sim) {
  delete[] sim->bodies;

  delete sim;
}

void SimulateOrbitalSimStep(OrbitalSim* sim, double time_step) {
  // ---------------------------------------------------------------------
  // START HERE.
  //
  // The integrator written by the glitched engineers is reproduced below,
  // commented out. It is commented out on purpose: as shipped, this function
  // only advances the clock, so the bodies stay frozen on screen. That is the
  // expected behaviour of a freshly cloned repository, not a broken renderer.
  //
  // Uncomment it, work out what it does wrong, and fix it. Every defect in it
  // is intentional; document each one in ENTREGA.md.
  //
  // Heads up: as written it is also far too slow to run on the full ephemeris
  // file, so do not be surprised if the visualizer freezes the moment you
  // uncomment it. Understanding why is part of the exercise.
  // ---------------------------------------------------------------------

  // uint32_t N = sim->num_bodies;
  // Body *bodies = sim->bodies;

  // for (uint32_t i = 0; i < N; i++)
  // {
  //     Body *body_this = &sim->bodies[i];

  //     float acceleration[3] = {0, 0, 0};

  //     for (uint32_t j = 0; j < N; j++)
  //     {
  //         for (uint32_t k = 0; k < N; k++)
  //         {
  //             if (j == k)
  //                 continue;

  //             float dx = bodies[j].position[0] - bodies[k].position[0];
  //             float dy = bodies[j].position[1] - bodies[k].position[1];
  //             float dz = bodies[j].position[2] - bodies[k].position[2];

  //             float r2 = dx * dx + dy * dy + dz * dz;
  //             float force = kG * (bodies[j].mass * bodies[k].mass) / r2;

  //             float r = sqrtf(r2);
  //             float rx = dx / r;
  //             float ry = dy / r;
  //             float rz = dz / r;

  //             acceleration[0] += force * rx / bodies[j].mass;
  //             acceleration[1] += force * ry / bodies[j].mass;
  //             acceleration[2] += force * rz / bodies[j].mass;

  //             // Numerical integration: Euler's method
  //             body_this->velocity[0] += acceleration[0] * time_step;
  //             body_this->velocity[1] += acceleration[1] * time_step;
  //             body_this->velocity[2] += acceleration[2] * time_step;

  //             body_this->position[0] += body_this->velocity[0] * time_step;
  //             body_this->position[1] += body_this->velocity[1] * time_step;
  //             body_this->position[2] += body_this->velocity[2] * time_step;
  //         }
  //     }
  // }

  sim->time += time_step;
}
