/*
 * alTasks.c
 *
 *  Einheit 8 - FreeRTOS
 *  Vorgegeben: alTasksCreate() bis auf die TODOs, alDriveStart(), alDriveStop(),
 *              fetchSensorsTask(), sendDataTask(), demoTask().
 *  Ihre Arbeit: Aufgabe 3  TODO 1 bis 4   startStopTask
 *               Aufgabe 4  TODO 5 bis 7   receiveTask
 *               Aufgabe 5  TODO 8 bis 10  driveTask
 *
 *  UNVOLLSTAENDIG - an jedem TODO fehlt Code.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "alTasks.h"
#include "alAlgorithm.h"
#include "driverSensors.h"
#include "driverCom.h"
#include "driverAktorik.h"
#include "halGPIO.h"                // Ihre Tastennummern aus Einheit 2

// ##### Gemeinsame Daten #####
QueueHandle_t          sensorQueue;
volatile SensorData    alSensorData;
volatile signed char   driveSpeed  = DRIVE_SPEED_DEFAULT;
TaskHandle_t           driveHandle = NULL;

// ##### aus dem HAL (halGeneral.c) #####
extern QueueHandle_t   buttonQueue;

// ##### nur in dieser Datei #####
static unsigned char   driveRunning = 0;    // 1 zwischen START und STOPP


/* ---- Anlegen --------------------------------------------------------- */

void alTasksCreate(void)
{
    sensorQueue = xQueueCreate(1, sizeof(SensorData));      // ein Platz, immer der neueste Wert

    // TODO 2: buttonQueue anlegen - BUTTON_QUEUE_LEN Eintraege zu je einem unsigned char

    xTaskCreate(fetchSensorsTask, "fetch", TASK_STACK_FETCH, NULL, TASK_PRIO_FETCH, NULL);
    xTaskCreate(sendDataTask,     "send",  TASK_STACK_SEND,  NULL, TASK_PRIO_SEND,  NULL);

    // Platzhalter fuer den Fahr-Task, in Aufgabe 5 durch driveTask ersetzt (TODO 9)
    xTaskCreate(demoTask,         "demo",  TASK_STACK_DEMO,  NULL, TASK_PRIO_DEMO,  &driveHandle);

    // TODO 3: startStopTask anlegen - Name "start", TASK_STACK_STARTSTOP, TASK_PRIO_STARTSTOP

    // TODO 6: receiveTask anlegen   - Name "recv",  TASK_STACK_RECEIVE,   TASK_PRIO_RECEIVE

    vTaskSuspend(driveHandle);                              // Fahr-Task startet angehalten
}


/* ---- Starten und Stoppen ----------------------------------------------- */

void alDriveStart(void)
{
    if (driveRunning) return;                               // laeuft schon: nichts tun

    driveReset();                                           // Algorithmus von vorn
    driveRunning = 1;
    vTaskResume(driveHandle);                               // zuletzt: ab jetzt wird gefahren
}

void alDriveStop(void)
{
    if (!driveRunning) return;                              // steht schon: nichts tun

    vTaskSuspend(driveHandle);                              // zuerst: Fahr-Task schreibt nicht mehr
    driveRunning = 0;
    driverSetThrottle(0);                                   // Motor aus
    driverSetSteering(0);                                   // Lenkung gerade
    driveReset();                                           // Algorithmus zuruecksetzen
}


/* ---- Messen: alle 17 ms ------------------------------------------------ */

void fetchSensorsTask(void *pvParameters)
{
    SensorData s;
    TickType_t lastWake = xTaskGetTickCount();             // Startzeitpunkt merken

    (void)pvParameters;

    for (;;)
    {
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(FETCH_PERIOD_MS));   // fester Takt

        s = driverSensorsFetch();                           // Einheit 7

        alSensorData = s;                                   // Kopie fuer sendDataTask
        xQueueOverwrite(sensorQueue, &s);                   // weckt driveTask
    }
}


/* ---- Senden: alle 100 ms ----------------------------------------------- */

void sendDataTask(void *pvParameters)
{
    SensorData   s;
    unsigned int values[COM_TX_VAL_COUNT];
    TickType_t   lastWake = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SEND_PERIOD_MS));

        taskENTER_CRITICAL();                               // fetchSensorsTask darf jetzt
        s = alSensorData;                                   // nicht dazwischenschreiben
        taskEXIT_CRITICAL();

        values[0] = s.tofLeft;                              // Reihenfolge wie am PC
        values[1] = s.tofMid;
        values[2] = s.tofRight;
        values[3] = s.uBatMv;

        driverComSend(values);                              // Einheit 6
    }
}


/* ---- Platzhalter fuer den Fahr-Task: Lenkung pendelt ------------------- */

void demoTask(void *pvParameters)
{
    signed char steer = 50;

    (void)pvParameters;

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(DEMO_PERIOD_MS));          // kein fester Takt noetig
        steer = -steer;                                     // links, rechts, links ...
        driverSetSteering(steer);                           // Einheit 4
    }
}


/* ---- Aufgabe 3: Start und Stopp ---------------------------------------- */

void startStopTask(void *pvParameters)
{
    unsigned char button;

    (void)pvParameters;

    for (;;)
    {
        // TODO 4: auf den naechsten Eintrag in buttonQueue warten, ohne Zeitgrenze,
        //         Ergebnis in button. Danach:
        //         Starttaste -> alDriveStart()
        //         Stopptaste -> alDriveStop()
    }
}


/* ---- Aufgabe 4: Kommandos vom PC --------------------------------------- */

void receiveTask(void *pvParameters)
{
    unsigned char cmd;
    unsigned int  val;
    unsigned char button;
    TickType_t    lastWake = xTaskGetTickCount();

    (void)pvParameters;

    for (;;)
    {
        // TODO 7: alle RECEIVE_PERIOD_MS mit driverComReceive(&cmd, &val) nachsehen,
        //         ob ein Frame da ist. Wenn ja, cmd auswerten:
        //         CMD_START -> Starttaste in buttonQueue legen
        //         CMD_STOP  -> Stopptaste in buttonQueue legen
        //         CMD_SPEED -> driveSpeed = val, hoechstens DRIVE_SPEED_MAX
    }
}


/* ---- Aufgabe 5: Fahren, sobald neue Messwerte da sind ------------------- */

void driveTask(void *pvParameters)
{
    SensorData s;

    (void)pvParameters;

    for (;;)
    {
        // TODO 10: auf sensorQueue warten, ohne Zeitgrenze, Ergebnis in s.
        //          Danach driveControl(s, driveSpeed).
    }
}
