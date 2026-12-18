/*
 * alTasks.h
 *
 *  Einheit 8 - FreeRTOS
 *  Takte, Stackgroessen, Prioritaeten und gemeinsame Daten aller Tasks.
 *
 *  UNVOLLSTAENDIG - an jedem TODO fehlt Code.
 */

#ifndef AL_ALTASKS_H_
#define AL_ALTASKS_H_

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "driverSensors.h"          // SensorData, FETCH_PERIOD_MS (17 ms)

// ##### Takte in ms #####
#define SEND_PERIOD_MS          100     // Telemetrie, 10 Hz
#define DEMO_PERIOD_MS          500     // demoTask: Lenkung pendelt
#define RECEIVE_PERIOD_MS       0       // TODO 5

// ##### Laenge der buttonQueue #####
#define BUTTON_QUEUE_LEN        4       // Platz fuer prellende Tasten

// ##### Stackgroessen in Words (1 Word = 2 Byte) #####
#define TASK_STACK_FETCH        200
#define TASK_STACK_SEND         200
#define TASK_STACK_DEMO         120
#define TASK_STACK_STARTSTOP    0       // TODO 1
#define TASK_STACK_RECEIVE      0       // TODO 5
#define TASK_STACK_DRIVE        0       // TODO 8

// ##### Prioritaeten: 0 = Idle-Task, hoechste = configMAX_PRIORITIES - 1 = 4 #####
#define TASK_PRIO_FETCH         3
#define TASK_PRIO_SEND          1
#define TASK_PRIO_DEMO          1
#define TASK_PRIO_STARTSTOP     0       // TODO 1
#define TASK_PRIO_RECEIVE       0       // TODO 5
#define TASK_PRIO_DRIVE         0       // TODO 8

// ##### Kommandos vom PC: cmd im Host-Frame 'H','S',cmd,valHigh,valLow,'E','H' #####
#define CMD_START               1       // wie Starttaste
#define CMD_STOP                2       // wie Stopptaste
#define CMD_SPEED               3       // val = Gas 0 .. DRIVE_SPEED_MAX

// ##### Gemeinsame Daten #####
extern QueueHandle_t          sensorQueue;  // fetchSensorsTask -> driveTask
extern volatile SensorData    alSensorData; // letzte Messung, fuer sendDataTask
extern volatile signed char   driveSpeed;   // schreibt nur receiveTask
extern TaskHandle_t           driveHandle;  // demoTask, ab Aufgabe 5 driveTask

// ##### Starten und Stoppen, nur aus startStopTask aufrufen #####
void alDriveStart(void);
void alDriveStop(void);

// ##### Tasks #####
void alTasksCreate(void);
void fetchSensorsTask(void *pvParameters);
void sendDataTask(void *pvParameters);
void demoTask(void *pvParameters);
void startStopTask(void *pvParameters);
void receiveTask(void *pvParameters);
void driveTask(void *pvParameters);

#endif /* AL_ALTASKS_H_ */
