#include "common.h"

/* =================================================================== */
/*                              SEAT MAP                                */
/* =================================================================== */

/* 2 + 2 layout. Seats (1,2) and (3,4) of every row are pairs. */
void showSeatMap(const Bus *b)
{
    int i;

    printf("\n            [ FRONT / DRIVER ]\n");
    printf("  [ 5] = free   [M 5] = male booked   [F 5] = female booked\n\n");

    for (i = 0; i < b->totalSeats; i++) {
        if (i % 4 == 0)
            printf("   ");
        if (b->seatStatus[i] == SEAT_FREE)
            printf("[ %2d]", i + 1);
        else
            printf("[%c%2d]", (b->seatStatus[i] == SEAT_MALE) ? 'M' : 'F', i + 1);

        if (i % 4 == 3 || i == b->totalSeats - 1)
            printf("\n");
        else if (i % 4 == 1)
            printf("    ");            /* aisle */
        else
            printf(" ");
    }
    printf("\n");
}

/* A seat is not allowed if the seat next to it (same pair) is booked
   by a passenger of the other gender. */
static int seatAllowed(const Bus *b, int seatIdx, int gender)
{
    int mate = seatIdx ^ 1;

    if (mate < b->totalSeats &&
        b->seatStatus[mate] != SEAT_FREE &&
        b->seatStatus[mate] != gender)
        return 0;
    return 1;
}

static void releaseSeats(Bus *b, const int *sel, int n)
{
    int i;
    for (i = 0; i < n; i++)
        b->seatStatus[sel[i]] = SEAT_FREE;
}

/* =================================================================== */
/*                        OTP AND PAYMENT (DEMO)                        */
/* =================================================================== */

static int verifyOtp(const char *phone)
{
    int otp = 1000 + rand() % 9000;
    int attempt, entered;

    printf("\nAn OTP has been sent to %s\n", phone);
    printf("(Demo mode - your OTP is: %d)\n", otp);

    for (attempt = 0; attempt < 3; attempt++) {
        entered = readInt("Enter OTP: ");
        if (entered == otp) {
            printf("Mobile number verified.\n");
            return 1;
        }
        printf("Wrong OTP. Attempts left: %d\n", 2 - attempt);
    }
    return 0;
}

/* Demo payment: no real money or card details are used. */
static int takePayment(float amount, char *methodOut)
{
    int choice;
    char wallet[16];
    char confirm[16];
    char prompt[80];

    printf("\n-------------- PAYMENT --------------\n");
    printf("Amount to pay: Rs %.0f\n", amount);
    printf(" 1. Easypaisa\n");
    printf(" 2. JazzCash\n");
    printf(" 3. Debit / Credit Card\n");
    printf(" 4. Raast\n");
    printf(" 5. Cancel\n");

    do {
        choice = readInt("Choose payment method (1-5): ");
        if (choice < 1 || choice > 5)
            printf("Invalid choice.\n");
    } while (choice < 1 || choice > 5);

    if (choice == 5)
        return 0;

    switch (choice) {
        case 1: strcpy(methodOut, "Easypaisa"); break;
        case 2: strcpy(methodOut, "JazzCash");  break;
        case 3: strcpy(methodOut, "Card");      break;
        default: strcpy(methodOut, "Raast");    break;
    }

    if (choice == 3) {
        printf("(Demo mode: no real card details are needed.)\n");
    } else {
        sprintf(prompt, "Enter your %s account number: ", methodOut);
        readPhone(prompt, wallet);
    }

    sprintf(prompt, "Pay Rs %.0f now? (Y/N): ", amount);
    readLine(prompt, confirm, sizeof(confirm));
    if (toupper((unsigned char)confirm[0]) != 'Y')
        return 0;

    printf("Processing payment...\n");
    printf("Payment successful!\n");
    return 1;
}

/* =================================================================== */
/*                             BOOK TICKET                              */
/* =================================================================== */

void bookTicket(void)
{
    Bus *b;
    Booking temp[MAX_PER_BOOKING];
    int sel[MAX_PER_BOOKING];
    int id, idx, avail, maxCan, count, n, seat, gender;
    char phone[16], method[20], prompt[80];
    float total;

    if (busCount == 0) {
        printf("\nNo buses available.\n");
        return;
    }
    if (bookingCount + MAX_PER_BOOKING > MAX_BOOKINGS) {
        printf("Booking storage is full. Contact admin.\n");
        return;
    }

    /* Step 1: search (From / To / Date) */
    if (searchBuses() == 0)
        return;

    /* Step 2: choose bus */
    id = readInt("\nEnter Bus ID to book (0 = go back): ");
    if (id == 0)
        return;
    idx = findBusIndex(id);
    if (idx == -1) {
        printf("Bus not found.\n");
        return;
    }
    b = &buses[idx];

    avail = availableSeats(b);
    if (avail == 0) {
        printf("Sorry, this bus is fully booked.\n");
        return;
    }

    printf("\n%s  %s -> %s  on %s at %s   (Rs %.0f per seat)\n",
           b->company, b->source, b->destination, b->date,
           b->departureTime, b->fare);
    showSeatMap(b);

    maxCan = (avail < MAX_PER_BOOKING) ? avail : MAX_PER_BOOKING;
    sprintf(prompt, "How many seats do you want? (1-%d): ", maxCan);
    do {
        count = readInt(prompt);
        if (count < 1 || count > maxCan)
            printf("Please enter a number between 1 and %d.\n", maxCan);
    } while (count < 1 || count > maxCan);

    /* Step 3: passenger information + seat (gender rule) */
    for (n = 0; n < count; n++) {
        memset(&temp[n], 0, sizeof(Booking));
        printf("\n--- Passenger %d of %d ---\n", n + 1, count);
        readNonEmpty("Passenger name: ", temp[n].passengerName, NAME_LEN);
        gender = readGender();
        readCnic("CNIC (13 digits): ", temp[n].cnic);

        if (n > 0)
            showSeatMap(b);

        while (1) {
            seat = readInt("Select seat number: ");
            if (seat < 1 || seat > b->totalSeats) {
                printf("Invalid seat number.\n");
                continue;
            }
            if (b->seatStatus[seat - 1] != SEAT_FREE) {
                printf("Seat %d is already booked.\n", seat);
                continue;
            }
            if (!seatAllowed(b, seat - 1, gender)) {
                printf("Seat %d is next to a passenger of the other gender. Choose another seat.\n", seat);
                continue;
            }
            break;
        }

        b->seatStatus[seat - 1] = gender;      /* hold the seat for now */
        sel[n] = seat - 1;
        temp[n].busId = b->busId;
        temp[n].seatNo = seat;
        temp[n].gender = (gender == SEAT_MALE) ? 'M' : 'F';
    }

    /* Step 4: contact information + OTP */
    printf("\n--- Contact Information ---\n");
    readPhone("Mobile number (03XXXXXXXXX): ", phone);
    if (!verifyOtp(phone)) {
        releaseSeats(b, sel, count);
        printf("OTP verification failed. Booking cancelled.\n");
        return;
    }

    /* Step 5: payment */
    total = b->fare * count;
    if (!takePayment(total, method)) {
        releaseSeats(b, sel, count);
        printf("Payment not completed. Booking cancelled.\n");
        return;
    }

    /* Step 6: confirm booking and print tickets */
    for (n = 0; n < count; n++) {
        temp[n].bookingId = nextBookingId++;
        strcpy(temp[n].phone, phone);
        strcpy(temp[n].payMethod, method);
        temp[n].amountPaid = b->fare;
        temp[n].refund = 0;
        temp[n].status = 1;

        b->seatBookingId[sel[n]] = temp[n].bookingId;
        bookings[bookingCount++] = temp[n];
    }
    saveData();

    printf("\nBooking confirmed! %d ticket(s) issued.\n", count);
    for (n = 0; n < count; n++)
        printTicket(&bookings[bookingCount - count + n]);
    printf("\nTotal paid: Rs %.0f via %s\n", total, method);
    printf("Keep your Ticket No. and mobile number to manage or cancel your booking.\n");
}

/* =================================================================== */
/*                            CANCEL TICKET                             */
/* =================================================================== */

void cancelTicket(void)
{
    int id, idx, busIdx;
    char phone[16], confirm[16];
    float charges, refund;
    Booking *bk;

    id = readInt("\nEnter Ticket No. to cancel: ");
    idx = findBookingIndex(id);
    if (idx == -1) {
        printf("Ticket not found.\n");
        return;
    }
    bk = &bookings[idx];

    readPhone("Enter the mobile number used for booking: ", phone);
    if (strcmp(phone, bk->phone) != 0) {
        printf("Mobile number does not match this ticket.\n");
        return;
    }
    if (bk->status == 0) {
        printf("This ticket is already cancelled.\n");
        return;
    }

    printTicket(bk);
    charges = bk->amountPaid * CANCEL_CHARGE_PERCENT / 100.0f;
    refund = bk->amountPaid - charges;
    printf("\nCancellation charges (%d%%): Rs %.0f\n", CANCEL_CHARGE_PERCENT, charges);
    printf("Refund amount             : Rs %.0f\n", refund);

    readLine("Do you want to cancel this ticket? (Y/N): ", confirm, sizeof(confirm));
    if (toupper((unsigned char)confirm[0]) != 'Y') {
        printf("Cancellation aborted.\n");
        return;
    }

    bk->status = 0;
    bk->refund = refund;

    busIdx = findBusIndex(bk->busId);
    if (busIdx != -1) {
        buses[busIdx].seatStatus[bk->seatNo - 1] = SEAT_FREE;
        buses[busIdx].seatBookingId[bk->seatNo - 1] = 0;
    }
    saveData();

    printf("\nTicket %d cancelled. Rs %.0f will be refunded to your %s account.\n",
           bk->bookingId, refund, bk->payMethod);
}