#include "common.h"

int findBookingIndex(int bookingId)
{
    int i;
    for (i = 0; i < bookingCount; i++)
        if (bookings[i].bookingId == bookingId)
            return i;
    return -1;
}

void printTicket(const Booking *bk)
{
    int bi = findBusIndex(bk->busId);

    printf("\n===========================================\n");
    printf("              BUS E-TICKET\n");
    printf("===========================================\n");
    printf(" Ticket No : %d\n", bk->bookingId);
    printf(" Status    : %s\n", bk->status == 1 ? "CONFIRMED" : "CANCELLED");
    if (bi != -1) {
        printf(" Company   : %s (%s)\n", buses[bi].company, buses[bi].busType);
        printf(" Route     : %s -> %s\n", buses[bi].source, buses[bi].destination);
        printf(" Date/Time : %s  %s\n", buses[bi].date, buses[bi].departureTime);
    } else {
        printf(" Bus       : (removed)\n");
    }
    printf(" Seat No   : %d\n", bk->seatNo);
    printf(" Passenger : %s (%c)\n", bk->passengerName, bk->gender);
    printf(" CNIC      : %s\n", bk->cnic);
    printf(" Mobile    : %s\n", bk->phone);
    printf(" Fare      : Rs %.0f  (%s)\n", bk->amountPaid, bk->payMethod);
    if (bk->status == 0)
        printf(" Refunded  : Rs %.0f\n", bk->refund);
    printf("===========================================\n");
}

/* Admin: passengers of one bus, seat by seat */
void displayPassengers(void)
{
    int id, idx, j, bi, found = 0, cancelled = 0, i;
    const Bus *b;

    if (busCount == 0) {
        printf("\nNo buses available.\n");
        return;
    }

    viewBuses();
    id = readInt("\nEnter Bus ID: ");
    idx = findBusIndex(id);
    if (idx == -1) {
        printf("Bus not found.\n");
        return;
    }
    b = &buses[idx];

    printf("\nPassengers on %s (%s -> %s) on %s at %s\n",
           b->company, b->source, b->destination, b->date, b->departureTime);
    printf("%-5s %-8s %-20s %-6s %-12s %-14s\n",
           "Seat", "Ticket", "Passenger Name", "Gender", "Mobile", "CNIC");
    printf("-----------------------------------------------------------------------\n");

    for (j = 0; j < b->totalSeats; j++) {
        if (b->seatStatus[j] == SEAT_FREE)
            continue;
        bi = findBookingIndex(b->seatBookingId[j]);
        if (bi == -1)
            continue;
        printf("%-5d %-8d %-20.20s %-6c %-12s %-14s\n",
               j + 1, bookings[bi].bookingId, bookings[bi].passengerName,
               bookings[bi].gender, bookings[bi].phone, bookings[bi].cnic);
        found++;
    }

    for (i = 0; i < bookingCount; i++)
        if (bookings[i].busId == b->busId && bookings[i].status == 0)
            cancelled++;

    if (found == 0)
        printf("No passengers booked on this bus.\n");
    else
        printf("\nTotal passengers: %d   (Cancelled tickets: %d)\n", found, cancelled);
}

/* Admin: find a passenger by name */
void searchPassenger(void)
{
    char key[NAME_LEN], k[NAME_LEN], nm[NAME_LEN];
    int i, found = 0;

    if (bookingCount == 0) {
        printf("\nNo bookings yet.\n");
        return;
    }
    readNonEmpty("Enter passenger name to search: ", key, NAME_LEN);
    toLowerStr(key, k);

    for (i = 0; i < bookingCount; i++) {
        toLowerStr(bookings[i].passengerName, nm);
        if (strstr(nm, k) != NULL) {
            if (!found) {
                printf("\n%-8s %-20s %-5s %-4s %-12s %s\n",
                       "Ticket", "Passenger Name", "Bus", "Seat", "Mobile", "Status");
                printf("---------------------------------------------------------------\n");
            }
            printf("%-8d %-20.20s %-5d %-4d %-12s %s\n",
                   bookings[i].bookingId, bookings[i].passengerName,
                   bookings[i].busId, bookings[i].seatNo, bookings[i].phone,
                   bookings[i].status == 1 ? "Confirmed" : "Cancelled");
            found++;
        }
    }
    if (!found)
        printf("No passenger found with that name.\n");
}

/* Customer: see all my tickets using my mobile number (like Bookme "Manage Booking") */
void manageBooking(void)
{
    char phone[16];
    int i, bi, found = 0, id, idx;

    readPhone("\nEnter your mobile number: ", phone);

    for (i = 0; i < bookingCount; i++) {
        if (strcmp(bookings[i].phone, phone) != 0)
            continue;
        if (!found) {
            printf("\n%-8s %-14s %-22s %-11s %-8s %-5s %s\n",
                   "Ticket", "Company", "Route", "Date", "Time", "Seat", "Status");
            printf("-----------------------------------------------------------------------------\n");
        }
        bi = findBusIndex(bookings[i].busId);
        if (bi != -1) {
            char route[110];
            sprintf(route, "%s -> %s", buses[bi].source, buses[bi].destination);
            printf("%-8d %-14.14s %-22.22s %-11s %-8s %-5d %s\n",
                   bookings[i].bookingId, buses[bi].company, route,
                   buses[bi].date, buses[bi].departureTime, bookings[i].seatNo,
                   bookings[i].status == 1 ? "Confirmed" : "Cancelled");
        } else {
            printf("%-8d %-14s %-22s %-11s %-8s %-5d %s\n",
                   bookings[i].bookingId, "(removed)", "-", "-", "-",
                   bookings[i].seatNo,
                   bookings[i].status == 1 ? "Confirmed" : "Cancelled");
        }
        found++;
    }

    if (!found) {
        printf("No bookings found for this mobile number.\n");
        return;
    }

    id = readInt("\nEnter Ticket No. to view full ticket (0 = back): ");
    if (id == 0)
        return;
    idx = findBookingIndex(id);
    if (idx == -1 || strcmp(bookings[idx].phone, phone) != 0) {
        printf("Ticket not found for this mobile number.\n");
        return;
    }
    printTicket(&bookings[idx]);
}