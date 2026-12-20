#include "common.h"

/* Global data used by all files */
Bus     buses[MAX_BUSES];
int     busCount = 0;
Booking bookings[MAX_BOOKINGS];
int     bookingCount = 0;
int     nextBookingId = 1001;

void showMenu(void)
{
    printf("\n==========================================\n");
    printf("          BUS RESERVATION SYSTEM\n");
    printf("==========================================\n");
    printf(" 1. Search Buses\n");
    printf(" 2. Book Ticket\n");
    printf(" 3. Manage My Bookings\n");
    printf(" 4. Cancel Ticket\n");
    printf(" 5. Admin Panel\n");
    printf(" 6. Exit\n");
    printf("==========================================\n");
}

int main(void)
{
    int choice;

    srand((unsigned int)time(NULL));

    if (!loadData()) {          /* first run: load sample buses */
        seedSampleData();
        saveData();
    }

    do {
        showMenu();
        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: searchBuses();    break;
            case 2: bookTicket();     break;
            case 3: manageBooking();  break;
            case 4: cancelTicket();   break;
            case 5: adminPanel();     break;
            case 6:
                saveData();
                printf("Data saved. Thank you for using Bus Reservation System!\n");
                break;
            default:
                printf("Invalid choice. Please enter 1-6.\n");
        }
    } while (choice != 6);

    return 0;
}