#include "Model/TreadmillModel.h"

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

TreadmillModel::TreadmillModel() {
#ifndef AMAZFIT_SUPPORT
  m_ShouldNotifyRsc = false;
#endif
#ifdef AMAZFIT_SUPPORT
  m_ShouldNotifyCps = false;
#endif
  memset(&m_Frame, 0, sizeof(m_Frame));
#ifndef AMAZFIT_SUPPORT
  memset(&m_RscMeasurement, 0, sizeof(m_RscMeasurement));
#endif
#ifdef AMAZFIT_SUPPORT
  memset(&m_CpsMeasurement, 0, sizeof(m_CpsMeasurement));
#endif
}

bool TreadmillModel::ingestFtmsPacket(const uint8_t* data, size_t length) {
#ifndef AMAZFIT_SUPPORT
  m_ShouldNotifyRsc = false;
#endif
#ifdef AMAZFIT_SUPPORT
  m_ShouldNotifyCps = false;
#endif
  if (data == nullptr || length < 2 || length > MAX_TREADMILL_DATA_LENGTH) {
    return false;
  }

  parseFrame(data, length);
#ifndef AMAZFIT_SUPPORT
  updateRscMeasurement(data, length);
#else
  updateCpsMeasurement(data, length);
#endif
  return true;
}

const TreadmillFrame& TreadmillModel::latestFrame() const {
  return m_Frame;
}

#ifndef AMAZFIT_SUPPORT
const RscMeasurement& TreadmillModel::rscMeasurement() const {
  return m_RscMeasurement;
}

bool TreadmillModel::shouldNotifyRsc() const {
  return m_ShouldNotifyRsc;
}
#endif

#ifdef AMAZFIT_SUPPORT
const CpsMeasurement& TreadmillModel::cpsMeasurement() const {
  return m_CpsMeasurement;
}

bool TreadmillModel::shouldNotifyCps() const {
  return m_ShouldNotifyCps;
}
#endif

void TreadmillModel::parseFrame(const uint8_t* data, size_t length) {
  memset(&m_Frame, 0, sizeof(m_Frame));
  m_Frame.length = length;
  memcpy(m_Frame.raw, data, length);
  m_Frame.flags = readUint16(data, 0);

  size_t offset = 2;
  if ((m_Frame.flags & (1u << 0)) == 0 && hasBytes(offset, 2, length)) {
    m_Frame.hasInstantaneousSpeed = true;
    m_Frame.instantaneousSpeed = readUint16(data, offset);
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 1)) != 0 && hasBytes(offset, 2, length)) {
    m_Frame.hasAverageSpeed = true;
    m_Frame.averageSpeed = readUint16(data, offset);
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 2)) != 0 && hasBytes(offset, 3, length)) {
    m_Frame.hasTotalDistance = true;
    m_Frame.totalDistance = readUint24(data, offset);
    offset += 3;
  }

  if ((m_Frame.flags & (1u << 3)) != 0 && hasBytes(offset, 4, length)) {
    m_Frame.hasInclinationAndRamp = true;
    m_Frame.inclination = readInt16(data, offset);
    offset += 2;
    m_Frame.rampAngle = readInt16(data, offset);
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 4)) != 0 && hasBytes(offset, 4, length)) {
    m_Frame.hasElevationGain = true;
    m_Frame.positiveElevationGain = readUint16(data, offset);
    offset += 2;
    m_Frame.negativeElevationGain = readUint16(data, offset);
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 5)) != 0 && hasBytes(offset, 1, length)) {
    m_Frame.hasInstantaneousPace = true;
    m_Frame.instantaneousPace = data[offset++];
  }

  if ((m_Frame.flags & (1u << 6)) != 0 && hasBytes(offset, 1, length)) {
    m_Frame.hasAveragePace = true;
    m_Frame.averagePace = data[offset++];
  }

  if ((m_Frame.flags & (1u << 7)) != 0 && hasBytes(offset, 5, length)) {
    m_Frame.hasEnergy = true;
    m_Frame.totalEnergy = readUint16(data, offset);
    offset += 2;
    m_Frame.energyPerHour = readUint16(data, offset);
    offset += 2;
    m_Frame.energyPerMinute = data[offset++];
  }

  if ((m_Frame.flags & (1u << 8)) != 0 && hasBytes(offset, 1, length)) {
    m_Frame.hasHeartRate = true;
    m_Frame.heartRate = data[offset++];
  }

  if ((m_Frame.flags & (1u << 9)) != 0 && hasBytes(offset, 1, length)) {
    m_Frame.hasMetabolicEquivalent = true;
    m_Frame.metabolicEquivalent = data[offset++];
  }

  if ((m_Frame.flags & (1u << 10)) != 0 && hasBytes(offset, 2, length)) {
    m_Frame.hasElapsedTime = true;
    m_Frame.elapsedTime = readUint16(data, offset);
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 11)) != 0 && hasBytes(offset, 2, length)) {
    m_Frame.hasRemainingTime = true;
    m_Frame.remainingTime = readUint16(data, offset);
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 12)) != 0 && hasBytes(offset, 4, length)) {
    m_Frame.hasForceAndPower = true;
    m_Frame.forceOnBelt = readUint16(data, offset);
    offset += 2;
    m_Frame.powerOutput = readInt16(data, offset);
    offset += 2;
  }

  m_Frame.trailingOffset = offset;
}

#ifndef AMAZFIT_SUPPORT
void TreadmillModel::updateRscMeasurement(const uint8_t* data, size_t length) {
  size_t offset = 2;

  if ((m_Frame.flags & (1u << 0)) == 0) {
    if (!hasBytes(offset, 2, length)) return;

    const uint16_t treadmillSpeed = readUint16(data, offset);
    m_RscMeasurement.speed = static_cast<uint16_t>(
        (static_cast<uint32_t>(treadmillSpeed) * 256 + 180) / 360);
    m_RscMeasurement.speedAvailable = true;
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 1)) != 0) {
    if (!hasBytes(offset, 2, length)) return;
    offset += 2;
  }

  if ((m_Frame.flags & (1u << 2)) != 0) {
    if (!hasBytes(offset, 3, length)) return;
    m_RscMeasurement.distance = readUint24(data, offset);
    m_RscMeasurement.distanceAvailable = true;
  }

  if (!m_RscMeasurement.speedAvailable) return;

  memset(m_RscMeasurement.payload, 0, sizeof(m_RscMeasurement.payload));
  m_RscMeasurement.length = 4;
  if (m_RscMeasurement.distanceAvailable) {
    m_RscMeasurement.payload[0] |= 1u << 1;
    m_RscMeasurement.length += 4;
  }
  if (m_RscMeasurement.speed >= 512) {
    m_RscMeasurement.payload[0] |= 1u << 2;
  }

  m_RscMeasurement.payload[1] =
      static_cast<uint8_t>(m_RscMeasurement.speed & 0xFF);
  m_RscMeasurement.payload[2] =
      static_cast<uint8_t>(m_RscMeasurement.speed >> 8);
  m_RscMeasurement.payload[3] = 0;

  if (m_RscMeasurement.distanceAvailable) {
    m_RscMeasurement.payload[4] =
        static_cast<uint8_t>(m_RscMeasurement.distance & 0xFF);
    m_RscMeasurement.payload[5] =
        static_cast<uint8_t>((m_RscMeasurement.distance >> 8) & 0xFF);
    m_RscMeasurement.payload[6] =
        static_cast<uint8_t>((m_RscMeasurement.distance >> 16) & 0xFF);
    m_RscMeasurement.payload[7] =
        static_cast<uint8_t>((m_RscMeasurement.distance >> 24) & 0xFF);
  }

  m_ShouldNotifyRsc = true;
}
#endif

#ifdef AMAZFIT_SUPPORT
void TreadmillModel::updateCpsMeasurement(const uint8_t* data, size_t length) {
  (void)data;
  (void)length;

  if (!m_Frame.hasForceAndPower) {
    return;
  }

  memset(&m_CpsMeasurement, 0, sizeof(m_CpsMeasurement));
  m_CpsMeasurement.powerOutput = static_cast<int16_t>(m_Frame.powerOutput);
  m_CpsMeasurement.length = 4;

  // Cycling Power Measurement flags: 0x0000 (instantaneous power only).
  m_CpsMeasurement.payload[0] = 0x00;
  m_CpsMeasurement.payload[1] = 0x00;
  m_CpsMeasurement.payload[2] =
      static_cast<uint8_t>(m_CpsMeasurement.powerOutput & 0xFF);
  m_CpsMeasurement.payload[3] =
      static_cast<uint8_t>((m_CpsMeasurement.powerOutput >> 8) & 0xFF);

  m_ShouldNotifyCps = true;
}
#endif
