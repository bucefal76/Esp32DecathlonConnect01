#pragma once

#include <stddef.h>
#include <stdint.h>

static const size_t MAX_TREADMILL_DATA_LENGTH = 64;

struct TreadmillFrame {
  uint16_t flags;
  uint8_t raw[MAX_TREADMILL_DATA_LENGTH];
  size_t length;
  size_t trailingOffset;

  bool hasInstantaneousSpeed;
  uint16_t instantaneousSpeed;
  bool hasAverageSpeed;
  uint16_t averageSpeed;
  bool hasTotalDistance;
  uint32_t totalDistance;
  bool hasInclinationAndRamp;
  int16_t inclination;
  int16_t rampAngle;
  bool hasElevationGain;
  uint16_t positiveElevationGain;
  uint16_t negativeElevationGain;
  bool hasInstantaneousPace;
  uint8_t instantaneousPace;
  bool hasAveragePace;
  uint8_t averagePace;
  bool hasEnergy;
  uint16_t totalEnergy;
  uint16_t energyPerHour;
  uint8_t energyPerMinute;
  bool hasHeartRate;
  uint8_t heartRate;
  bool hasMetabolicEquivalent;
  uint8_t metabolicEquivalent;
  bool hasElapsedTime;
  uint16_t elapsedTime;
  bool hasRemainingTime;
  uint16_t remainingTime;
  bool hasForceAndPower;
  uint16_t forceOnBelt;
  int16_t powerOutput;
};

struct RscMeasurement {
  uint16_t speed;
  uint32_t distance;
  bool speedAvailable;
  bool distanceAvailable;
  uint8_t payload[8];
  size_t length;
};

class TreadmillModel {
 public:
  TreadmillModel();

  bool ingestFtmsPacket(const uint8_t* data, size_t length);
  const TreadmillFrame& latestFrame() const;
  const RscMeasurement& rscMeasurement() const;
  bool shouldNotifyRsc() const;

 private:
  TreadmillFrame frame_;
  RscMeasurement rscMeasurement_;
  bool shouldNotifyRsc_;

  void parseFrame(const uint8_t* data, size_t length);
  void updateRscMeasurement(const uint8_t* data, size_t length);
};
