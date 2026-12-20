#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ---------------- Settings ---------------- */
#define MAX_BUSES             30
#define MAX_SEATS             40
#define MAX_BOOKINGS          600
#define MAX_PER_BOOKING       4      /* max seats in one booking        */
#define NAME_LEN              50
#define DATA_FILE             "bus_data.dat"
#define DATA_VERSION          2
#define ADMIN_PASSWORD        "admin123"
#define CANCEL_CHARGE_PERCENT 20     /* cancellation charges in percent */

/* Seat status values (also used as gender codes) */
#define SEAT_FREE   0
#define SEAT_MALE   1
#define SEAT_FEMALE 2

/* ---------------- Data structures ---------------- */
typedef struct {
    int   busId;
    char  company[NAME_LEN];        /* Daewoo Express, Faisal Movers ... */
    char  busType[20];              /* Business, Executive, Sleeper ...  */
    char  source[NAME_LEN];
    char  destination[NAME_LEN];
    char  date[12];                 /* DD-MM-YYYY */
    char  departureTime[10];
    int   totalSeats;
    float fare;
    int   seatStatus[MAX_SEATS];    /* SEAT_FREE / SEAT_MALE / SEAT_FEMALE */
    int   seatBookingId[MAX_SEATS]; /* ticket id that owns the seat        */
} Bus;

typedef struct {
    int   bookingId;                /* ticket number */
    int   busId;
    int   seatNo;                   /* 1 based */
    char  passengerName[NAME_LEN];
    char  gender;                   /* 'M' or 'F' */
    char  phone[16];
    char  cnic[16];
    char  payMethod[20];
    float amountPaid;
    float refund;
    int   status;                   /* 1 = confirmed, 0 = cancelled */
} Booking;

/* ---------------- Global data (defined in main.c) ---------------- */
extern Bus     buses[MAX_BUSES];
extern int     busCount;
extern Booking bookings[MAX_BOOKINGS];
extern int     bookingCount;
extern int     nextBookingId;

/* ---------------- bus_management.c ---------------- */
void  readLine(const char *prompt, char *buffer, int size);
void  readNonEmpty(const char *prompt, char *buffer, int size);
int   readInt(const char *prompt);
float readFloat(const char *prompt);
int   readGender(void);
void  readPhone(const char *prompt, char *out);
void  readCnic(const char *prompt, char *out);
void  readDate(const char *prompt, char *out, int allowBlank);
void  toLowerStr(const char *src, char *dst);
int   findBusIndex(int busId);
int   availableSeats(const Bus *b);
void  printBusHeader(void);
void  printBusRow(const Bus *b);
int   searchBuses(void);
void  viewBuses(void);
void  addBus(void);
void  deleteBus(void);
void  salesReport(void);
int   adminLogin(void);
void  adminPanel(void);

/* ---------------- booking.c ---------------- */
void showSeatMap(const Bus *b);
void bookTicket(void);
void cancelTicket(void);

/* ---------------- passenger_records.c ---------------- */
int  findBookingIndex(int bookingId);
void printTicket(const Booking *bk);
void displayPassengers(void);
void searchPassenger(void);
void manageBooking(void);

/* ---------------- file_handling.c ---------------- */
void saveData(void);
int  loadData(void);
void seedSampleData(void);

#endif