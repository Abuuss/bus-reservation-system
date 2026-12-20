#include "common.h"

/* =================================================================== */
/*                          INPUT HELPERS                               */
/* =================================================================== */

void readLine(const char *prompt, char *buffer, int size)
{
    size_t len;
    int ch;

    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buffer, size, stdin) == NULL) {
        printf("\nInput closed. Saving data and exiting.\n");
        saveData();
        exit(0);
    }
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[--len] = '\0';
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;                                  /* throw away extra text */
    }
    if (len > 0 && buffer[len - 1] == '\r')
        buffer[len - 1] = '\0';
}

void readNonEmpty(const char *prompt, char *buffer, int size)
{
    do {
        readLine(prompt, buffer, size);
        if (buffer[0] == '\0')
            printf("This field cannot be empty.\n");
    } while (buffer[0] == '\0');
}

int readInt(const char *prompt)
{
    char line[64];
    char *end;
    long value;

    while (1) {
        readLine(prompt, line, sizeof(line));
        value = strtol(line, &end, 10);
        if (end != line && *end == '\0')
            return (int)value;
        printf("Invalid input. Please enter a number.\n");
    }
}

float readFloat(const char *prompt)
{
    char line[64];
    char *end;
    float value;

    while (1) {
        readLine(prompt, line, sizeof(line));
        value = (float)strtod(line, &end);
        if (end != line && *end == '\0' && value > 0)
            return value;
        printf("Invalid input. Please enter a valid amount.\n");
    }
}

int readGender(void)
{
    char line[16];
    char c;

    while (1) {
        readLine("Gender (M/F): ", line, sizeof(line));
        c = (char)toupper((unsigned char)line[0]);
        if ((c == 'M' || c == 'F') && line[1] == '\0')
            return (c == 'M') ? SEAT_MALE : SEAT_FEMALE;
        printf("Please enter M or F.\n");
    }
}

static int allDigits(const char *s)
{
    int i;
    if (s[0] == '\0')
        return 0;
    for (i = 0; s[i] != '\0'; i++)
        if (!isdigit((unsigned char)s[i]))
            return 0;
    return 1;
}

void readPhone(const char *prompt, char *out)
{
    char line[40];

    while (1) {
        readLine(prompt, line, sizeof(line));
        if (strlen(line) == 11 && allDigits(line) && line[0] == '0' && line[1] == '3') {
            strcpy(out, line);
            return;
        }
        printf("Enter an 11 digit mobile number, e.g. 03001234567\n");
    }
}

void readCnic(const char *prompt, char *out)
{
    char line[40];
    char digits[16];
    int i, n, ok;

    while (1) {
        readLine(prompt, line, sizeof(line));
        n = 0;
        ok = 1;
        for (i = 0; line[i] != '\0'; i++) {
            if (isdigit((unsigned char)line[i])) {
                if (n < 15)
                    digits[n] = line[i];
                n++;
            } else if (line[i] != '-') {
                ok = 0;
            }
        }
        if (ok && n == 13) {
            digits[13] = '\0';
            strcpy(out, digits);
            return;
        }
        printf("CNIC must have 13 digits, e.g. 4210112345671\n");
    }
}

static int isValidDate(const char *s)
{
    int i, d, m, y;

    if (strlen(s) != 10)
        return 0;
    for (i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            if (s[i] != '-')
                return 0;
        } else if (!isdigit((unsigned char)s[i])) {
            return 0;
        }
    }
    d = atoi(s);
    m = atoi(s + 3);
    y = atoi(s + 6);
    return d >= 1 && d <= 31 && m >= 1 && m <= 12 && y >= 2024 && y <= 2100;
}

void readDate(const char *prompt, char *out, int allowBlank)
{
    char line[40];

    while (1) {
        readLine(prompt, line, sizeof(line));
        if (line[0] == '\0' && allowBlank) {
            out[0] = '\0';
            return;
        }
        if (isValidDate(line)) {
            strcpy(out, line);
            return;
        }
        printf("Enter date like 25-12-2026 (DD-MM-YYYY).\n");
    }
}

void toLowerStr(const char *src, char *dst)
{
    int i;
    for (i = 0; src[i] != '\0'; i++)
        dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

/* =================================================================== */
/*                            UTILITIES                                 */
/* =================================================================== */

int findBusIndex(int busId)
{
    int i;
    for (i = 0; i < busCount; i++)
        if (buses[i].busId == busId)
            return i;
    return -1;
}

int availableSeats(const Bus *b)
{
    int i, count = 0;
    for (i = 0; i < b->totalSeats; i++)
        if (b->seatStatus[i] == SEAT_FREE)
            count++;
    return count;
}

void printBusHeader(void)
{
    printf("\n%-4s %-14s %-10s %-11s %-11s %-11s %-8s %-6s %s\n",
           "ID", "Company", "Type", "From", "To", "Date", "Time", "Fare", "Seats left");
    printf("-------------------------------------------------------------------------------------------\n");
}

void printBusRow(const Bus *b)
{
    printf("%-4d %-14.14s %-10.10s %-11.11s %-11.11s %-11s %-8s %-6.0f %d/%d\n",
           b->busId, b->company, b->busType, b->source, b->destination,
           b->date, b->departureTime, b->fare, availableSeats(b), b->totalSeats);
}

static int busHasActiveBookings(int busId)
{
    int i;
    for (i = 0; i < bookingCount; i++)
        if (bookings[i].busId == busId && bookings[i].status == 1)
            return 1;
    return 0;
}

/* =================================================================== */
/*                  SEARCH / VIEW / ADD / DELETE BUS                    */
/* =================================================================== */

/* Search like Bookme: From, To, Date. Blank field = any.
   Returns number of buses found. */
int searchBuses(void)
{
    char from[NAME_LEN], to[NAME_LEN], date[12];
    char f[NAME_LEN], t[NAME_LEN], src[NAME_LEN], dst[NAME_LEN];
    int i, found = 0;

    if (busCount == 0) {
        printf("\nNo buses available.\n");
        return 0;
    }

    printf("\n--- SEARCH BUSES --- (press Enter to skip a field)\n");
    readLine("From (e.g. Karachi)  : ", from, NAME_LEN);
    readLine("To   (e.g. Lahore)   : ", to, NAME_LEN);
    readDate("Date (DD-MM-YYYY)    : ", date, 1);

    toLowerStr(from, f);
    toLowerStr(to, t);

    for (i = 0; i < busCount; i++) {
        toLowerStr(buses[i].source, src);
        toLowerStr(buses[i].destination, dst);
        if ((f[0] == '\0' || strstr(src, f) != NULL) &&
            (t[0] == '\0' || strstr(dst, t) != NULL) &&
            (date[0] == '\0' || strcmp(date, buses[i].date) == 0)) {
            if (!found)
                printBusHeader();
            printBusRow(&buses[i]);
            found++;
        }
    }
    if (!found)
        printf("\nNo buses found for this search.\n");
    return found;
}

void viewBuses(void)
{
    int i;
    if (busCount == 0) {
        printf("\nNo buses available.\n");
        return;
    }
    printBusHeader();
    for (i = 0; i < busCount; i++)
        printBusRow(&buses[i]);
}

void addBus(void)
{
    Bus b;
    int id, seats, type;
    const char *types[] = { "Economy", "Executive", "Business", "Sleeper" };

    if (busCount >= MAX_BUSES) {
        printf("Bus limit reached (%d). Cannot add more.\n", MAX_BUSES);
        return;
    }

    memset(&b, 0, sizeof(Bus));

    id = readInt("Enter Bus ID: ");
    if (id <= 0) {
        printf("Bus ID must be positive.\n");
        return;
    }
    if (findBusIndex(id) != -1) {
        printf("A bus with this ID already exists.\n");
        return;
    }
    b.busId = id;

    readNonEmpty("Company (e.g. Daewoo Express): ", b.company, NAME_LEN);

    do {
        printf("Bus type: 1. Economy  2. Executive  3. Business  4. Sleeper\n");
        type = readInt("Choose type (1-4): ");
    } while (type < 1 || type > 4);
    strcpy(b.busType, types[type - 1]);

    readNonEmpty("From (source city): ", b.source, NAME_LEN);
    readNonEmpty("To (destination city): ", b.destination, NAME_LEN);
    readDate("Travel date (DD-MM-YYYY): ", b.date, 0);
    readNonEmpty("Departure time (e.g. 08:00 PM): ", b.departureTime, 10);

    do {
        seats = readInt("Total seats (4-40): ");
        if (seats < 4 || seats > MAX_SEATS)
            printf("Seats must be between 4 and %d.\n", MAX_SEATS);
    } while (seats < 4 || seats > MAX_SEATS);
    b.totalSeats = seats;

    b.fare = readFloat("Fare per seat (Rs): ");

    buses[busCount++] = b;
    saveData();
    printf("\nBus added successfully!\n");
}

void deleteBus(void)
{
    int id, idx, i;

    if (busCount == 0) {
        printf("\nNo buses available.\n");
        return;
    }
    viewBuses();
    id = readInt("\nEnter Bus ID to delete: ");
    idx = findBusIndex(id);
    if (idx == -1) {
        printf("Bus not found.\n");
        return;
    }
    if (busHasActiveBookings(id)) {
        printf("This bus has confirmed bookings. Cancel them first.\n");
        return;
    }
    for (i = idx; i < busCount - 1; i++)
        buses[i] = buses[i + 1];
    busCount--;
    saveData();
    printf("Bus deleted successfully.\n");
}

/* =================================================================== */
/*                        SALES REPORT (ADMIN)                          */
/* =================================================================== */

static float bookingIncome(const Booking *bk)
{
    /* confirmed ticket: full amount; cancelled ticket: only the charges */
    return (bk->status == 1) ? bk->amountPaid : (bk->amountPaid - bk->refund);
}

void salesReport(void)
{
    int i, j, confirmed, cancelled;
    float busIncome, total = 0;

    printf("\n================ SALES REPORT ================\n");
    printf("%-4s %-14s %-11s %-11s %-9s %-9s %s\n",
           "ID", "Company", "From", "To", "Tickets", "Cancelled", "Income (Rs)");
    printf("----------------------------------------------------------------------\n");

    for (i = 0; i < busCount; i++) {
        confirmed = 0;
        cancelled = 0;
        busIncome = 0;
        for (j = 0; j < bookingCount; j++) {
            if (bookings[j].busId != buses[i].busId)
                continue;
            if (bookings[j].status == 1)
                confirmed++;
            else
                cancelled++;
            busIncome += bookingIncome(&bookings[j]);
        }
        printf("%-4d %-14.14s %-11.11s %-11.11s %-9d %-9d %.0f\n",
               buses[i].busId, buses[i].company, buses[i].source,
               buses[i].destination, confirmed, cancelled, busIncome);
    }

    for (j = 0; j < bookingCount; j++)
        total += bookingIncome(&bookings[j]);

    printf("----------------------------------------------------------------------\n");
    printf("Total tickets booked: %d\n", bookingCount);
    printf("Total income        : Rs %.0f\n", total);
}

/* =================================================================== */
/*                            ADMIN PANEL                               */
/* =================================================================== */

int adminLogin(void)
{
    char pw[40];
    int attempt;

    for (attempt = 0; attempt < 3; attempt++) {
        readLine("Enter admin password: ", pw, sizeof(pw));
        if (strcmp(pw, ADMIN_PASSWORD) == 0)
            return 1;
        printf("Wrong password.\n");
    }
    return 0;
}

void adminPanel(void)
{
    int choice;

    if (!adminLogin()) {
        printf("Too many wrong attempts. Returning to main menu.\n");
        return;
    }

    do {
        printf("\n============== ADMIN PANEL ==============\n");
        printf(" 1. Add Bus\n");
        printf(" 2. View All Buses\n");
        printf(" 3. Delete Bus\n");
        printf(" 4. View Passengers of a Bus\n");
        printf(" 5. Search Passenger by Name\n");
        printf(" 6. Sales Report\n");
        printf(" 7. Back to Main Menu\n");
        printf("=========================================\n");
        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: addBus();            break;
            case 2: viewBuses();         break;
            case 3: deleteBus();         break;
            case 4: displayPassengers(); break;
            case 5: searchPassenger();   break;
            case 6: salesReport();       break;
            case 7: break;
            default: printf("Invalid choice. Please enter 1-7.\n");
        }
    } while (choice != 7);
}