# RTOS
Introdução a utilização do RTOS

Luís Carlos Delgado Torrecilha - 15472530

Beatriz Fonseca Silva - 15653959

Aplicação embarcada multitarefa e multinúcleo desenvolvida em C/C++ (framework Arduino + FreeRTOS) para a placa **ESP32 DevKit (Xtensa LX6 Dual-Core)**, como entrega do Checkpoint 2 da disciplina **SEL0337 — Projetos em Sistemas Embarcados (EESC-USP)**.

O sistema realiza a leitura contínua de um potenciômetro para modular o brilho de um LED via PWM em tempo real, utilizando uma interrupção externa com *debounce* para suspender e retomar dinamicamente a tarefa de aquisição de dados sem interromper a atuação.

Checkpoint 2 - sketch_nov30a.ino

![Montagens do Checkpoint2](https://github.com/delgadotorrecilha-sudo/RTOS/blob/main/WhatsApp%20Image%202026-11-30%20at%2010.55.05.jpeg)
![Resultados](https://github.com/delgadotorrecilha-sudo/RTOS/blob/main/WhatsApp%20Image%202026-11-30%20at%2010.55.05.jpeg)
