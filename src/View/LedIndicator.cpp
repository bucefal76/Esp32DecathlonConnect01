#include "LedIndicator.hpp"
#include <Arduino.h>

constexpr int LED_PIN = 2; // GPIO2
// constexpr int LED_PIN = 26; // For other board that has no LED build in...
constexpr uint32_t LED_TASK_STACK_SIZE = 1204;
constexpr UBaseType_t LED_TASK_PRIORITY = tskIDLE_PRIORITY;
constexpr BaseType_t LED_TASK_CORE = 1;
constexpr char LED_TASK_NAME[] = "LedIndicator";

LedIndicator::LedIndicator()
    : m_treadmillIsConnected(false),
      m_watchIsConnected(false),
      m_threadHandle(nullptr)
{
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    if (xTaskCreatePinnedToCore(ledThread, "LedIndicator", LED_TASK_STACK_SIZE, this, LED_TASK_PRIORITY, &m_threadHandle, LED_TASK_CORE) == pdPASS)
    {
        vTaskSuspend(m_threadHandle);
    }
}

void LedIndicator::ledThread(void *parameters)
{
    (void)parameters;

    while (true)
    {
        digitalWrite(LED_PIN, HIGH);
        vTaskDelay(pdMS_TO_TICKS(100));
        digitalWrite(LED_PIN, LOW);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void LedIndicator::signalTreadmillConnected()
{
    m_treadmillIsConnected = true;

    if (m_watchIsConnected)
    {
        digitalWrite(LED_PIN, LOW);
        delay(100);

        for (uint8_t i = 0; i < 5; i++)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(100);
            digitalWrite(LED_PIN, LOW);
            delay(100);
        }

        digitalWrite(LED_PIN, HIGH);
    }
    else
    {
        vTaskResume(m_threadHandle);
    }
}

void LedIndicator::signalTreadmillDisconnected()
{
    m_treadmillIsConnected = false;

    if (m_watchIsConnected)
    {
        digitalWrite(LED_PIN, LOW);
        delay(100);

        for (uint8_t i = 0; i < 5; i++)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(100);
            digitalWrite(LED_PIN, LOW);
            delay(100);
        }

        digitalWrite(LED_PIN, HIGH);
    }
    else
    {
        vTaskSuspend(m_threadHandle);
        digitalWrite(LED_PIN, LOW);
    }
}

void LedIndicator::signalWatchConnected()
{
    m_watchIsConnected = true;

    if (m_treadmillIsConnected)
    {
        vTaskSuspend(m_threadHandle);
    }

    digitalWrite(LED_PIN, HIGH);
}

void LedIndicator::signalWatchDisconnected()
{
    m_watchIsConnected = false;

    if (m_treadmillIsConnected)
    {
        vTaskResume(m_threadHandle);
    }
    else
    {
        digitalWrite(LED_PIN, LOW);
    }
}
