#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 100
#define ROOM_FILE "rooms.txt"
#define BOOKING_FILE "bookings.txt"
#define USER_FILE "users.txt"

/* Room status:    0 = Available, 1 = Reserved,   2 = Occupied
   Booking status: 0 = Reserved,  1 = Checked-in, 2 = Checked-out, 3 = Cancelled */
struct Room {
    char name[40];
    int cost;
    int number;
    int status;
};

struct Booking {
    int id;
    int room;
    int nights;
    int total;
    int status;
    char guest[60];
    char phone[25];
};

struct Room rooms[MAX];
struct Booking bookings[MAX];
int roomCount = 0;
int bookingCount = 0;

/* Safely read a validated integer from stdin. */
int inputInt(const char *prompt) {
    char line[128], extra;
    int value;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(line, sizeof line, stdin)) exit(0);
        if (sscanf(line, " %d %c", &value, &extra) == 1) return value;
        puts("Please enter a valid integer.");
    }
}

/* Safely read non-empty text that does not contain the file delimiter '|'. */
void inputText(const char *prompt, char *out, size_t size) {
    for (;;) {
        printf("%s", prompt);
        if (!fgets(out, (int)size, stdin)) exit(0);
        size_t n = strcspn(out, "\n");
        if (out[n] == '\n') {
            out[n] = '\0';
        } else {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
        }
        if (out[0] && !strchr(out, '|')) return;
        puts("Text must not be empty or contain '|'.");
    }
}

/* ---------------- Authentication ---------------- */

int usernameExists(const char *username) {
    FILE *f = fopen(USER_FILE, "r");
    char savedUser[50], savedPass[50];
    if (!f) return 0;
    while (fscanf(f, "%s %s", savedUser, savedPass) == 2) {
        if (strcmp(savedUser, username) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int createAccount() {
    char username[50], password[50], confirm[50];
    puts("\n========== CREATE ACCOUNT ==========");
    inputText("Choose username (no spaces): ", username, sizeof username);
    if (strchr(username, ' ')) { puts("Username cannot contain spaces."); return 0; }
    if (usernameExists(username)) { puts("That username already exists."); return 0; }

    inputText("Choose password (no spaces): ", password, sizeof password);
    if (strchr(password, ' ')) { puts("Password cannot contain spaces."); return 0; }

    inputText("Confirm password: ", confirm, sizeof confirm);
    if (strcmp(password, confirm) != 0) { puts("Passwords do not match."); return 0; }

    FILE *f = fopen(USER_FILE, "a");
    if (!f) { perror(USER_FILE); return 0; }
    int writeOK = fprintf(f, "%s %s\n", username, password) >= 0;
    int closeOK = fclose(f) == 0;
    if (!writeOK || !closeOK) {
        puts("Could not save account.");
        return 0;
    }
    puts("Account created successfully. Please log in.");
    return 1;
}

int login() {
    char username[50], password[50], savedUser[50], savedPass[50];
    puts("\n========== USER LOGIN ==========");
    inputText("Username: ", username, sizeof username);
    inputText("Password: ", password, sizeof password);

    FILE *f = fopen(USER_FILE, "r");
    if (!f) { puts("No accounts found. Please create an account first."); return 0; }
    while (fscanf(f, "%49s %49s", savedUser, savedPass) == 2) {
        if (strcmp(username, savedUser) == 0 && strcmp(password, savedPass) == 0) {
            fclose(f);
            printf("Login successful. Welcome, %s!\n", username);
            return 1;
        }
    }
    fclose(f);
    puts("Invalid username or password.");
    return 0;
}

/* ---------------- Lookup & Status Helpers ---------------- */

int findRoom(int number) {
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].number == number) return i;
    }
    return -1;
}

int findBooking(int id) {
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].id == id) return i;
    }
    return -1;
}

int activeBooking(int room) {
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].room == room && bookings[i].status < 2) return i;
    }
    return -1;
}

const char *roomStatus(int s) {
    if (s == 0) return "Available";
    if (s == 1) return "Reserved";
    return "Occupied";
}

const char *bookingStatus(int s) {
    if (s == 0) return "Reserved";
    if (s == 1) return "Checked-in";
    if (s == 2) return "Checked-out";
    return "Cancelled";
}

/* ---------------- File Persistence ---------------- */

void saveRooms() {
    FILE *f = fopen(ROOM_FILE, "w");
    if (!f) { perror(ROOM_FILE); return; }
    for (int i = 0; i < roomCount; i++) {
        if (fprintf(f, "%d|%d|%d|%s\n", rooms[i].number, rooms[i].cost,
                    rooms[i].status, rooms[i].name) < 0) {
            perror("Writing rooms.txt");
            break;
        }
    }
    if (fclose(f) != 0) perror("Closing rooms.txt");
}

void saveBookings() {
    FILE *f = fopen(BOOKING_FILE, "w");
    if (!f) { perror(BOOKING_FILE); return; }
    for (int i = 0; i < bookingCount; i++) {
        if (fprintf(f, "%d|%d|%d|%d|%d|%s|%s\n", bookings[i].id,
                    bookings[i].room, bookings[i].nights, bookings[i].total,
                    bookings[i].status, bookings[i].guest, bookings[i].phone) < 0) {
            perror("Writing bookings.txt");
            break;
        }
    }
    if (fclose(f) != 0) perror("Closing bookings.txt");
}

void loadData() {
    FILE *f = fopen(ROOM_FILE, "r");
    char line[256];

    if (f) {
        while (roomCount < MAX && fgets(line, sizeof line, f)) {
            struct Room r;
            int fields = sscanf(line, "%d|%d|%d|%39[^\r\n]",
                                &r.number, &r.cost, &r.status, r.name);

            if (fields == 4 && r.number > 0 && r.cost > 0 &&
                r.status >= 0 && r.status <= 2 && findRoom(r.number) < 0) {
                rooms[roomCount++] = r;
                continue;
            }

            /* Support legacy format: roomType cost roomNumber availability(1/0) */
            int available;
            if (sscanf(line, " %39s %d %d %d", r.name, &r.cost,
                       &r.number, &available) == 4 &&
                r.number > 0 && r.cost > 0 &&
                (available == 0 || available == 1) &&
                findRoom(r.number) < 0) {
                r.status = available ? 0 : 2;
                rooms[roomCount++] = r;
            }
        }
        fclose(f);
    }

    f = fopen(BOOKING_FILE, "r");
    if (f) {
        while (bookingCount < MAX && fgets(line, sizeof line, f)) {
            struct Booking b;
            if (sscanf(line, "%d|%d|%d|%d|%d|%59[^|]|%24[^\r\n]",
                       &b.id, &b.room, &b.nights, &b.total, &b.status,
                       b.guest, b.phone) == 7 &&
                b.id > 0 && b.room > 0 && b.nights > 0 && b.total >= 0 &&
                b.status >= 0 && b.status <= 3 && findBooking(b.id) < 0) {
                bookings[bookingCount++] = b;
            }
        }
        fclose(f);
    }

    /* Keep room status in sync with active (Reserved / Checked-in) bookings. */
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].status < 2) {
            int r = findRoom(bookings[i].room);
            if (r >= 0) rooms[r].status = (bookings[i].status == 0) ? 1 : 2;
        }
    }
}

/* ---------------- Room Operations ---------------- */

void displayRooms() {
    if (!roomCount) { puts("No rooms found."); return; }
    puts("\nRoom No. | Type                 | Rate/night | Status");
    puts("----------------------------------------------------------");
    for (int i = 0; i < roomCount; i++) {
        printf("%-8d | %-20s | %-10d | %s\n",
               rooms[i].number, rooms[i].name, rooms[i].cost, roomStatus(rooms[i].status));
    }
}

void addRoom() {
    if (roomCount >= MAX) { puts("Room limit reached."); return; }
    struct Room r;
    r.number = inputInt("Room number: ");
    if (r.number <= 0 || findRoom(r.number) >= 0) {
        puts("Invalid or duplicate room number.");
        return;
    }
    inputText("Room type/name: ", r.name, sizeof r.name);
    r.cost = inputInt("Price per night: ");
    if (r.cost <= 0) { puts("Price must be positive."); return; }
    r.status = 0;
    rooms[roomCount++] = r;
    saveRooms();
    puts("Room added.");
}

void editRoom() {
    int i = findRoom(inputInt("Room number to edit: "));
    if (i < 0) { puts("Room not found."); return; }
    inputText("New room type/name: ", rooms[i].name, sizeof rooms[i].name);
    int cost = inputInt("New price per night: ");
    if (cost <= 0) {
        puts("Invalid price; old price retained.");
    } else {
        rooms[i].cost = cost;
    }
    saveRooms();
    puts("Room updated.");
}

void deleteRoom() {
    int i = findRoom(inputInt("Room number to delete: "));
    if (i < 0) { puts("Room not found."); return; }
    if (activeBooking(rooms[i].number) >= 0) {
        puts("Cannot delete a room with an active booking.");
        return;
    }
    for (int j = i; j < roomCount - 1; j++) rooms[j] = rooms[j + 1];
    roomCount--;
    saveRooms();
    puts("Room deleted.");
}

void searchRoom() {
    int i = findRoom(inputInt("Room number to search: "));
    if (i < 0) { puts("Room not found."); return; }
    printf("Room %d | %s | %d per night | %s\n",
           rooms[i].number, rooms[i].name, rooms[i].cost, roomStatus(rooms[i].status));
}

void sortRooms() {
    int choice = inputInt("Sort by 1.Name 2.Cost 3.Room number 4.Status: ");
    if (choice < 1 || choice > 4) { puts("Invalid choice."); return; }
    for (int i = 0; i < roomCount; i++) {
        for (int j = 0; j < roomCount - i - 1; j++) {
            int swap = (choice == 1) ? strcmp(rooms[j].name, rooms[j + 1].name) > 0 :
                       (choice == 2) ? rooms[j].cost > rooms[j + 1].cost :
                       (choice == 3) ? rooms[j].number > rooms[j + 1].number :
                                       rooms[j].status > rooms[j + 1].status;
            if (swap) {
                struct Room t = rooms[j];
                rooms[j] = rooms[j + 1];
                rooms[j + 1] = t;
            }
        }
    }
    saveRooms();
    displayRooms();
}

/* ---------------- Booking Operations ---------------- */

void reserveRoom() {
    if (bookingCount >= MAX) { puts("Booking limit reached."); return; }
    int room = inputInt("Room number to reserve: ");
    int i = findRoom(room);
    if (i < 0 || rooms[i].status != 0) {
        puts("Room not found or unavailable.");
        return;
    }

    struct Booking b;
    b.room = room;
    b.nights = inputInt("Number of nights: ");
    if (b.nights <= 0 || (long long)b.nights * rooms[i].cost > 2147483647LL) {
        puts("Invalid number of nights or bill too large.");
        return;
    }

    inputText("Guest name: ", b.guest, sizeof b.guest);
    inputText("Guest phone: ", b.phone, sizeof b.phone);

    b.id = 1;
    for (int j = 0; j < bookingCount; j++) {
        if (bookings[j].id >= b.id) b.id = bookings[j].id + 1;
    }
    b.total = b.nights * rooms[i].cost;
    b.status = 0;
    bookings[bookingCount++] = b;
    rooms[i].status = 1;
    saveBookings();
    saveRooms();
    printf("Reservation confirmed. Booking ID: %d | Estimated bill: %d\n", b.id, b.total);
}

void checkIn() {
    int i = findBooking(inputInt("Booking ID for check-in: "));
    if (i < 0 || bookings[i].status != 0) { puts("No pending reservation found."); return; }
    int r = findRoom(bookings[i].room);
    if (r < 0 || rooms[r].status != 1) { puts("Room state error."); return; }
    bookings[i].status = 1;
    rooms[r].status = 2;
    saveBookings();
    saveRooms();
    puts("Guest checked in.");
}

void checkOut() {
    int i = findBooking(inputInt("Booking ID for check-out: "));
    if (i < 0 || bookings[i].status != 1) { puts("No checked-in booking found."); return; }
    int r = findRoom(bookings[i].room);
    if (r < 0) { puts("Room missing."); return; }
    printf("\n--- BILL ---\nGuest: %s\nRoom: %d\nNights: %d\nTotal due: %d\n",
           bookings[i].guest, bookings[i].room, bookings[i].nights, bookings[i].total);
    bookings[i].status = 2;
    rooms[r].status = 0;
    saveBookings();
    saveRooms();
    puts("Checked out. Room available again.");
}

void cancelReservation() {
    int i = findBooking(inputInt("Booking ID to cancel: "));
    if (i < 0 || bookings[i].status != 0) {
        puts("Only pending reservations can be cancelled.");
        return;
    }
    int r = findRoom(bookings[i].room);
    bookings[i].status = 3; /* Cancelled */
    bookings[i].total = 0;
    if (r >= 0) rooms[r].status = 0;
    saveBookings();
    saveRooms();
    puts("Reservation cancelled.");
}

void displayBookings() {
    if (!bookingCount) { puts("No bookings found."); return; }
    for (int i = 0; i < bookingCount; i++) {
        printf("ID:%d | Guest:%s | Phone:%s | Room:%d | Nights:%d | Bill:%d | %s\n",
               bookings[i].id, bookings[i].guest, bookings[i].phone,
               bookings[i].room, bookings[i].nights, bookings[i].total,
               bookingStatus(bookings[i].status));
    }
}

void report() {
    int available = 0, reserved = 0, occupied = 0;
    long long revenue = 0;
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].status == 0) available++;
        else if (rooms[i].status == 1) reserved++;
        else occupied++;
    }
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].status == 2) revenue += bookings[i].total;
    }
    printf("Total rooms: %d | Available: %d | Reserved: %d | Occupied: %d\n",
           roomCount, available, reserved, occupied);
    printf("Completed checkout bill total (not payment verified): %lld\n", revenue);
}

/* ---------------- Main Menu ---------------- */

int main() {
    loadData();
    for (;;) {
        int authenticated = 0;
        while (!authenticated) {
            puts("\n========== HOTEL MANAGEMENT SYSTEM ==========");
            puts("1. Create account");
            puts("2. Login");
            puts("0. Exit");
            int authChoice = inputInt("Choose an option: ");
            switch (authChoice) {
                case 1: createAccount(); break;
                case 2: authenticated = login(); break;
                case 0: puts("Goodbye!"); return 0;
                default: puts("Invalid choice.");
            }
        }

        while (authenticated) {
            puts("\n========== HOTEL MANAGEMENT SYSTEM ==========");
            puts("1.Add room  2.Edit room  3.Delete room  4.Search room");
            puts("5.Sort rooms  6.Display rooms  7.Reserve room");
            puts("8.Check-in  9.Check-out  10.Cancel reservation");
            puts("11.Display bookings  12.Report  13.Logout  0.Exit");
            int choice = inputInt("Enter choice: ");
            switch (choice) {
                case 1: addRoom(); break;
                case 2: editRoom(); break;
                case 3: deleteRoom(); break;
                case 4: searchRoom(); break;
                case 5: sortRooms(); break;
                case 6: displayRooms(); break;
                case 7: reserveRoom(); break;
                case 8: checkIn(); break;
                case 9: checkOut(); break;
                case 10: cancelReservation(); break;
                case 11: displayBookings(); break;
                case 12: report(); break;
                case 13: authenticated = 0; puts("Logged out successfully."); break;
                case 0: puts("Goodbye!"); return 0;
                default: puts("Invalid menu choice.");
            }
        }
    }
}
