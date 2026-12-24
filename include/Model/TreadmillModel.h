#pragma once

#include <stddef.h>
#include <stdint.h>

#include "Settings.hpp"

/** Largest FTMS Treadmill Data packet the model accepts. */
static const size_t MAX_TREADMILL_DATA_LENGTH = 64;

/** Decoded FTMS Treadmill Data packet and its original bytes. */
struct TreadmillFrame {
  uint16_t flags;  ///< FTMS flags word describing fields present in the packet.
  uint8_t raw[MAX_TREADMILL_DATA_LENGTH];  ///< Original packet bytes.
  size_t length;  ///< Number of valid bytes in raw.
  size_t trailingOffset;  ///< Offset of the first byte not decoded by this model.

  bool hasInstantaneousSpeed;  ///< Whether instantaneousSpeed is present.
  uint16_t instantaneousSpeed;  ///< Instantaneous speed in 0.01 km/h units.
  bool hasAverageSpeed;  ///< Whether averageSpeed is present.
  uint16_t averageSpeed;  ///< Average speed in 0.01 km/h units.
  bool hasTotalDistance;  ///< Whether totalDistance is present.
  uint32_t totalDistance;  ///< Total distance in metres.
  bool hasInclinationAndRamp;  ///< Whether inclination and rampAngle are present.
  int16_t inclination;  ///< Inclination in 0.1 percent units.
  int16_t rampAngle;  ///< Ramp angle in 0.1 degree units.
  bool hasElevationGain;  ///< Whether elevation gain values are present.
  uint16_t positiveElevationGain;  ///< Positive elevation gain in 0.1 metre units.
  uint16_t negativeElevationGain;  ///< Negative elevation gain in 0.1 metre units.
  bool hasInstantaneousPace;  ///< Whether instantaneousPace is present.
  uint8_t instantaneousPace;  ///< Instantaneous pace in seconds per kilometre.
  bool hasAveragePace;  ///< Whether averagePace is present.
  uint8_t averagePace;  ///< Average pace in seconds per kilometre.
  bool hasEnergy;  ///< Whether energy values are present.
  uint16_t totalEnergy;  ///< Total energy in kilocalories.
  uint16_t energyPerHour;  ///< Energy expenditure in kilocalories per hour.
  uint8_t energyPerMinute;  ///< Energy expenditure in kilocalories per minute.
  bool hasHeartRate;  ///< Whether heartRate is present.
  uint8_t heartRate;  ///< Heart rate in beats per minute.
  bool hasMetabolicEquivalent;  ///< Whether metabolicEquivalent is present.
  uint8_t metabolicEquivalent;  ///< Metabolic equivalent in 0.1 MET units.
  bool hasElapsedTime;  ///< Whether elapsedTime is present.
  uint16_t elapsedTime;  ///< Elapsed time in seconds.
  bool hasRemainingTime;  ///< Whether remainingTime is present.
  uint16_t remainingTime;  ///< Remaining time in seconds.
  bool hasForceAndPower;  ///< Whether forceOnBelt and powerOutput are present.
  uint16_t forceOnBelt;  ///< Force on the belt in newtons.
  int16_t powerOutput;  ///< Power output in watts.
};

#ifndef AMAZFIT_SUPPORT
/** RSC Measurement values and encoded BLE notification payload. */
struct RscMeasurement {
  uint16_t speed;  ///< Speed in 1/256 metres-per-second units.
  uint32_t distance;  ///< Distance in metres.
  bool speedAvailable;  ///< Whether speed contains a usable value.
  bool distanceAvailable;  ///< Whether distance is included in the payload.
  uint8_t payload[8];  ///< Encoded RSC Measurement characteristic value.
  size_t length;  ///< Number of valid bytes in payload.
};
#endif

#ifdef AMAZFIT_SUPPORT
/** Cycling Power Measurement values and encoded BLE notification payload. */
struct CpsMeasurement {
  int16_t powerOutput;  ///< Instantaneous power in watts.
  uint8_t payload[4];   ///< Encoded Cycling Power Measurement characteristic value.
  size_t length;        ///< Number of valid bytes in payload.
};
#endif

/**
 * Decodes FTMS treadmill packets and prepares corresponding RSC measurements.
 *
 * The latest decoded frame and measurement remain available until the next
 * packet is ingested.
 */
class TreadmillModel {
 public:
  /** Creates a model with empty frame and measurement state. */
  TreadmillModel();

  /**
   * Decodes a treadmill packet and updates the RSC measurement.
   * @param data Pointer to the packet bytes.
   * @param length Number of bytes in the packet.
   * @return True when the packet has a valid pointer and supported length.
   */
  bool ingestFtmsPacket(const uint8_t* data, size_t length);
  /** Returns the most recently decoded FTMS frame. */
  const TreadmillFrame& latestFrame() const;
#ifndef AMAZFIT_SUPPORT
  /** Returns the most recently prepared RSC Measurement. */
  const RscMeasurement& rscMeasurement() const;
  /** Indicates whether the latest valid packet produced an RSC notification. */
  bool shouldNotifyRsc() const;
#endif
#ifdef AMAZFIT_SUPPORT
  /** Returns the most recently prepared Cycling Power Measurement. */
  const CpsMeasurement& cpsMeasurement() const;
  /** Indicates whether the latest valid packet produced a CPS notification. */
  bool shouldNotifyCps() const;
#endif

 private:
  TreadmillFrame m_Frame;  ///< Most recently decoded treadmill packet.
#ifndef AMAZFIT_SUPPORT
  RscMeasurement m_RscMeasurement;  ///< Latest converted RSC measurement.
  bool m_ShouldNotifyRsc;  ///< Whether the current packet produced an RSC value.
#endif
#ifdef AMAZFIT_SUPPORT
  CpsMeasurement m_CpsMeasurement;  ///< Latest converted CPS measurement.
  bool m_ShouldNotifyCps;           ///< Whether the packet produced a CPS value.
#endif

  /**
   * Decodes supported FTMS fields into m_Frame.
   * @param data Pointer to the packet bytes.
   * @param length Number of bytes in the packet.
   */
  void parseFrame(const uint8_t* data, size_t length);
  /**
   * Converts FTMS speed and distance fields into an RSC payload.
   * @param data Pointer to the packet bytes.
   * @param length Number of bytes in the packet.
   */
#ifndef AMAZFIT_SUPPORT
  void updateRscMeasurement(const uint8_t* data, size_t length);
#endif
#ifdef AMAZFIT_SUPPORT
  /**
   * Converts FTMS force/power fields into a Cycling Power payload.
   * @param data Pointer to the packet bytes.
   * @param length Number of bytes in the packet.
   */
  void updateCpsMeasurement(const uint8_t* data, size_t length);
#endif
};
