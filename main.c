#include "backend/models.h"
#include "backend/storage.h"
#include "backend/auth.h"
#include "frontend/ui.h"
#include "frontend/passenger_view.h"
#include "frontend/driver_view.h"
#include "frontend/conductor_view.h"
#include "frontend/admin_view.h"
#include "test/test_suite.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void show_demo_credentials(void) {
    ui_clear_screen();
    ui_header("PRE-CONFIGURED TEST CREDENTIALS");
    printf("  You can log in with any of these pre-seeded demo accounts:\n\n");
    printf("  ========================================================================\n");
    printf("  ROLE             | USERNAME   | PASSWORD   | ASSOCIATED COMMUTER / STAFF\n");
    printf("  -----------------+------------+------------+----------------------------\n");
    printf("  👤 Passenger     | aryan      | User@123   | Aryan Sharma (Student)\n");
    printf("  👤 Passenger     | sunita     | User@123   | Sunita Devi (Senior Citizen)\n");
    printf("  🚌 Bus Driver    | driver     | Driver@123 | Umesh Kumar (Sr Pilot)\n");
    printf("  🎫 Conductor     | conductor  | Conductor@123 | Rajesh Varma (Lead Inspector)\n");
    printf("  👑 Administrator | admin      | Admin@123  | Chief Transport Controller\n");
    printf("  ========================================================================\n\n");
    ui_pause();
}

static void register_new_passenger(Database* db) {
    ui_clear_screen();
    ui_header("REGISTER NEW PASSENGER ACCOUNT");

    char username[32], password[32], name[64], phone[16];
    ui_get_string("Choose Username", username, sizeof(username));
    ui_get_string("Choose Password", password, sizeof(password));
    ui_get_string("Enter Full Name", name, sizeof(name));
    ui_get_string("Enter Mobile Phone (10 digits)", phone, sizeof(phone));

    printf("\n  Select Concession Category:\n");
    printf("    [0] General Public (No Concession)\n");
    printf("    [1] Senior Citizen (Age 60+)\n");
    printf("    [2] Mahila Yatra (Women Commuter Subsidy)\n");
    printf("    [3] Student Transit Pass\n");
    printf("    [4] Armed Forces / Veteran\n");
    int conc_choice = ui_get_int("Select concession", 0, 4);

    if (auth_register(db, username, password, name, phone, ROLE_PASSENGER, (ConcessionType)conc_choice)) {
        printf("\n  [SUCCESS] Account '%s' created successfully! You can now log in.\n", username);
    } else {
        printf("\n  [!] Registration failed: Username may already exist.\n");
    }
    ui_pause();
}

static void handle_login_role(Database* db, UserRole expected_role, const char* role_title) {
    ui_clear_screen();
    char title[64];
    snprintf(title, sizeof(title), "LOGIN: %s", role_title);
    ui_header(title);

    char username[32], password[32];
    ui_get_string("Enter Username", username, sizeof(username));
    ui_get_string("Enter Password", password, sizeof(password));

    User* user = auth_login(db, username, password);
    if (!user) {
        printf("\n  [!] Login Failed: Invalid username or password.\n");
        ui_pause();
        return;
    }

    if (user->role != expected_role) {
        printf("\n  [!] Access Denied: Account '%s' has role '%s', but '%s' portal required.\n",
               user->username, role_to_string(user->role), role_title);
        auth_logout(db);
        ui_pause();
        return;
    }

    printf("\n  [+] Login Successful! Welcome, %s.\n", user->name);
    ui_pause();

    switch (expected_role) {
        case ROLE_PASSENGER: passenger_view_menu(db); break;
        case ROLE_DRIVER:    driver_view_menu(db); break;
        case ROLE_CONDUCTOR: conductor_view_menu(db); break;
        case ROLE_ADMIN:     admin_view_menu(db); break;
    }

    auth_logout(db);
}

int main(int argc, char* argv[]) {
    ui_init();

    Database db;
    storage_init(&db);

    if (argc > 1) {
        if (strcmp(argv[1], "--test") == 0) {
            return test_suite_run_all(&db);
        }
        if (strcmp(argv[1], "--version") == 0) {
            printf("Easy Travel - Smart Bus Transit & Crowd Prediction System (Pure C Edition)\n");
            printf("Version 2.0.0 (C11 Standard)\n");
            return 0;
        }
    }

    while (1) {
        ui_clear_screen();
        printf("\n");
        printf("  ========================================================================\n");
        printf("  * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * \n");
        printf("               EASY TRAVEL: SMART BUS RESERVATION SYSTEM                  \n");
        printf("         Real-Time C-Engine Crowd Forecasting & Concession Portal         \n");
        printf("  * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * \n");
        printf("  ========================================================================\n");
        printf("  Please select your login portal or action:\n\n");
        printf("    [1] Passenger Portal            (Search buses, live crowd & book seats)\n");
        printf("    [2] Bus Driver / Pilot Portal   (Assigned trips, stops & passenger manifest)\n");
        printf("    [3] Conductor / Inspector       (Scan & verify digital QR boarding passes)\n");
        printf("    [4] Admin Command Center        (Fleet, route schedules & analytics)\n");
        printf("    [5] Register New Passenger      (Create personal account)\n");
        printf("    [6] View Test Demo Credentials  (Quick one-click reference)\n");
        printf("    [7] Run Automated Test Suite    (Verify all 10 system test cases)\n");
        printf("    [0] Save Data & Exit Application\n");
        printf("  ========================================================================\n");

        int choice = ui_get_int("Enter selection", 0, 7);

        if (choice == 0) {
            printf("\n  Saving system state to disk...\n");
            storage_save_all(&db);
            printf("  Thank you for using Easy Travel. Safe journeys!\n\n");
            break;
        }

        switch (choice) {
            case 1: handle_login_role(&db, ROLE_PASSENGER, "Passenger Commuter"); break;
            case 2: handle_login_role(&db, ROLE_DRIVER, "Bus Driver / Pilot"); break;
            case 3: handle_login_role(&db, ROLE_CONDUCTOR, "Conductor / Inspector"); break;
            case 4: handle_login_role(&db, ROLE_ADMIN, "System Administrator"); break;
            case 5: register_new_passenger(&db); break;
            case 6: show_demo_credentials(); break;
            case 7:
                ui_clear_screen();
                test_suite_run_all(&db);
                ui_pause();
                break;
        }
    }

    return 0;
}
