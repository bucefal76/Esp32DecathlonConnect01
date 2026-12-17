#include "TreadmillModel.h"

#include <string.h>

namespace {

uint16_t readUint16(const uint8_t* data, size_t offset) {
  return data[offset] | (static_cast<uint16_t>(data[offset + 1]) << 8);
}

int16_t readInt16(const uint8_t* data, size_t offset) {
  return static_cast<int16_t>(readUint16(data, offset));
}

uint32_t readUint24(const uint8_t* data, size_t offset) {
  return data[offset] | (static_cast<uint32_t>(data[offset + 1]) << 8) |
         (static_cast<uint32_t>(data[offset + 2]) << 16);
}

bool hasBytes(size_t offset, size_t count, size_t length) {
  return offset + count <= length;
}

}  // namespace

TreadmillModel::TreadmillModel() : shouldNotifyRsc_(false) {
  memset(&frame_, 0, sizeof(frame_));
  memset(&rscMeasurement_, 0, sizeof(rscMeasurement_));
}

bool TreadmillModel::ingestFtmsPacket(const uint8_t* data, size_t length) {
  shouldNotifyRsc_ = false;
  if (data == nullptr || length < 2 || length > MAX_TREADMILL_DATA_LENGTH) {
    return false;
  }

  parseFrame(data, length);
  updateRscMeasurement(data, length);
  return true;
}

const TreadmillFrame& TreadmillModel::latestFrame() const {
  return frame_;
}

const RscMeasurement& TreadmillModel::rscMeasurement() const {
  return rscMeasurement_;
}

bool TreadmillModel::shouldNotifyRsc() const {
  return shouldNotifyRsc_;
}

void TreadmillModel::parseFrame(const uint8_t* data, size_t length) {
  memset(&frame_, 0, sizeof(frame_));
  frame_.length = length;
  memcpy(frame_.raw, data, length);
  frame_.flags = readUint16(data, 0);

  size_t offset = 2;
  if ((frame_.flags & (1u << 0)) == 0 && hasBytes(offset, 2, length)) {
    frame_.hasInstantaneousSpeed = true;
    frame_.instantaneousSpeed = readUint16(data, offset);
    offset += 2;
  }

  if ((frame_.flags & (1u << 1)) != 0 && hasBytes(offset, 2, length)) {
    frame_.hasAverageSpeed = true;
    frame_.averageSpeed = readUint16(data, offset);
    offset += 2;
  }

  if ((frame_.flags & (1u << 2)) != 0 && hasBytes(offset, 3, length)) {
    frame_.hasTotalDistance = true;
    frame_.totalDistance = readUint24(data, offset);
    offset += 3;
  }

  if ((frame_.flags & (1u << 3)) != 0 && hasBytes(offset, 4, length)) {
    frame_.hasInclinationAndRamp = true;
    frame_.inclination = readInt16(data, offset);
    offset += 2;
    frame_.rampAngle = readInt16(data, offset);
    offset += 2;
  }

  if ((frame_.flags & (1u << 4)) != 0 && hasBytes(offset, 4, length)) {
    frame_.hasElevationGain = true;
    frame_.positiveElevationGain = readUint16(data, offset);
    offset += 2;
    frame_.negativeElevationGain = readUint16(data, offset);
    offset += 2;
  }

  if ((frame_.flags & (1u << 5)) != 0 && hasBytes(offset, 1, length)) {
    frame_.hasInstantaneousPace = true;
    frame_.instantaneousPace = data[offset++];
  }

  if ((frame_.flags & (1u << 6)) != 0 && hasBytes(offset, 1, length)) {
    frame_.hasAveragePace = true;
    frame_.averagePace = data[offset++];
  }

  if ((frame_.flags & (1u << 7)) != 0 && hasBytes(offset, 5, length)) {
    frame_.hasEnergy = true;
    frame_.totalEnergy = readUint16(data, offset);
    offset += 2;
    frame_.energyPerHour = readUint16(data, offset);
    offset += 2;
    frame_.energyPerMinute = data[offset++];
  }

  if ((frame_.flags & (1u << 8)) != 0 && hasBytes(offset, 1, length)) {
    frame_.hasHeartRate = true;
    frame_.heartRate = data[offset++];
  }

  if ((frame_.flags & (1u << 9)) != 0 && hasBytes(offset, 1, length)) {
    frame_.hasMetabolicEquivalent = true;
    frame_.metabolicEquivalent = data[offset++];
  }

  if ((frame_.flags & (1u << 10)) != 0 && hasBytes(offset, 2, length)) {
    frame_.hasElapsedTime = true;
    frame_.elapsedTime = readUint16(data, offset);
    offset += 2;
  }

  if ((frame_.flags & (1u << 11)) != 0 && hasBytes(offset, 2, length)) {
    frame_.hasRemainingTime = true;
    frame_.remainingTime = readUint16(data, offset);
    offset += 2;
  }

  if ((frame_.flags & (1u << 12)) != 0 && hasBytes(offset, 4, length)) {
    frame_.hasForceAndPower = true;
    frame_.forceOnBelt = readUint16(data, offset);
    offset += 2;
    frame_.powerOutput = readInt16(data, offset);
    offset += 2;
  }

  frame_.trailingOffset = offset;
}

void TreadmillModel::updateRscMeasurement(const uint8_t* data, size_t length) {
  size_t offset = 2;

  if ((frame_.flags & (1u << 0)) == 0) {
    if (!hasBytes(offset, 2, length)) return;

    const uint16_t treadmillSpeed = readUint16(data, offset);
    rscMeasurement_.speed = static_cast<uint16_t>(
        (static_cast<uint32_t>(treadmillSpeed) * 256 + 180) / 360);
    rscMeasurement_.speedAvailable = true;
    offset += 2;
  }

  if ((frame_.flags & (1u << 1)) != 0) {
    if (!hasBytes(offset, 2, length)) return;
    offset += 2;
  }

  if ((frame_.flags & (1u << 2)) != 0) {
    if (!hasBytes(offset, 3, length)) return;
    rscMeasurement_.distance = readUint24(data, offset);
    rscMeasurement_.distanceAvailable = true;
  }

  if (!rscMeasurement_.speedAvailable) return;

  memset(rscMeasurement_.payload, 0, sizeof(rscMeasurement_.payload));
  rscMeasurement_.length = 4;
  if (rscMeasurement_.distanceAvailable) {
    rscMeasurement_.payload[0] |= 1u << 1;
    rscMeasurement_.length += 4;
  }
  if (rscMeasurement_.speed >= 512) {
    rscMeasurement_.payload[0] |= 1u << 2;
  }

  rscMeasurement_.payload[1] =
      static_cast<uint8_t>(rscMeasurement_.speed & 0xFF);
  rscMeasurement_.payload[2] =
      static_cast<uint8_t>(rscMeasurement_.speed >> 8);
  rscMeasurement_.payload[3] = 0;

  if (rscMeasurement_.distanceAvailable) {
    rscMeasurement_.payload[4] =
        static_cast<uint8_t>(rscMeasurement_.distance & 0xFF);
    rscMeasurement_.payload[5] =
        static_cast<uint8_t>((rscMeasurement_.distance >> 8) & 0xFF);
    rscMeasurement_.payload[6] =
        static_cast<uint8_t>((rscMeasurement_.distance >> 16) & 0xFF);
    rscMeasurement_.payload[7] =
        static_cast<uint8_t>((rscMeasurement_.distance >> 24) & 0xFF);
  }

  shouldNotifyRsc_ = true;
}
