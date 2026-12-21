#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#endif

#define MAX_MOVIES 100
#define MAX_SHOWS 200
#define MAX_BOOKINGS 2000
#define SEATS 50

/* Movie Ticket Booking System - Dev-C++ compatible C program */

typedef struct {
    int id;
    char name[60];
    char genre[30];
    int duration;
} Movie;

typedef struct {
    int id;
    int movieId;
    char date[15];       /* Format: DD-MM-YYYY */
    char time[15];       /* Example: 10:30 AM */
    float price;
    int booked[SEATS];   /* 0 = available, 1 = booked */
} Show;

typedef struct {
    int id;
    int showId;
    int seatNo;
    char customer[60];
    char phone[20];
    float amount;
    int active;          /* 1 = active, 0 = cancelled */
} Booking;

Movie movies[MAX_MOVIES];
Show shows[MAX_SHOWS];
Booking bookings[MAX_BOOKINGS];
int movieCount = 0, showCount = 0, bookingCount = 0;
/* Temporary seat holds: 5 minutes, kept in memory for this single-computer version. */
time_t seatHoldUntil[MAX_SHOWS][SEATS];

void loadData(void);
void saveData(void);
void clearInput(void);
void readLine(char text[], int size);
int readTimedLine(char text[], int size, time_t deadline);
int validCustomerName(const char text[]);
int validPhoneNumber(const char text[]);
int findMovieIndex(int id);
int findShowIndex(int id);
int findBookingIndex(int id);
void mainMenu(void);
int receptionistLogin(void);
int managerLogin(void);
void setupPasswords(void);
void readPassword(char password[], int size);
unsigned long long hashPassword(const char password[], unsigned long long salt);
int verifyPassword(int role);
void receptionistMenu(void);
void managerMenu(void);
void viewMovies(void);
void viewShows(void);
void checkSeats(void);
void displaySeatLayout(int showIndex);
void setSeatColor(int status);
void bookTicket(void);
void cancelTicket(void);
void searchBooking(void);
void printTicket(void);
void addMovie(void);
void updateMovie(void);
void deleteMovie(void);
void addShow(void);
void updateShow(void);
void deleteShow(void);
void viewAllBookings(void);
void salesReport(void);

void loadData(void) {
    FILE *fp;
    fp = fopen("movies.dat", "rb");
    if (fp != NULL) {
        movieCount = (int)fread(movies, sizeof(Movie), MAX_MOVIES, fp);
        fclose(fp);
    }
    fp = fopen("shows.dat", "rb");
    if (fp != NULL) {
        showCount = (int)fread(shows, sizeof(Show), MAX_SHOWS, fp);
        fclose(fp);
    }
    fp = fopen("bookings.dat", "rb");
    if (fp != NULL) {
        bookingCount = (int)fread(bookings, sizeof(Booking), MAX_BOOKINGS, fp);
        fclose(fp);
    }
}

void saveData(void) {
    FILE *fp;
    fp = fopen("movies.dat", "wb");
    if (fp != NULL) {
        fwrite(movies, sizeof(Movie), movieCount, fp);
        fclose(fp);
    } else printf("Warning: could not save movies.dat\\n");

    fp = fopen("shows.dat", "wb");
    if (fp != NULL) {
        fwrite(shows, sizeof(Show), showCount, fp);
        fclose(fp);
    } else printf("Warning: could not save shows.dat\\n");

    fp = fopen("bookings.dat", "wb");
    if (fp != NULL) {
        fwrite(bookings, sizeof(Booking), bookingCount, fp);
        fclose(fp);
    } else printf("Warning: could not save bookings.dat\\n");
}

void clearInput(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { }
}

void readLine(char text[], int size) {
    if (fgets(text, size, stdin) != NULL) {
        text[strcspn(text, "\n")] = '\0';
    }
}

int validCustomerName(const char text[]) {
    int i, hasLetter = 0;
    for (i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) hasLetter = 1;
        else if (c != ' ') return 0;
    }
    return hasLetter;
}

int validPhoneNumber(const char text[]) {
    int i;
    /* Accept Nepal mobile numbers with 10 digits starting with 97 or 98. */
    if (strlen(text) != 10) return 0;
    if (!((text[0] == '9' && text[1] == '7') ||
          (text[0] == '9' && text[1] == '8'))) return 0;
    for (i = 0; i < 10; i++) {
        if (text[i] < '0' || text[i] > '9') return 0;
    }
    return 1;
}

/* Reads a line while updating the five-minute countdown. Dev-C++/Windows uses
   non-blocking keyboard input so the timer continues while the user types. */
int readTimedLine(char text[], int size, time_t deadline) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD timerPos, inputPos, currentPos;
    DWORD written;
    int len = 0, ch, remaining, lastShown = -1;
    time_t now;

    /* Keep the countdown and the typed text on two fixed console rows.
       Redraw only the countdown row; never print it over the input row. */
    GetConsoleScreenBufferInfo(h, &info);
    timerPos = info.dwCursorPosition;
    printf("Time remaining: 05:00\n");
    printf(" > ");
    GetConsoleScreenBufferInfo(h, &info);
    inputPos = info.dwCursorPosition;
    text[0] = '\0';

    while (1) {
        COORD cursorToRestore;
        now = time(NULL);
        remaining = (int)difftime(deadline, now);
        if (remaining < 0) remaining = 0;

        if (remaining != lastShown) {
            GetConsoleScreenBufferInfo(h, &info);
            cursorToRestore = info.dwCursorPosition;
            SetConsoleCursorPosition(h, timerPos);
            printf("Time remaining: %02d:%02d   ", remaining / 60, remaining % 60);
            SetConsoleCursorPosition(h, cursorToRestore);
            lastShown = remaining;
        }

        if (now >= deadline) {
            printf("\n\nSeat hold expired. Booking cancelled.\n");
            text[0] = '\0';
            return 0;
        }

        if (_kbhit()) {
            ch = _getch();
            if (ch == 0 || ch == 224) {
                (void)_getch(); /* Ignore extended keys. */
            } else if (ch == 13) {
                text[len] = '\0';
                printf("\n");
                return 1;
            } else if (ch == 8) {
                if (len > 0) len--;
            } else if (ch >= 32 && ch <= 126 && len < size - 1) {
                text[len++] = (char)ch;
            }

            text[len] = '\0';
            /* Redraw the input at its original position to prevent drift. */
            GetConsoleScreenBufferInfo(h, &info);
            currentPos = info.dwCursorPosition;
            SetConsoleCursorPosition(h, inputPos);
            FillConsoleOutputCharacterA(h, ' ', (DWORD)(size + 4), inputPos, &written);
            SetConsoleCursorPosition(h, inputPos);
            printf("%s", text);
            GetConsoleScreenBufferInfo(h, &info);
            currentPos = info.dwCursorPosition;
            (void)currentPos;
        } else {
            Sleep(50);
        }
    }
#else
    /* Portable fallback: normal line input; countdown is checked after entry. */
    readLine(text, size);
    return time(NULL) < deadline;
#endif
}

int findMovieIndex(int id) {
    int i;
    for (i = 0; i < movieCount; i++)
        if (movies[i].id == id) return i;
    return -1;
}

int findShowIndex(int id) {
    int i;
    for (i = 0; i < showCount; i++)
        if (shows[i].id == id) return i;
    return -1;
}

int findBookingIndex(int id) {
    int i;
    for (i = 0; i < bookingCount; i++)
        if (bookings[i].id == id) return i;
    return -1;
}

void viewMovies(void) {
    int i;
    printf("\n---------------- MOVIE LIST ----------------\n");
    if (movieCount == 0) {
        printf("No movies available. Ask the manager to add movies.\n");
        return;
    }
    printf("%-8s %-30s %-18s %-10s\n", "ID", "Movie Name", "Genre", "Minutes");
    for (i = 0; i < movieCount; i++)
        printf("%-8d %-30s %-18s %-10d\n", movies[i].id, movies[i].name,
               movies[i].genre, movies[i].duration);
}

void viewShows(void) {
    int i, m;
    printf("\n---------------- SHOW LIST ----------------\n");
    if (showCount == 0) {
        printf("No shows have been added.\n");
        return;
    }
    printf("%-8s %-25s %-15s %-15s %-10s\n", "Show ID", "Movie", "Date", "Time", "Price");
    for (i = 0; i < showCount; i++) {
        m = findMovieIndex(shows[i].movieId);
        if (m >= 0)
            printf("%-8d %-25s %-15s %-15s Rs.%-7.2f\n", shows[i].id,
                   movies[m].name, shows[i].date, shows[i].time, shows[i].price);
    }
}

/* status: 0=available (green), 1=booked (red), 2=held (blue) */
void setSeatColor(int status) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    if (status == 0) color = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    else if (status == 1) color = FOREGROUND_RED | FOREGROUND_INTENSITY;
    else if (status == 2) color = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    SetConsoleTextAttribute(h, color);
#else
    if (status == 0) printf("\033[32m");
    else if (status == 1) printf("\033[31m");
    else if (status == 2) printf("\033[34m");
    else printf("\033[0m");
#endif
}

void displaySeatLayout(int showIndex) {
    int i, r, c, line, status[SEATS];
    int available = 0, booked = 0, held = 0;
    time_t now = time(NULL);

    /* Work out the status of every seat first. */
    for (i = 0; i < SEATS; i++) {
        if (shows[showIndex].booked[i]) {
            status[i] = 1; booked++;
        } else if (seatHoldUntil[showIndex][i] > now) {
            status[i] = 2; held++;
        } else {
            status[i] = 0; available++;
            seatHoldUntil[showIndex][i] = 0;
        }
    }

    printf("\n====================== SCREEN ======================\n");
    printf("                 FRONT OF THE CINEMA\n\n");
    printf("                    SEAT LAYOUT\n\n");

    /* Each seat is a small chair, 8 characters wide and 3 lines tall:
          .----.
         _| 01 |_
         |______|
       Every line of every row starts with the same indent, so all rows align. */
    for (r = 0; r < SEATS / 5; r++) {
        for (line = 0; line < 3; line++) {
            printf("    ");
            for (c = 0; c < 5; c++) {
                i = r * 5 + c;
                setSeatColor(status[i]);
                if (line == 0)      printf(" .----. ");
                else if (line == 1) printf("_| %02d |_", i + 1);
                else                printf("|______|");
                setSeatColor(3);
                if (c < 4) printf(" ");
            }
            printf("\n");
        }
    }

    printf("\n");
    setSeatColor(1); printf("[RED] Booked"); setSeatColor(3);
    printf("    ");
    setSeatColor(0); printf("[GREEN] Available"); setSeatColor(3);
    printf("    ");
    setSeatColor(2); printf("[BLUE] Held"); setSeatColor(3);
    printf("\nAvailable: %d | Booked: %d | Held: %d | Total: %d\n",
           available, booked, held, SEATS);
}

void checkSeats(void) {
    int id, index;
    viewShows();
    printf("\nEnter Show ID: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();
    index = findShowIndex(id);
    if (index < 0) { printf("Show not found.\n"); return; }
    displaySeatLayout(index);
}

void bookTicket(void) {
    int showId, index, i, bookingId, seat, seatCount = 0;
    int selected[SEATS], used[SEATS] = {0};
    char seatLine[256], *token;
    time_t deadline;
    Booking b;

    if (bookingCount >= MAX_BOOKINGS) {
        printf("Booking storage is full.\n");
        return;
    }

    viewShows();
    printf("\nEnter Show ID: ");
    if (scanf("%d", &showId) != 1) {
        clearInput();
        printf("Invalid input.\n");
        return;
    }
    clearInput();
    index = findShowIndex(showId);
    if (index < 0) {
        printf("Show not found.\n");
        return;
    }

    displaySeatLayout(index);
    printf("\nEnter all seat numbers separated by spaces or commas.\n");
    printf("Example: 1 2 3  or  1,2,3   (enter 0 to go back)\n");
    while (1) {
        int valid = 1;
        seatCount = 0;
        memset(used, 0, sizeof(used));

        printf("Seats to book (1-%d): ", SEATS);
        readLine(seatLine, sizeof(seatLine));
        if (feof(stdin)) return;

        token = strtok(seatLine, " ,\t");
        if (token == NULL) {
            printf("No seat numbers entered. Please enter at least one seat.\n");
            continue;
        }
        if (strcmp(token, "0") == 0) {
            printf("Booking cancelled.\n");
            return;
        }

        while (token != NULL && valid) {
            char *endptr;
            long value = strtol(token, &endptr, 10);
            if (*endptr != '\0' || value < 1 || value > SEATS) {
                printf("\nInvalid seat entry '%s'. Use seat numbers from 1 to %d. Please try again.\n", token, SEATS);
                valid = 0;
            } else {
                seat = (int)value;
                if (used[seat - 1]) {
                    printf("\nSeat %02d was entered more than once. Please try again.\n", seat);
                    valid = 0;
                } else if (shows[index].booked[seat - 1]) {
                    printf("\nSeat %02d is already booked. Please choose another seat.\n", seat);
                    valid = 0;
                } else if (seatHoldUntil[index][seat - 1] > time(NULL)) {
                    printf("\nSeat %02d is currently held by another customer. Please choose another seat.\n", seat);
                    valid = 0;
                } else {
                    used[seat - 1] = 1;
                    selected[seatCount++] = seat;
                }
            }
            token = strtok(NULL, " ,\t");
        }

        if (valid) break;
        displaySeatLayout(index);   /* show the up-to-date seats before asking again */
        printf("\nEnter seat numbers again (enter 0 to go back).\n");
    }

    if (bookingCount + seatCount > MAX_BOOKINGS) {
        printf("Not enough booking storage for %d seats.\n", seatCount);
        return;
    }

    /* All selected seats share one five-minute hold deadline. */
    deadline = time(NULL) + 300;
    for (i = 0; i < seatCount; i++)
        seatHoldUntil[index][selected[i] - 1] = deadline;

    printf("\n%d seat(s) are now HELD for you for 5 minutes.\n", seatCount);
    printf("Selected seats: ");
    for (i = 0; i < seatCount; i++) printf("%02d ", selected[i]);
    printf("\nComplete the booking before the hold expires.\n");
    displaySeatLayout(index);

    printf("\nEnter customer details before the hold expires.\n");
    while (1) {
        printf("\nEnter customer name (letters and spaces only):\n");
        if (!readTimedLine(b.customer, sizeof(b.customer), deadline)) {
            for (i = 0; i < seatCount; i++) seatHoldUntil[index][selected[i] - 1] = 0;
            return;
        }
        if (validCustomerName(b.customer)) break;
        printf("Invalid name. Use letters and spaces only; please try again.\n");
    }
    while (1) {
        printf("Enter 10-digit mobile number (starts with 97 or 98):\n");
        if (!readTimedLine(b.phone, sizeof(b.phone), deadline)) {
            for (i = 0; i < seatCount; i++) seatHoldUntil[index][selected[i] - 1] = 0;
            return;
        }
        if (validPhoneNumber(b.phone)) break;
        printf("Invalid mobile number. Enter exactly 10 digits starting with 97 or 98.\n");
    }
    if (time(NULL) >= deadline) {
        for (i = 0; i < seatCount; i++) seatHoldUntil[index][selected[i] - 1] = 0;
        printf("The 5-minute seat hold expired. Please select seats again.\n");
        return;
    }

    bookingId = 1001;
    for (i = 0; i < bookingCount; i++)
        if (bookings[i].id >= bookingId) bookingId = bookings[i].id + 1;

    printf("\n========== BOOKING SUCCESSFUL ==========\n");
    printf("Customer : %s\nPhone    : %s\n", b.customer, b.phone);
    printf("Seats    : ");
    for (i = 0; i < seatCount; i++) printf("%02d ", selected[i]);
    printf("\n----------------------------------------\n");

    for (i = 0; i < seatCount; i++) {
        b.id = bookingId++;
        b.showId = showId;
        b.seatNo = selected[i];
        b.amount = shows[index].price;
        b.active = 1;
        bookings[bookingCount++] = b;
        shows[index].booked[selected[i] - 1] = 1;
        seatHoldUntil[index][selected[i] - 1] = 0;
        printf("Booking ID: %d | Seat: %02d | Amount: Rs. %.2f\n",
               b.id, b.seatNo, b.amount);
    }
    printf("Total amount: Rs. %.2f\n", shows[index].price * seatCount);
    printf("Please keep the booking IDs for cancellation or ticket lookup.\n");
    saveData();
}

/* Cancels one booking. Returns 1 if cancelled, 0 otherwise. Does not save. */
static int cancelOneBooking(int id) {
    int bi, si;
    bi = findBookingIndex(id);
    if (bi < 0 || !bookings[bi].active) {
        printf("Booking %d: active booking not found.\n", id);
        return 0;
    }
    si = findShowIndex(bookings[bi].showId);
    if (si >= 0 && bookings[bi].seatNo >= 1 && bookings[bi].seatNo <= SEATS)
        shows[si].booked[bookings[bi].seatNo - 1] = 0;
    bookings[bi].active = 0;
    printf("Booking %d has been cancelled. Seat %d is now available.\n", id, bookings[bi].seatNo);
    return 1;
}

void cancelTicket(void) {
    char line[256], *token;
    int cancelled = 0, entered = 0;

    printf("Enter Booking ID(s) to cancel (separated by spaces or commas): ");
    readLine(line, sizeof(line));

    token = strtok(line, " ,\t");
    while (token != NULL) {
        char *endptr;
        long value = strtol(token, &endptr, 10);
        if (*endptr != '\0' || value <= 0) {
            printf("Invalid Booking ID '%s'.\n", token);
        } else {
            entered++;
            cancelled += cancelOneBooking((int)value);
        }
        token = strtok(NULL, " ,\t");
    }
    if (entered == 0) printf("No valid Booking ID entered.\n");
    else if (cancelled > 0) saveData();
}

static void printBookingLine(int i) {
    printf("Booking ID: %d | Customer: %s | Phone: %s | Show ID: %d | Seat: %d | Amount: Rs. %.2f | %s\n",
           bookings[i].id, bookings[i].customer, bookings[i].phone, bookings[i].showId,
           bookings[i].seatNo, bookings[i].amount, bookings[i].active ? "Active" : "Cancelled");
}

void searchBooking(void) {
    int choice, i, found = 0;
    char name[60], line[256], *token;
    printf("\n1. Search by Booking ID\n2. Search by Customer Name\nChoice: ");
    if (scanf("%d", &choice) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();
    if (choice == 1) {
        printf("Enter Booking ID(s) (separated by spaces or commas): ");
        readLine(line, sizeof(line));
        token = strtok(line, " ,\t");
        while (token != NULL) {
            char *endptr;
            long value = strtol(token, &endptr, 10);
            if (*endptr != '\0' || value <= 0) {
                printf("Invalid Booking ID '%s'.\n", token);
            } else {
                i = findBookingIndex((int)value);
                if (i >= 0) { printBookingLine(i); found = 1; }
                else printf("Booking %ld not found.\n", value);
            }
            token = strtok(NULL, " ,\t");
        }
        return;
    } else if (choice == 2) {
        printf("Enter customer name: ");
        readLine(name, sizeof(name));
        for (i = 0; i < bookingCount; i++) {
            if (strstr(bookings[i].customer, name) != NULL) {
                printBookingLine(i);
                found = 1;
            }
        }
    } else { printf("Invalid choice.\n"); return; }
    if (!found) printf("No matching booking found.\n");
}

/* Prints one ticket for the given booking ID */
static void printOneTicket(int id) {
    int bi, si, mi;
    bi = findBookingIndex(id);
    if (bi < 0) { printf("\nBooking %d not found.\n", id); return; }
    if (!bookings[bi].active) { printf("\nBooking %d has been cancelled.\n", id); return; }
    si = findShowIndex(bookings[bi].showId);
    if (si < 0) { printf("\nShow details not found for booking %d.\n", id); return; }
    mi = findMovieIndex(shows[si].movieId);
    printf("\n========================================\n              MOVIE TICKET\n========================================\n");
    printf("Booking ID : %d\nCustomer   : %s\nPhone      : %s\n",
           bookings[bi].id, bookings[bi].customer, bookings[bi].phone);
    if (mi >= 0) printf("Movie      : %s\n", movies[mi].name);
    printf("Show Date  : %s\nShow Time  : %s\nSeat No.   : %d\n",
           shows[si].date, shows[si].time, bookings[bi].seatNo);
    printf("Amount     : Rs. %.2f\nStatus     : CONFIRMED\n", bookings[bi].amount);
    printf("========================================\n");
}

void printTicket(void) {
    char line[256], *token;
    int count = 0;

    printf("Enter Booking ID(s) (separated by spaces or commas): ");
    readLine(line, sizeof(line));

    token = strtok(line, " ,\t");
    while (token != NULL) {
        char *endptr;
        long value = strtol(token, &endptr, 10);
        if (*endptr != '\0' || value <= 0) {
            printf("\nInvalid Booking ID '%s'.\n", token);
        } else {
            printOneTicket((int)value);
            count++;
        }
        token = strtok(NULL, " ,\t");
    }
    if (count == 0) printf("No valid Booking ID entered.\n");
}

void addMovie(void) {
    Movie m;
    int i, maxId = 0;
    if (movieCount >= MAX_MOVIES) { printf("Movie storage is full.\n"); return; }
    for (i = 0; i < movieCount; i++) if (movies[i].id > maxId) maxId = movies[i].id;
    m.id = maxId + 1;
    printf("Enter movie name: "); readLine(m.name, sizeof(m.name));
    printf("Enter genre: "); readLine(m.genre, sizeof(m.genre));
    printf("Enter duration in minutes: ");
    if (scanf("%d", &m.duration) != 1 || m.duration <= 0) { clearInput(); printf("Invalid duration.\n"); return; }
    clearInput();
    movies[movieCount++] = m;
    saveData();
    printf("Movie added successfully. Movie ID: %d\n", m.id);
}

void updateMovie(void) {
    int id, index, choice, duration;
    char newName[60], newGenre[30];

    viewMovies();
    printf("Enter Movie ID to edit: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();
    index = findMovieIndex(id);
    if (index < 0) { printf("Movie not found.\n"); return; }

    do {
        printf("\n--------- EDIT MOVIE: %s ---------\n", movies[index].name);
        printf("1. Change Movie Name\n");
        printf("2. Change Movie Genre\n");
        printf("3. Change Movie Duration\n");
        printf("4. Back\n");
        printf("Choose the detail to change: ");
        if (scanf("%d", &choice) != 1) { clearInput(); printf("Invalid input.\n"); continue; }
        clearInput();

        switch (choice) {
            case 1:
                printf("Current name: %s\nEnter new movie name: ", movies[index].name);
                readLine(newName, sizeof(newName));
                if (strlen(newName) == 0) printf("Movie name cannot be empty.\n");
                else { strcpy(movies[index].name, newName); saveData(); printf("Movie name updated.\n"); }
                break;
            case 2:
                printf("Current genre: %s\nEnter new genre: ", movies[index].genre);
                readLine(newGenre, sizeof(newGenre));
                if (strlen(newGenre) == 0) printf("Genre cannot be empty.\n");
                else { strcpy(movies[index].genre, newGenre); saveData(); printf("Movie genre updated.\n"); }
                break;
            case 3:
                printf("Current duration: %d minutes\nEnter new duration in minutes: ", movies[index].duration);
                if (scanf("%d", &duration) != 1 || duration <= 0) { clearInput(); printf("Invalid duration.\n"); }
                else { clearInput(); movies[index].duration = duration; saveData(); printf("Movie duration updated.\n"); }
                break;
            case 4: printf("Returning to Manager Panel.\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 4);
}

void deleteMovie(void) {
    int id, index, i, j;
    viewMovies();
    printf("Enter Movie ID to delete: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();
    index = findMovieIndex(id);
    if (index < 0) { printf("Movie not found.\n"); return; }
    for (i = 0; i < showCount; i++) {
        if (shows[i].movieId == id) {
            for (j = 0; j < SEATS; j++) if (shows[i].booked[j]) {
                printf("Cannot delete: this movie has booked seats.\n"); return;
            }
        }
    }
    for (i = index; i < movieCount - 1; i++) movies[i] = movies[i + 1];
    movieCount--;
    saveData();
    printf("Movie deleted. Any unbooked shows for this movie should also be removed by the manager.\n");
}

void addShow(void) {
    Show s;
    int movieId, index, i, maxId = 0;
    if (showCount >= MAX_SHOWS) { printf("Show storage is full.\n"); return; }
    viewMovies();
    printf("Enter Movie ID for this show: ");
    if (scanf("%d", &movieId) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();
    index = findMovieIndex(movieId);
    if (index < 0) { printf("Movie not found. Add the movie first.\n"); return; }
    for (i = 0; i < showCount; i++) if (shows[i].id > maxId) maxId = shows[i].id;
    s.id = maxId + 1; s.movieId = movieId;
    printf("Enter show date (DD-MM-YYYY): "); readLine(s.date, sizeof(s.date));
    printf("Enter show time (e.g. 10:30 AM): "); readLine(s.time, sizeof(s.time));
    printf("Enter ticket price: ");
    if (scanf("%f", &s.price) != 1 || s.price <= 0) { clearInput(); printf("Invalid price.\n"); return; }
    clearInput();
    for (i = 0; i < SEATS; i++) s.booked[i] = 0;
    shows[showCount++] = s;
    saveData();
    printf("Show added successfully. Show ID: %d\n", s.id);
}

void updateShow(void) {
    int id, index, choice, i, hasBookings;
    char newDate[15], newTime[15];
    float newPrice;

    viewShows();
    printf("Enter Show ID to edit: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput();
    index = findShowIndex(id);
    if (index < 0) { printf("Show not found.\n"); return; }

    do {
        printf("\n--------- EDIT SHOW %d ---------\n", shows[index].id);
        printf("1. Change Show Date\n");
        printf("2. Change Show Time\n");
        printf("3. Change Ticket Price\n");
        printf("4. Back\n");
        printf("Choose the detail to change: ");
        if (scanf("%d", &choice) != 1) { clearInput(); printf("Invalid input.\n"); continue; }
        clearInput();

        switch (choice) {
            case 1:
            case 2:
                hasBookings = 0;
                for (i = 0; i < SEATS; i++) if (shows[index].booked[i]) hasBookings = 1;
                if (hasBookings) {
                    printf("Cannot change date/time because this show has booked seats.\n");
                    break;
                }
                if (choice == 1) {
                    printf("Current date: %s\nEnter new date (DD-MM-YYYY): ", shows[index].date);
                    readLine(newDate, sizeof(newDate));
                    if (strlen(newDate) == 0) printf("Date cannot be empty.\n");
                    else { strcpy(shows[index].date, newDate); saveData(); printf("Show date updated.\n"); }
                } else {
                    printf("Current time: %s\nEnter new show time: ", shows[index].time);
                    readLine(newTime, sizeof(newTime));
                    if (strlen(newTime) == 0) printf("Time cannot be empty.\n");
                    else { strcpy(shows[index].time, newTime); saveData(); printf("Show time updated.\n"); }
                }
                break;
            case 3:
                printf("Current ticket price: Rs. %.2f\nEnter new ticket price: ", shows[index].price);
                if (scanf("%f", &newPrice) != 1 || newPrice <= 0) { clearInput(); printf("Invalid price.\n"); }
                else { clearInput(); shows[index].price = newPrice; saveData(); printf("Ticket price updated. Existing bookings keep their original amount.\n"); }
                break;
            case 4: printf("Returning to Manager Panel.\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 4);
}

void deleteShow(void) {
    int id, index, i;
    viewShows();
    printf("Enter Show ID to delete: ");
    if (scanf("%d", &id) != 1) { clearInput(); printf("Invalid input.\n"); return; }
    clearInput(); index = findShowIndex(id);
    if (index < 0) { printf("Show not found.\n"); return; }
    for (i = 0; i < SEATS; i++) if (shows[index].booked[i]) {
        printf("Cannot delete a show that has booked seats.\n"); return;
    }
    for (i = index; i < showCount - 1; i++) shows[i] = shows[i + 1];
    showCount--; saveData(); printf("Show deleted successfully.\n");
}

void viewAllBookings(void) {
    int i;
    printf("\n---------------- ALL BOOKINGS ----------------\n");
    if (bookingCount == 0) { printf("No bookings found.\n"); return; }
    for (i = 0; i < bookingCount; i++) {
        printf("ID: %d | Customer: %-20s | Show: %d | Seat: %d | Rs. %.2f | %s\n",
               bookings[i].id, bookings[i].customer, bookings[i].showId,
               bookings[i].seatNo, bookings[i].amount,
               bookings[i].active ? "Active" : "Cancelled");
    }
}

void salesReport(void) {
    char date[15];
    int i, totalTickets = 0;
    float totalSales = 0.0f;
    printf("Enter date (DD-MM-YYYY): "); readLine(date, sizeof(date));
    for (i = 0; i < bookingCount; i++) {
        int si = findShowIndex(bookings[i].showId);
        if (bookings[i].active && si >= 0 && strcmp(shows[si].date, date) == 0) {
            totalTickets++;
            totalSales += bookings[i].amount;
        }
    }
    printf("\n========== DAILY SALES REPORT ==========\n");
    printf("Date             : %s\n", date);
    printf("Tickets sold     : %d\n", totalTickets);
    printf("Total sales      : Rs. %.2f\n", totalSales);
    printf("========================================\n");
}

/* Passwords are never stored as plain text. Only their hashes are saved. */
#define RECEPTIONIST_SALT 1469598103934665603ULL
#define MANAGER_SALT      1099511628211ULL

typedef struct {
    unsigned long long receptionistHash;
    unsigned long long managerHash;
} PasswordData;

void readPassword(char password[], int size) {
    int ch, i = 0;
    printf("(Password characters are hidden): ");
    while (1) {
#ifdef _WIN32
        ch = _getch();
#else
        ch = getchar();
#endif
        if (ch == '\r' || ch == '\n') break;
        if (ch == 8 || ch == 127) {
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (ch >= 32 && ch <= 126 && i < size - 1) {
            password[i++] = (char)ch;
            printf("*");
        }
    }
    password[i] = '\0';
    printf("\n");
#ifndef _WIN32
    /* Consume any remaining input on non-Windows terminals. */
#endif
}

/* FNV-1a style 64-bit hash for a classroom demonstration.
   This is NOT a production-grade password hashing algorithm. */
unsigned long long hashPassword(const char password[], unsigned long long salt) {
    unsigned long long hash = 14695981039346656037ULL ^ salt;
    int i;
    for (i = 0; password[i] != '\0'; i++) {
        hash ^= (unsigned char)password[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}

void setupPasswords(void) {
    FILE *fp;
    PasswordData data;
    char password[100], confirm[100];
    printf("\n========== FIRST-TIME PASSWORD SETUP ==========\n");
    printf("Create a receptionist password.\n");
    do {
        readPassword(password, sizeof(password));
        printf("Confirm receptionist password.\n");
        readPassword(confirm, sizeof(confirm));
        if (strlen(password) < 4)
            printf("Password must contain at least 4 characters.\n");
        else if (strcmp(password, confirm) != 0)
            printf("Passwords do not match. Try again.\n");
    } while (strlen(password) < 4 || strcmp(password, confirm) != 0);
    data.receptionistHash = hashPassword(password, RECEPTIONIST_SALT);

    printf("\nCreate a manager password.\n");
    do {
        readPassword(password, sizeof(password));
        printf("Confirm manager password.\n");
        readPassword(confirm, sizeof(confirm));
        if (strlen(password) < 4)
            printf("Password must contain at least 4 characters.\n");
        else if (strcmp(password, confirm) != 0)
            printf("Passwords do not match. Try again.\n");
    } while (strlen(password) < 4 || strcmp(password, confirm) != 0);
    data.managerHash = hashPassword(password, MANAGER_SALT);

    fp = fopen("credentials.dat", "wb");
    if (fp == NULL) {
        printf("Could not create credentials.dat. Password setup failed.\n");
        return;
    }
    fwrite(&data, sizeof(PasswordData), 1, fp);
    fclose(fp);
    printf("\nPassword hashes saved successfully. Do not delete credentials.dat.\n");
}

int verifyPassword(int role) {
    FILE *fp;
    PasswordData data;
    char entered[100];
    unsigned long long enteredHash, savedHash, salt;

    fp = fopen("credentials.dat", "rb");
    if (fp == NULL || fread(&data, sizeof(PasswordData), 1, fp) != 1) {
        if (fp != NULL) fclose(fp);
        printf("Password file is missing or damaged. Restart the program.\n");
        return 0;
    }
    fclose(fp);

    salt = (role == 1) ? RECEPTIONIST_SALT : MANAGER_SALT;
    savedHash = (role == 1) ? data.receptionistHash : data.managerHash;
    readPassword(entered, sizeof(entered));
    enteredHash = hashPassword(entered, salt);
    if (enteredHash == savedHash) return 1;
    printf("Incorrect password. Access denied.\n");
    return 0;
}

int receptionistLogin(void) {
    printf("\nReceptionist password ");
    return verifyPassword(1);
}

int managerLogin(void) {
    printf("\nManager password ");
    return verifyPassword(2);
}

void receptionistMenu(void) {
    int choice;
    do {
        printf("\n========================================\n           RECEPTIONIST PANEL\n========================================\n");
        printf("1. View Available Movies\n2. View Show Timings\n3. Check Available Seats\n4. Book Movie Tickets\n5. Cancel Tickets\n6. Search Booking\n7. Print / Display Ticket\n8. Logout\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) { clearInput(); printf("Invalid input.\n"); continue; }
        clearInput();
        switch (choice) {
            case 1: viewMovies(); break;
            case 2: viewShows(); break;
            case 3: checkSeats(); break;
            case 4: bookTicket(); break;
            case 5: cancelTicket(); break;
            case 6: searchBooking(); break;
            case 7: printTicket(); break;
            case 8: printf("Receptionist logged out.\n"); break;
            default: printf("Invalid choice. Try again.\n");
        }
    } while (choice != 8);
}

void managerMenu(void) {
    int choice;
    do {
        printf("\n========================================\n              MANAGER PANEL\n========================================\n");
        printf("1. Add New Movie\n2. Update Movie Details\n3. Delete Movie\n4. Add Show Timing\n5. Update Show Timing / Price\n6. Delete Show\n7. View All Bookings\n8. View Daily Sales Report\n9. View Available Seats\n10. Logout\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) { clearInput(); printf("Invalid input.\n"); continue; }
        clearInput();
        switch (choice) {
            case 1: addMovie(); break;
            case 2: updateMovie(); break;
            case 3: deleteMovie(); break;
            case 4: addShow(); break;
            case 5: updateShow(); break;
            case 6: deleteShow(); break;
            case 7: viewAllBookings(); break;
            case 8: salesReport(); break;
            case 9: checkSeats(); break;
            case 10: printf("Manager logged out.\n"); break;
            default: printf("Invalid choice. Try again.\n");
        }
    } while (choice != 10);
}

void mainMenu(void) {
    int choice;
    do {
        printf("\n========================================\n        MOVIE TICKET BOOKING SYSTEM\n========================================\n");
        printf("1. Receptionist Login\n2. Manager Login\n3. Exit\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) { clearInput(); printf("Invalid input.\n"); continue; }
        clearInput();
        switch (choice) {
            case 1: if (receptionistLogin()) receptionistMenu(); break;
            case 2: if (managerLogin()) managerMenu(); break;
            case 3: saveData(); printf("Thank you for using the system.\n"); break;
            default: printf("Invalid choice. Please select 1, 2 or 3.\n");
        }
    } while (choice != 3);
}

int main(void) {
    FILE *fp;
    PasswordData check;
    fp = fopen("credentials.dat", "rb");
    if (fp == NULL) {
        setupPasswords();
    } else {
        if (fread(&check, sizeof(PasswordData), 1, fp) != 1) {
            fclose(fp);
            printf("credentials.dat is damaged. Delete it and restart to set passwords again.\n");
            return 1;
        }
        fclose(fp);
    }
    loadData();
    mainMenu();
    return 0;
}
