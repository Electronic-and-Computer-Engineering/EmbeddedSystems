/*
 * halADC12.c
 *
 * Vorgegeben. Konfiguriert den ADC12_A so, dass jede Flanke von TB0.1 eine
 * Sequenz ueber die vier Kanaele A0..A3 startet. Die Ergebnisse stehen danach
 * in ADC12MEM0..3 und werden von der DMA abgeholt (halDMA.c).
 *
 * Lesen Sie diese Datei zusammen mit der Registertabelle in ADC12.md.
 */

#include <msp430.h>
#include "halADC12.h"

extern volatile ADC12Com sensor_Data;

void halADC12Init(void)
{
    // Referenzmodul: interne Referenz 2,5 V, eingeschaltet
    REFCTL0 |= REFVSEL1 + REFON + REFOUT;

    // Die meisten Felder sind nur bei geloeschtem ENC beschreibbar
    ADC12CTL0 &= ~ADC12ENC;

    // general attitudes for CTL0
    //**********************************************
    // Sample and Hold: 1024 ADC12CLK-Takte, fuer beide Felder (MEM0..7 und MEM8..15).
    // Lange Haltezeit, weil die Quellen hochohmig sind - u. a. der
    // Spannungsteiler der Batteriemessung.
    ADC12CTL0 |= ADC12SHT00 + ADC12SHT01 + ADC12SHT02 + ADC12SHT03;
    ADC12CTL0 |= ADC12SHT10 + ADC12SHT11 + ADC12SHT12 + ADC12SHT13;
    // erste steigende Flanke startet die Sequenz,
    // jede weitere Wandlung folgt ohne neuen Impuls
    ADC12CTL0 |= ADC12MSC;
    // Referenz ein, 2,5 V
    ADC12CTL0 |= ADC12REFON;
    ADC12CTL0 |= ADC12REF2_5V;

    // general attitudes for CTL1
    //**********************************************
    // SHS = 3 --> Ausloeser ist TB0.1 (Ausgang des TimerB0, Kanal 1)
    ADC12CTL1 |= ADC12SHS1 + ADC12SHS0;
    // SAMPCON kommt vom Sampling-Timer
    ADC12CTL1 |= ADC12SHP;
    // Eingangssignal nicht invertieren
    ADC12CTL1 &= ~ADC12ISSH;
    // Teiler 2 --> ADC12CLK = 2,5 MHz / 2 = 1,25 MHz
    ADC12CTL1 |= ADC12DIV0;
    // Taktquelle: SMCLK
    ADC12CTL1 |= ADC12SSEL0 + ADC12SSEL1;
    // Betriebsart: Sequenz von Kanaelen (einmal je Ausloeser)
    ADC12CTL1 |= ADC12CONSEQ0;

    // general attitudes for CTL2
    //**********************************************
    // 12 Bit Aufloesung (13 Takte Wandlungszeit)
    ADC12CTL2 |= ADC12RES_2;

    // general attitudes for MCTL
    //**********************************************
    // Referenz jeweils V(R+) = VREF+, V(R-) = AVSS
    ADC12MCTL0 |= ADC12SREF0;
    // Kanal A0 --> IR1
    ADC12MCTL0 &= 0xF0;
    ADC12MCTL1 |= ADC12SREF0;
    // Kanal A1 --> IR2
    ADC12MCTL1 |= ADC12INCH0;
    ADC12MCTL2 |= ADC12SREF0;
    // Kanal A2 --> IR3
    ADC12MCTL2 |= ADC12INCH1;
    ADC12MCTL3 |= ADC12SREF0;
    // Kanal A3 --> VBAT
    ADC12MCTL3 |= ADC12INCH0 + ADC12INCH1;
    // Sequenzende auf dem letzten Kanal
    ADC12MCTL3 |= ADC12EOS;

    // Wandler einschalten und freigeben
    //**********************************************
    // keine ADC-Interrupts: die Flagge loest nur die DMA aus
    ADC12CTL0 |= ADC12ON;
    ADC12IFG = 0;
    ADC12CTL0 |= ADC12ENC;
}

unsigned int halADC12GetValue(unsigned char channel)
{
    if (channel >= ADC_CHANNELS) return 0;
    return sensor_Data.ADCFiltered[channel];        // 16 Bit, Zugriff ist atomar
}
