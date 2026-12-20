#include "common.h"

void saveData(void)
{
    FILE *fp = fopen(DATA_FILE, "wb");
    int version = DATA_VERSION;

    if (fp == NULL) {
        printf("Error: could not save data.\n");
        return;
    }
    fwrite(&version, sizeof(int), 1, fp);
    fwrite(&busCount, sizeof(int), 1, fp);
    fwrite(buses, sizeof(Bus), busCount, fp);
    fwrite(&bookingCount, sizeof(int), 1, fp);
    fwrite(bookings, sizeof(Booking), bookingCount, fp);
    fwrite(&nextBookingId, sizeof(int), 1, fp);
    fclose(fp);
}

/* returns 1 if data was loaded, 0 if there is no usable data file */
int loadData(void)
{
    FILE *fp = fopen(DATA_FILE, "rb");
    int version = 0;

    if (fp == NULL)
        return 0;

    if (fread(&version, sizeof(int), 1, fp) != 1 || version != DATA_VERSION ||
        fread(&busCount, sizeof(int), 1, fp) != 1 ||
        busCount < 0 || busCount > MAX_BUSES ||
        fread(buses, sizeof(Bus), busCount, fp) != (size_t)busCount ||
        fread(&bookingCount, sizeof(int), 1, fp) != 1 ||
        bookingCount < 0 || bookingCount > MAX_BOOKINGS ||
        fread(bookings, sizeof(Booking), bookingCount, fp) != (size_t)bookingCount ||
        fread(&nextBookingId, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        busCount = 0;
        bookingCount = 0;
        nextBookingId = 1001;
        return 0;
    }
    fclose(fp);
    return 1;
}

static void addSampleBus(int id, const char *company, const char *type,
                         const char *src, const char *dst, const char *date,
                         const char *time, int seats, float fare)
{
    Bus b;
    memset(&b, 0, sizeof(Bus));
    b.busId = id;
    strcpy(b.company, company);
    strcpy(b.busType, type);
    strcpy(b.source, src);
    strcpy(b.destination, dst);
    strcpy(b.date, date);
    strcpy(b.departureTime, time);
    b.totalSeats = seats;
    b.fare = fare;
    buses[busCount++] = b;
}

/* Sample buses so the program is not empty on the first run.
   Admin can delete them or add new ones. Fares are only examples. */
void seedSampleData(void)
{
    busCount = 0;
    bookingCount = 0;
    nextBookingId = 1001;

    addSampleBus(1, "Daewoo Express", "Business",  "Karachi",   "Lahore",    "20-12-2026", "08:00 PM", 40, 5200);
    addSampleBus(2, "Faisal Movers",  "Executive", "Karachi",   "Lahore",    "20-12-2026", "06:30 PM", 40, 4800);
    addSampleBus(3, "Daewoo Express", "Business",  "Lahore",    "Islamabad", "20-12-2026", "09:00 AM", 40, 1800);
    addSampleBus(4, "Faisal Movers",  "Executive", "Lahore",    "Islamabad", "21-12-2026", "02:00 PM", 40, 1600);
    addSampleBus(5, "Skyways",        "Economy",   "Karachi",   "Islamabad", "21-12-2026", "04:00 PM", 40, 5500);
    addSampleBus(6, "Bilal Travels",  "Sleeper",   "Lahore",    "Karachi",   "22-12-2026", "07:00 PM", 36, 5600);
    addSampleBus(7, "Daewoo Express", "Business",  "Islamabad", "Lahore",    "21-12-2026", "11:00 AM", 40, 1800);
    addSampleBus(8, "Faisal Movers",  "Executive", "Multan",    "Lahore",    "22-12-2026", "10:00 AM", 40, 1400);
}