#include "LedIndicator.hpp"
#include <Arduino.h>

constexpr int LED_PIN = 2; // GPIO2

LedIndicator::LedIndicator()
    : m_ledState(false)
{
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
}

void LedIndicator::signalTreadmillConnected()
{
    if (m_ledState)
    {
        digitalWrite(LED_PIN, LOW);
        delay(100);
    }

    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    delay(100);
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);

    if (m_ledState)
    {
        digitalWrite(LED_PIN, HIGH);
    }
}

void LedIndicator::signalWatchConnected()
{
    m_ledState = true;
    digitalWrite(LED_PIN, HIGH);
}

void LedIndicator::signalWatchDisconnected()
{
    m_ledState = false;
    digitalWrite(LED_PIN, LOW);
}