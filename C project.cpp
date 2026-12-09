
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_DRIVERS 100
#define MAX_TRIPS 5000
#define NAME_SIZE 50

#define BASE_FARE 30.0
#define RATE_PER_KM 10.0
#define DISCOUNT_RATE 10.0

// STRUCTURES

struct Driver {
    int id;
    char name[NAME_SIZE];
    int x, y;
    int available;
};

struct Trip {
    int tripId;
    char passenger[NAME_SIZE];
    int driverId;

    int pickupX, pickupY;
    int dropX, dropY;

    int year, month, day;
    int monthKey;

    double distance;
    double fare;
    double discount;
    double finalFare;

    int status;
};

// GLOBAL VARIABLES

struct Driver drivers[MAX_DRIVERS];
struct Trip trips[MAX_TRIPS];

int driverCount = 0;
int tripCount = 0;
int nextTripId = 101;

// INPUT FUNCTIONS

void readLine(char str[], int size) {
    fgets(str, size, stdin);
    str[strcspn(str, "\n")] = '\0';
}

int readInt(char message[]) {
    char input[100];
    char extra;

    int value;

    while (1) {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            continue;
        }

        if (sscanf(input, "%d %c", &value, &extra) == 1) {
            return value;
        }

        printf("Invalid input! Enter an integer.\n");
    }
}

// FILE HANDLING

void saveDrivers() {
    FILE *fp = fopen("drivers.dat", "wb");

    if (fp == NULL) {
        printf("Error saving drivers!\n");
        return;
    }

    fwrite(&driverCount, sizeof(int), 1, fp);
    fwrite(drivers, sizeof(struct Driver), driverCount, fp);

    fclose(fp);
}

void saveTrips() {
    FILE *fp = fopen("trips.dat", "wb");

    if (fp == NULL) {
        printf("Error saving trips!\n");
        return;
    }

    fwrite(&tripCount, sizeof(int), 1, fp);
    fwrite(&nextTripId, sizeof(int), 1, fp);
    fwrite(trips, sizeof(struct Trip), tripCount, fp);

    fclose(fp);
}

void loadData() {
    FILE *fp;

    fp = fopen("drivers.dat", "rb");

    if (fp != NULL) {
        if (fread(&driverCount, sizeof(int), 1, fp) != 1 ||
            driverCount < 0 || driverCount > MAX_DRIVERS) {
            driverCount = 0;
        }
        else if (fread(drivers, sizeof(struct Driver),
                       driverCount, fp) != (size_t)driverCount) {
            driverCount = 0;
        }

        fclose(fp);
    }

    fp = fopen("trips.dat", "rb");

    if (fp != NULL) {
        if (fread(&tripCount, sizeof(int), 1, fp) != 1 ||
            fread(&nextTripId, sizeof(int), 1, fp) != 1 ||
            tripCount < 0 || tripCount > MAX_TRIPS) {
            tripCount = 0;
            nextTripId = 101;
        }
        else if (fread(trips, sizeof(struct Trip),
                       tripCount, fp) != (size_t)tripCount) {
            tripCount = 0;
            nextTripId = 101;
        }

        fclose(fp);
    }
}

// DATE FUNCTION

void getCurrentDate(int *year, int *month, int *day) {
    time_t now = time(NULL);
    struct tm *date = localtime(&now);

    *year = date->tm_year + 1900;
    *month = date->tm_mon + 1;
    *day = date->tm_mday;
}

// ADD DRIVER

void addDriver() {
    if (driverCount >= MAX_DRIVERS) {
        printf("Driver limit reached!\n");
        return;
    }

    struct Driver *d = &drivers[driverCount];

    d->id = 1;

    if (driverCount > 0) {
        d->id = drivers[driverCount - 1].id + 1;
    }

    printf("\nEnter driver name: ");
    readLine(d->name, NAME_SIZE);

    if (strlen(d->name) == 0) {
        printf("Name cannot be empty!\n");
        return;
    }

    d->x = readInt("Enter X coordinate: ");
    d->y = readInt("Enter Y coordinate: ");

    d->available = 1;

    driverCount++;

    saveDrivers();

    printf("\nDriver added successfully!\n");
    printf("Driver ID: %d\n", d->id);
}

// VIEW DRIVERS

void viewDrivers() {
    int i;

    printf("\n========== DRIVER DETAILS ==========\n");

    if (driverCount == 0) {
        printf("No drivers available.\n");
        return;
    }

    printf("%-8s %-20s %-15s %-10s\n",
           "ID", "Name", "Location", "Status");

    for (i = 0; i < driverCount; i++) {
        printf("%-8d %-20s (%d,%d)       %s\n",
               drivers[i].id,
               drivers[i].name,
               drivers[i].x,
               drivers[i].y,
               drivers[i].available ? "Free" : "Busy");
    }
}

// UPDATE DRIVER LOCATION

void updateDriverLocation() {
    int id, i;

    id = readInt("\nEnter Driver ID: ");

    for (i = 0; i < driverCount; i++) {
        if (drivers[i].id == id) {

            if (!drivers[i].available) {
                printf("Driver is currently busy!\n");
                return;
            }

            drivers[i].x = readInt("Enter new X coordinate: ");
            drivers[i].y = readInt("Enter new Y coordinate: ");

            saveDrivers();

            printf("Location updated successfully!\n");
            return;
        }
    }

    printf("Driver not found!\n");
}

// MANHATTAN DISTANCE

int calculateDistance(int x1, int y1, int x2, int y2) {
    return abs(x1 - x2) + abs(y1 - y2);
}

// MONTHLY TRIP COUNT

int getMonthlyTrips(char passenger[], int monthKey) {
    int count = 0;
    int i;

    for (i = 0; i < tripCount; i++) {
        if (trips[i].monthKey == monthKey &&
            strcmp(trips[i].passenger, passenger) == 0) {
            count++;
        }
    }

    return count;
}

// BOOK CAB

void bookCab() {
    char passenger[NAME_SIZE];

    int px, py, dx, dy;
    int nearestIndex = -1;

    int minDistance = 2147483647;
    int distance, tripDistance;

    int year, month, day;
    int monthKey;
    int previousTrips;

    int i;

    double fare, discount = 0, finalFare;

    if (driverCount == 0) {
        printf("\nNo drivers registered!\n");
        return;
    }

    if (tripCount >= MAX_TRIPS) {
        printf("Trip storage limit reached!\n");
        return;
    }

    printf("\nEnter passenger name: ");
    readLine(passenger, NAME_SIZE);

    if (strlen(passenger) == 0) {
        printf("Passenger name cannot be empty!\n");
        return;
    }

    px = readInt("Enter pickup X coordinate: ");
    py = readInt("Enter pickup Y coordinate: ");

    dx = readInt("Enter drop X coordinate: ");
    dy = readInt("Enter drop Y coordinate: ");

    // FIND NEAREST AVAILABLE DRIVER

    for (i = 0; i < driverCount; i++) {

        if (drivers[i].available == 1) {

            distance = calculateDistance(
                drivers[i].x,
                drivers[i].y,
                px,
                py
            );

            if (distance < minDistance) {
                minDistance = distance;
                nearestIndex = i;
            }
        }
    }

    if (nearestIndex == -1) {
        printf("\nSorry! No free drivers available.\n");
        return;
    }

    // CALCULATE TRIP DISTANCE

    tripDistance = calculateDistance(px, py, dx, dy);

    // CALCULATE FARE

    fare = BASE_FARE + (tripDistance * RATE_PER_KM);

    // GET CURRENT DATE

    getCurrentDate(&year, &month, &day);

    monthKey = year * 100 + month;

    // CHECK MONTHLY BOOKINGS

    previousTrips = getMonthlyTrips(passenger, monthKey);

    // DISCOUNT FROM SIXTH BOOKING

    if (previousTrips >= 5) {
        discount = fare * DISCOUNT_RATE / 100;
    }

    finalFare = fare - discount;

    // ASSIGN DRIVER

    struct Driver *d = &drivers[nearestIndex];

    d->available = 0;

    // STORE TRIP DETAILS

    struct Trip *t = &trips[tripCount];

    t->tripId = nextTripId++;

    strcpy(t->passenger, passenger);

    t->driverId = d->id;

    t->pickupX = px;
    t->pickupY = py;

    t->dropX = dx;
    t->dropY = dy;

    t->year = year;
    t->month = month;
    t->day = day;

    t->monthKey = monthKey;

    t->distance = tripDistance;
    t->fare = fare;
    t->discount = discount;
    t->finalFare = finalFare;

    t->status = 0;

    tripCount++;

    saveDrivers();
    saveTrips();

    // DISPLAY BOOKING DETAILS

    printf("\n======= CAB BOOKING SUCCESSFUL =======\n");

    printf("Trip ID         : %d\n", t->tripId);
    printf("Passenger       : %s\n", passenger);

    printf("Driver Name     : %s\n", d->name);
    printf("Driver ID       : %d\n", d->id);

    printf("Driver Location : (%d,%d)\n", d->x, d->y);

    printf("Pickup Location : (%d,%d)\n", px, py);
    printf("Drop Location   : (%d,%d)\n", dx, dy);

    printf("Distance        : %d km\n", tripDistance);

    printf("Base Fare       : Rs. %.2f\n", fare);
    printf("Discount        : Rs. %.2f\n", discount);
    printf("Final Fare      : Rs. %.2f\n", finalFare);

    printf("Trip Status     : Active\n");

    printf("\nDriver successfully assigned!\n");
}

// COMPLETE TRIP

void completeTrip() {
    int id, i, j;

    id = readInt("\nEnter Trip ID to complete: ");

    for (i = 0; i < tripCount; i++) {

        if (trips[i].tripId == id) {

            if (trips[i].status == 1) {
                printf("Trip is already completed!\n");
                return;
            }

            trips[i].status = 1;

            for (j = 0; j < driverCount; j++) {

                if (drivers[j].id == trips[i].driverId) {

                    drivers[j].available = 1;

                    drivers[j].x = trips[i].dropX;
                    drivers[j].y = trips[i].dropY;

                    break;
                }
            }

            saveDrivers();
            saveTrips();

            printf("\nTrip completed successfully!\n");
            printf("Driver is now available.\n");

            return;
        }
    }

    printf("Trip ID not found!\n");
}

// VIEW ALL TRIP HISTORY

void viewTripHistory() {
    int i;

    printf("\n========== ALL TRIP HISTORY ==========\n");

    if (tripCount == 0) {
        printf("No trips found.\n");
        return;
    }

    for (i = 0; i < tripCount; i++) {

        printf("\nTrip ID      : %d\n", trips[i].tripId);
        printf("Passenger    : %s\n", trips[i].passenger);
        printf("Driver ID    : %d\n", trips[i].driverId);

        printf("Date         : %02d-%02d-%04d\n",
               trips[i].day,
               trips[i].month,
               trips[i].year);

        printf("Distance     : %.2f km\n", trips[i].distance);

        printf("Fare         : Rs. %.2f\n", trips[i].fare);
        printf("Discount     : Rs. %.2f\n", trips[i].discount);

        printf("Final Fare   : Rs. %.2f\n", trips[i].finalFare);

        printf("Status       : %s\n",
               trips[i].status ? "Completed" : "Active");

        printf("--------------------------------------\n");
    }
}

// PASSENGER HISTORY

void passengerHistory() {
    char name[NAME_SIZE];

    int i, found = 0;

    printf("\nEnter passenger name: ");
    readLine(name, NAME_SIZE);

    printf("\n========== PASSENGER HISTORY ==========\n");

    for (i = 0; i < tripCount; i++) {

        if (strcmp(trips[i].passenger, name) == 0) {

            printf("\nTrip ID : %d\n", trips[i].tripId);

            printf("Date    : %02d-%02d-%04d\n",
                   trips[i].day,
                   trips[i].month,
                   trips[i].year);

            printf("Fare    : Rs. %.2f\n", trips[i].finalFare);

            printf("Status  : %s\n",
                   trips[i].status ? "Completed" : "Active");

            found = 1;
        }
    }

    if (!found) {
        printf("No booking history found.\n");
    }
}

// MONTHLY REVENUE

void monthlyRevenue() {
    int year, month;
    int monthKey;

    int i, count = 0;

    double revenue = 0;

    year = readInt("\nEnter year: ");
    month = readInt("Enter month (1-12): ");

    if (month < 1 || month > 12) {
        printf("Invalid month!\n");
        return;
    }

    monthKey = year * 100 + month;

    for (i = 0; i < tripCount; i++) {

        if (trips[i].monthKey == monthKey &&
            trips[i].status == 1) {

            revenue += trips[i].finalFare;
            count++;
        }
    }

    printf("\n========== MONTHLY REVENUE ==========\n");

    printf("Month           : %02d/%d\n", month, year);
    printf("Completed Trips : %d\n", count);
    printf("Total Revenue   : Rs. %.2f\n", revenue);
}

// MAIN FUNCTION

int main() {

    int choice;

    loadData();

    printf("\n====================================\n");
    printf("        CAB BOOKING DESK\n");
    printf("        PPS HACKATHON 2026-27\n");
    printf("====================================\n");

    do {

        printf("\n========== MAIN MENU ==========\n");

        printf("1. Add Driver\n");
        printf("2. View All Drivers\n");
        printf("3. Update Driver Location\n");
        printf("4. Book a Cab\n");
        printf("5. Complete Trip\n");
        printf("6. View All Trip History\n");
        printf("7. View Passenger History\n");
        printf("8. View Monthly Revenue\n");
        printf("9. Exit\n");

        printf("===============================\n");

        choice = readInt("Enter your choice: ");

        switch (choice) {

            case 1:
                addDriver();
                break;

            case 2:
                viewDrivers();
                break;

            case 3:
                updateDriverLocation();
                break;

            case 4:
                bookCab();
                break;

            case 5:
                completeTrip();
                break;

            case 6:
                viewTripHistory();
                break;

            case 7:
                passengerHistory();
                break;

            case 8:
                monthlyRevenue();
                break;

            case 9:
                printf("\nThank you for using Cab Booking Desk!\n");
                break;

            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while (choice != 9);

    saveDrivers();
    saveTrips();

    return 0;
}

