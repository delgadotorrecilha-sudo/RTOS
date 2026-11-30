/*
 * SEL0337 - Prática 6 (Checkpoint 2)
 * Controle de brilho de LED via potenciômetro usando FreeRTOS na ESP32 (dual-core)
 */

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

// Pinos utilizados
#define PIN_POT    34   // entrada analógica (ADC1)
#define PIN_LED     2   // saída PWM (LED interno ou externo com resistor)
#define PIN_BOTAO  15   // botão ligado ao GND (usa pull-up interno)

// Configuração do PWM (5 kHz, resolução de 8 bits: 0 a 255)
#define PWM_FREQ  5000
#define PWM_RES      8

// Handles e objetos do FreeRTOS
TaskHandle_t      hSensor     = NULL;
TaskHandle_t      hAtuador    = NULL;
QueueHandle_t     filaPot     = NULL;
SemaphoreHandle_t mutexSerial = NULL;

// Macro para imprimir na Serial usando mutex, evitando que os textos dos dois cores se misturem
#define LOG(...) do { \
  if (xSemaphoreTake(mutexSerial, portMAX_DELAY) == pdTRUE) { \
    Serial.printf(__VA_ARGS__); \
    xSemaphoreGive(mutexSerial); \
  } \
} while (0)

// Funções auxiliares de PWM compatíveis tanto com o core 2.x quanto 3.x da ESP32
void pwmInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_LED, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_LED, 0);
#endif
}

void pwmWrite(uint8_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_LED, duty);
#else
  ledcWrite(0, duty);
#endif
}

// Interrupção do botão: faz debounce de 250 ms e envia uma notificação para a task do atuador
void IRAM_ATTR isrBotao() {
  static TickType_t ultimo = 0;
  TickType_t agora = xTaskGetTickCountFromISR();

  if ((agora - ultimo) > pdMS_TO_TICKS(250) && hAtuador != NULL) {
    ultimo = agora;
    BaseType_t acordou = pdFALSE;
    vTaskNotifyGiveFromISR(hAtuador, &acordou);
    portYIELD_FROM_ISR(acordou);
  }
}

// Task 1 (Core 0, prioridade alta): lê o potenciômetro a cada 50 ms e atualiza a fila
void vTaskSensor(void *pvParameters) {
  int cont = 0;

  for (;;) {
    int leitura = analogRead(PIN_POT);
    xQueueOverwrite(filaPot, &leitura); // fila de 1 posição: mantém sempre a leitura mais recente

    // Imprime a leitura no monitor serial aproximadamente a cada 1 segundo (20 * 50 ms)
    if (++cont >= 20) {
      cont = 0;
      LOG("[Sensor  | core %d | prio %u] leitura = %d\n",
          (int)xPortGetCoreID(), (unsigned)uxTaskPriorityGet(NULL), leitura);
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// Task 2 (Core 1, prioridade média): ajusta o PWM do LED e trata o botão de pausa
void vTaskAtuador(void *pvParameters) {
  int  leitura = 0;
  bool sensorPausado = false;
  int  cont = 0;

  for (;;) {
    // Aguarda um novo valor na fila por até 200 ms e converte para o duty cycle (0-255)
    if (xQueueReceive(filaPot, &leitura, pdMS_TO_TICKS(200)) == pdTRUE) {
      uint8_t duty = map(leitura, 0, 4095, 0, 255);
      pwmWrite(duty);

      // Mostra o duty cycle atual a cada ~0,5 s
      if (++cont >= 10) {
        cont = 0;
        LOG("[Atuador | core %d | prio %u] duty = %3u (%u%%)\n",
            (int)xPortGetCoreID(), (unsigned)uxTaskPriorityGet(NULL),
            duty, (duty * 100) / 255);
      }
    }

    // Verifica se o botão foi pressionado (sem bloquear a task)
    if (ulTaskNotifyTake(pdTRUE, 0) > 0) {
      // Pega o mutex antes de suspender o sensor para evitar deadlock caso ele esteja usando a Serial
      if (xSemaphoreTake(mutexSerial, portMAX_DELAY) == pdTRUE) {
        if (!sensorPausado) {
          vTaskSuspend(hSensor);
          sensorPausado = true;
          Serial.println(">>> Task Sensor SUSPENSA (LED mantem o ultimo brilho)");
        } else {
          vTaskResume(hSensor);
          sensorPausado = false;
          Serial.println(">>> Task Sensor RETOMADA");
        }
        xSemaphoreGive(mutexSerial);
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTAO, INPUT_PULLUP);
  pwmInit();

  // Cria a fila de 1 inteiro e o mutex da Serial
  filaPot     = xQueueCreate(1, sizeof(int));
  mutexSerial = xSemaphoreCreateMutex();

  if (filaPot == NULL || mutexSerial == NULL) {
    Serial.println("Erro ao criar fila/mutex");
    while (1) { delay(1000); }
  }

  Serial.println("Sistema iniciado: gire o potenciometro e aperte o botao.");

  // Aloca cada task em um núcleo diferente da ESP32 e habilita a interrupção do botão
  xTaskCreatePinnedToCore(vTaskSensor,  "Sensor",  4096, NULL, 3, &hSensor,  0);
  xTaskCreatePinnedToCore(vTaskAtuador, "Atuador", 4096, NULL, 2, &hAtuador, 1);
  attachInterrupt(digitalPinToInterrupt(PIN_BOTAO), isrBotao, FALLING);
}

// Loop padrão fica ocioso, já que toda a lógica roda nas tasks do FreeRTOS
void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}